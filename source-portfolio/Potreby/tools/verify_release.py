#!/usr/bin/env python3
"""Fail-closed verification for Potreby Linux x86_64 release archives."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import struct
import sys
import tarfile
from typing import Any

MAX_ARCHIVE_BYTES = 300 * 1024 * 1024
MAX_MEMBER_BYTES = 128 * 1024 * 1024
REQUIRED_FILES = {
    "bin/potreby",
    "share/doc/potreby/README.md",
    "share/doc/potreby/LICENSE",
}
FORBIDDEN_MEDIA = {
    ".wav", ".mp3", ".ogg", ".flac", ".png", ".jpg", ".jpeg",
    ".webp", ".gif", ".bmp", ".aiff", ".m4a",
}


class ReleaseVerificationError(ValueError):
    """A release artifact violates the distribution contract."""


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def validate_elf_x86_64(payload: bytes) -> None:
    if len(payload) < 20 or payload[:4] != b"\x7fELF":
        raise ReleaseVerificationError("bin/potreby is not an ELF executable")
    ident = payload[:16]
    if ident[4] != 2:
        raise ReleaseVerificationError("release executable must be ELF64")
    if ident[5] != 1:
        raise ReleaseVerificationError("release executable must use little-endian ELF")
    if ident[6] != 1:
        raise ReleaseVerificationError("release executable has an unsupported ELF version")
    elf_type = struct.unpack_from("<H", payload, 16)[0]
    if elf_type not in (2, 3):
        raise ReleaseVerificationError("release executable must be an ELF executable or PIE image")
    machine = struct.unpack_from("<H", payload, 18)[0]
    if machine != 62:
        raise ReleaseVerificationError(
            f"release executable must target x86_64 (ELF machine 62; found {machine})"
        )


def normalise_name(name: str) -> str:
    if not name or "\\" in name:
        raise ReleaseVerificationError(f"unsafe archive member path: {name!r}")
    while name.startswith("./"):
        name = name[2:]
    path = PurePosixPath(name)
    if path.is_absolute() or ".." in path.parts:
        raise ReleaseVerificationError(f"unsafe archive member path: {name!r}")
    result = path.as_posix().rstrip("/")
    if not result or result == ".":
        raise ReleaseVerificationError(f"empty archive member path: {name!r}")
    return result


def inspect_archive(
    archive_path: Path, staged_binary: Path
) -> tuple[bytes, list[dict[str, Any]]]:
    if not archive_path.is_file():
        raise ReleaseVerificationError(f"release archive does not exist: {archive_path}")
    if archive_path.stat().st_size > MAX_ARCHIVE_BYTES:
        raise ReleaseVerificationError("release archive exceeds the 300 MiB safety limit")
    if not staged_binary.is_file():
        raise ReleaseVerificationError(f"staged executable does not exist: {staged_binary}")
    if not (staged_binary.stat().st_mode & 0o111):
        raise ReleaseVerificationError("staged bin/potreby is not executable")

    try:
        with tarfile.open(archive_path, "r:gz") as archive:
            members = archive.getmembers()
            if not members:
                raise ReleaseVerificationError("release archive is empty")
            by_name: dict[str, tarfile.TarInfo] = {}
            total_size = 0
            for member in members:
                name = normalise_name(member.name)
                if name in by_name:
                    raise ReleaseVerificationError(f"duplicate archive member: {name}")
                by_name[name] = member
                if member.issym() or member.islnk():
                    raise ReleaseVerificationError(f"links are not allowed in release package: {name}")
                if not (member.isfile() or member.isdir()):
                    raise ReleaseVerificationError(f"unsupported archive entry type: {name}")
                if member.size < 0 or member.size > MAX_MEMBER_BYTES:
                    raise ReleaseVerificationError(f"archive member has an unsafe size: {name}")
                if member.isfile():
                    total_size += member.size
            if total_size > MAX_ARCHIVE_BYTES:
                raise ReleaseVerificationError("uncompressed package exceeds the safety limit")

            file_names = {name for name, member in by_name.items() if member.isfile()}
            if REQUIRED_FILES.issubset(file_names):
                prefix = ""
            else:
                roots = {PurePosixPath(name).parts[0] for name in by_name}
                if len(roots) != 1:
                    raise ReleaseVerificationError(
                        "package must contain required files at root or within one top-level directory"
                    )
                prefix = next(iter(roots))
                prefixed = {
                    name[len(prefix) + 1:]
                    for name in file_names
                    if name.startswith(prefix + "/")
                }
                if not REQUIRED_FILES.issubset(prefixed):
                    missing = sorted(REQUIRED_FILES - prefixed)
                    raise ReleaseVerificationError(
                        "release package is missing required files: " + ", ".join(missing)
                    )

            inventory: list[dict[str, Any]] = []
            payloads: dict[str, bytes] = {}
            for name, member in by_name.items():
                relative = name
                if prefix:
                    if name == prefix:
                        continue
                    if not name.startswith(prefix + "/"):
                        raise ReleaseVerificationError(
                            f"package entry escapes its top-level directory: {name}"
                        )
                    relative = name[len(prefix) + 1:]
                if member.isdir():
                    continue
                if relative not in REQUIRED_FILES:
                    if PurePosixPath(relative).suffix.lower() in FORBIDDEN_MEDIA:
                        raise ReleaseVerificationError(
                            f"unverified media must not be bundled: {relative}"
                        )
                    raise ReleaseVerificationError(
                        f"unexpected file in minimal runtime package: {relative}"
                    )
                if relative == "bin/potreby" and not (member.mode & 0o111):
                    raise ReleaseVerificationError("packaged bin/potreby is not executable")
                stream = archive.extractfile(member)
                if stream is None:
                    raise ReleaseVerificationError(f"cannot read package member: {relative}")
                payload = stream.read(MAX_MEMBER_BYTES + 1)
                if len(payload) != member.size or len(payload) > MAX_MEMBER_BYTES:
                    raise ReleaseVerificationError(
                        f"package member size does not match its header: {relative}"
                    )
                payloads[relative] = payload
                inventory.append({
                    "path": relative,
                    "size_bytes": len(payload),
                    "sha256": hashlib.sha256(payload).hexdigest(),
                })

            missing = sorted(REQUIRED_FILES - payloads.keys())
            if missing:
                raise ReleaseVerificationError("release package is missing: " + ", ".join(missing))
            staged_payload = staged_binary.read_bytes()
            archive_binary = payloads["bin/potreby"]
            if archive_binary != staged_payload:
                raise ReleaseVerificationError(
                    "packaged executable differs from separately staged executable"
                )
            validate_elf_x86_64(archive_binary)
            inventory.sort(key=lambda item: item["path"])
            return archive_binary, inventory
    except (tarfile.TarError, OSError) as error:
        raise ReleaseVerificationError(f"cannot inspect release archive: {error}") from error


def verify_release(
    archive_path: Path,
    binary_path: Path,
    version: str,
    source_ref: str,
    source_sha: str,
    manifest_path: Path,
    checksums_path: Path,
) -> dict[str, Any]:
    if not version or not source_ref:
        raise ReleaseVerificationError("version and source ref are required")
    if re.fullmatch(r"[0-9a-fA-F]{40}|[0-9a-fA-F]{64}", source_sha) is None:
        raise ReleaseVerificationError(
            "source SHA must be a 40- or 64-character hexadecimal object ID"
        )
    _, inventory = inspect_archive(archive_path, binary_path)
    manifest: dict[str, Any] = {
        "schema": "potreby.release-artifact.v1",
        "project": "Ivan-VHS/Potreby",
        "version": version,
        "platform": "linux-x86_64",
        "source": {"ref": source_ref, "sha": source_sha.lower()},
        "artifacts": {
            "binary": {
                "name": binary_path.name,
                "size_bytes": binary_path.stat().st_size,
                "sha256": sha256_file(binary_path),
            },
            "archive": {
                "name": archive_path.name,
                "size_bytes": archive_path.stat().st_size,
                "sha256": sha256_file(archive_path),
            },
        },
        "package_files": inventory,
        "distribution_policy": {
            "unverified_media_included": False,
            "audio_production_runtime_included": False,
            "platform_claims": ["Linux x86_64", "X11"],
        },
    }
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    manifest_path.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    checksum_lines = [
        f"{manifest['artifacts']['binary']['sha256']}  {binary_path.name}",
        f"{manifest['artifacts']['archive']['sha256']}  {archive_path.name}",
        f"{sha256_file(manifest_path)}  {manifest_path.name}",
    ]
    checksums_path.parent.mkdir(parents=True, exist_ok=True)
    checksums_path.write_text("\n".join(checksum_lines) + "\n", encoding="utf-8")
    return manifest


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--source-ref", required=True)
    parser.add_argument("--source-sha", required=True)
    parser.add_argument("--manifest", type=Path, default=Path("release-manifest.json"))
    parser.add_argument("--checksums", type=Path, default=Path("SHA256SUMS"))
    args = parser.parse_args(argv)
    try:
        result = verify_release(
            args.archive, args.binary, args.version, args.source_ref,
            args.source_sha, args.manifest, args.checksums,
        )
    except (OSError, ReleaseVerificationError) as error:
        print(f"release verification failed: {error}", file=sys.stderr)
        return 1
    print(
        f"Potreby release verified: {len(result['package_files'])} package files; "
        f"archive SHA-256 {result['artifacts']['archive']['sha256']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
