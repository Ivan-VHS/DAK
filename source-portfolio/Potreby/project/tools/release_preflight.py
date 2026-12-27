#!/usr/bin/env python3
"""Validate and describe a Potreby Linux x86_64 release without extracting it."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import tarfile
from pathlib import Path, PurePosixPath
from typing import Any


class ReleaseCheckError(RuntimeError):
    """Raised when a release candidate violates the published package contract."""


MAX_ARCHIVE_BYTES = 512 * 1024 * 1024
MAX_ARCHIVE_MEMBERS = 32
MAX_BINARY_BYTES = 256 * 1024 * 1024
MAX_DOCUMENT_BYTES = 2 * 1024 * 1024

REQUIRED_ARCHIVE_FILES = {
    ("bin", "potreby"),
    ("share", "doc", "potreby", "README.md"),
    ("share", "doc", "potreby", "LICENSE"),
}
ALLOWED_ARCHIVE_DIRS = {
    path[:depth]
    for file_path in REQUIRED_ARCHIVE_FILES
    for depth in range(1, len(file_path))
    for path in (file_path,)
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ReleaseCheckError(message)


def read_project_version(repository_root: Path) -> str:
    cmake = repository_root / "CMakeLists.txt"
    require(cmake.is_file(), "root CMakeLists.txt is missing")
    content = cmake.read_text(encoding="utf-8")
    match = re.search(
        r"(?m)^\s*project\(\s*Potreby\s+VERSION\s+(\d+\.\d+\.\d+)\b",
        content,
    )
    require(match is not None, "root CMake project version is missing or malformed")
    return match.group(1)


def inspect_elf64_x86_64(payload: bytes, label: str) -> None:
    require(len(payload) >= 20, f"{label}: ELF header is truncated")
    require(payload[:4] == b"\x7fELF", f"{label}: executable is not an ELF file")
    require(payload[4] == 2, f"{label}: expected a 64-bit ELF executable")
    require(payload[5] in (1, 2), f"{label}: unsupported ELF byte order")
    byte_order = "little" if payload[5] == 1 else "big"
    file_type = int.from_bytes(payload[16:18], byte_order)
    machine = int.from_bytes(payload[18:20], byte_order)
    require(file_type in (2, 3), f"{label}: expected an executable or PIE ELF object")
    require(machine == 62, f"{label}: expected x86_64 ELF machine type (62), got {machine}")


def safe_archive_parts(name: str) -> tuple[str, ...]:
    require("\\" not in name, f"archive path uses a platform separator: {name!r}")
    require("\x00" not in name, "archive path contains a NUL byte")
    require(not any(ord(char) < 32 for char in name), f"archive path contains a control character: {name!r}")
    trimmed = name[:-1] if name.endswith("/") else name
    require(bool(trimmed), "archive contains an empty path")
    require(not trimmed.startswith("/"), f"archive contains an absolute path: {name!r}")
    raw_parts = trimmed.split("/")
    require(
        all(part not in ("", ".", "..") for part in raw_parts),
        f"archive contains an unsafe path: {name!r}",
    )
    parts = PurePosixPath(trimmed).parts
    require(bool(parts), f"archive contains an invalid path: {name!r}")
    return tuple(parts)


def inspect_package_archive(archive_path: Path, version: str, binary_payload: bytes) -> None:
    require(archive_path.stat().st_size <= MAX_ARCHIVE_BYTES, "TGZ exceeds the 512 MiB compressed-size limit")
    require(len(binary_payload) <= MAX_BINARY_BYTES, "staged executable exceeds the 256 MiB size limit")
    expected_root = f"Potreby-{version}-Linux-x86_64"
    found: dict[tuple[str, ...], bytes] = {}

    try:
        archive = tarfile.open(archive_path, mode="r:gz")
    except (OSError, tarfile.TarError) as error:
        raise ReleaseCheckError(f"cannot read TGZ package: {error}") from error

    seen_entries: set[tuple[str, ...]] = set()
    member_count = 0
    with archive:
        for member in archive:
            member_count += 1
            require(member_count <= MAX_ARCHIVE_MEMBERS, f"release archive contains too many entries: more than {MAX_ARCHIVE_MEMBERS}")
            parts = safe_archive_parts(member.name)
            require(parts not in seen_entries, f"duplicate archive path: {member.name!r}")
            seen_entries.add(parts)
            require(parts[0] == expected_root, f"unexpected package root: {member.name!r}")
            relative = parts[1:]

            if member.isdir():
                if not relative:
                    continue
                require(
                    relative in ALLOWED_ARCHIVE_DIRS,
                    f"unexpected directory in release archive: {member.name!r}",
                )
                continue

            require(member.isfile(), f"non-regular archive entry is forbidden: {member.name!r}")
            require(relative in REQUIRED_ARCHIVE_FILES, f"unexpected release payload: {member.name!r}")
            require(relative not in found, f"duplicate archive entry: {member.name!r}")
            size_limit = MAX_BINARY_BYTES if relative == ("bin", "potreby") else MAX_DOCUMENT_BYTES
            require(member.size <= size_limit, f"archive member exceeds its size limit: {member.name!r}")
            if relative == ("bin", "potreby"):
                require(member.mode & 0o111, "packaged bin/potreby is not executable")

            stream = archive.extractfile(member)
            require(stream is not None, f"cannot read archive member: {member.name!r}")
            with stream:
                payload = stream.read()
            require(member.size == len(payload), f"archive member size mismatch: {member.name!r}")
            require(bool(payload), f"empty release payload: {member.name!r}")
            found[relative] = payload

    missing = REQUIRED_ARCHIVE_FILES - set(found)
    require(not missing, f"release archive is missing required files: {sorted(missing)}")
    require(found[("bin", "potreby")] == binary_payload, "TGZ executable differs from the staged executable")
    inspect_elf64_x86_64(found[("bin", "potreby")], "TGZ bin/potreby")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def atomic_write(path: Path, content: str) -> None:
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(content, encoding="utf-8", newline="\n")
    temporary.replace(path)


def prepare_release(
    repository_root: Path,
    dist_dir: Path,
    source_ref: str,
    source_sha: str,
    repository: str,
) -> dict[str, Any]:
    version = read_project_version(repository_root)
    require(bool(re.fullmatch(r"[0-9a-f]{40}|[0-9a-f]{64}", source_sha)), "source SHA must be a full Git object ID")
    require(bool(re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", repository)), "repository must be owner/name")
    require(bool(source_ref.strip()), "source ref must not be empty")
    require(not any(char.isspace() for char in source_ref), "source ref must not contain whitespace")

    if source_ref.startswith("refs/tags/"):
        tag = source_ref.rsplit("/", 1)[-1]
        require(tag == f"v{version}", f"release tag {tag!r} does not match CMake version v{version}")

    require(dist_dir.is_dir(), f"distribution directory is missing: {dist_dir}")
    binary_path = dist_dir / "potreby-linux-x86_64"
    archive_path = dist_dir / f"Potreby-{version}-Linux-x86_64.tar.gz"
    for path in (binary_path, archive_path):
        require(path.is_file() and not path.is_symlink(), f"required release asset is missing or unsafe: {path.name}")
        require(path.stat().st_size > 0, f"release asset is empty: {path.name}")

    binary_payload = binary_path.read_bytes()
    inspect_elf64_x86_64(binary_payload, binary_path.name)
    inspect_package_archive(archive_path, version, binary_payload)

    expected_initial = {binary_path.name, archive_path.name}
    actual_initial = {path.name for path in dist_dir.iterdir()}
    require(actual_initial == expected_initial, f"dist must contain only staged executable and TGZ before metadata generation; found {sorted(actual_initial)}")

    artifact_paths = sorted((binary_path, archive_path), key=lambda path: path.name)
    artifacts = [
        {
            "name": path.name,
            "kind": "executable" if path == binary_path else "archive",
            "size_bytes": path.stat().st_size,
            "sha256": sha256_file(path),
        }
        for path in artifact_paths
    ]

    checksum_content = "".join(f"{item['sha256']}  {item['name']}\n" for item in artifacts)
    atomic_write(dist_dir / "SHA256SUMS", checksum_content)

    manifest: dict[str, Any] = {
        "schema": "potreby.release-manifest.v1",
        "schema_version": 1,
        "product": "Potreby",
        "version": version,
        "source": {
            "repository": repository,
            "ref": source_ref,
            "commit": source_sha,
        },
        "platform": {
            "id": "linux-x86_64",
            "os": "linux",
            "architecture": "x86_64",
        },
        "package_policy": {
            "archive_format": "tar.gz",
            "payload_allowlist": [
                "bin/potreby",
                "share/doc/potreby/README.md",
                "share/doc/potreby/LICENSE",
            ],
            "unverified_archival_assets_included": False,
        },
        "artifacts": artifacts,
    }
    atomic_write(
        dist_dir / "POTREBY-RELEASE-MANIFEST.json",
        json.dumps(manifest, ensure_ascii=False, indent=2, sort_keys=True) + "\n",
    )

    # Re-read the generated checksum file instead of trusting the in-memory values.
    checksum_lines = (dist_dir / "SHA256SUMS").read_text(encoding="utf-8").splitlines()
    require(len(checksum_lines) == 2, "SHA256SUMS must contain exactly two artifact entries")
    for line, item in zip(checksum_lines, artifacts, strict=True):
        require(line == f"{item['sha256']}  {item['name']}", f"SHA256SUMS entry is not canonical for {item['name']}")
        require(sha256_file(dist_dir / item["name"]) == item["sha256"], f"checksum verification failed for {item['name']}")

    written_manifest = json.loads((dist_dir / "POTREBY-RELEASE-MANIFEST.json").read_text(encoding="utf-8"))
    require(written_manifest == manifest, "release manifest read-back differs from generated metadata")
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dist-dir", type=Path, required=True, help="directory containing the staged Linux x86_64 release assets")
    parser.add_argument("--source-ref", required=True, help="exact Git ref that produced the candidate")
    parser.add_argument("--source-sha", required=True, help="full source commit SHA")
    parser.add_argument("--repository", default="Ivan-VHS/Potreby", help="GitHub repository in owner/name form")
    parser.add_argument("--repository-root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()

    try:
        manifest = prepare_release(
            repository_root=args.repository_root.resolve(),
            dist_dir=args.dist_dir.resolve(),
            source_ref=args.source_ref,
            source_sha=args.source_sha,
            repository=args.repository,
        )
    except (OSError, UnicodeError, json.JSONDecodeError, ReleaseCheckError) as error:
        print(f"POTREBY_RELEASE_PREFLIGHT:FAIL: {error}", file=sys.stderr)
        return 1

    print(
        "POTREBY_RELEASE_PREFLIGHT:PASS "
        f"version={manifest['version']} platform={manifest['platform']['id']} "
        f"artifacts={len(manifest['artifacts'])} source={manifest['source']['commit']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
