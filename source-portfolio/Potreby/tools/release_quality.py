#!/usr/bin/env python3
"""Fail-closed validation for Potreby source versions and Linux release bundles."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any

VERSION_RE = re.compile(r"(?im)^\s*project\s*\(\s*Potreby\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)")
HEX64_RE = re.compile(r"^[0-9a-f]{64}$")
GIT_SHA_RE = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
MAX_ARCHIVE_MEMBERS = 256
MAX_ARCHIVE_MEMBER_BYTES = 256 * 1024 * 1024
MAX_ARCHIVE_TOTAL_BYTES = 512 * 1024 * 1024


class QualityError(RuntimeError):
    """A source or release contract failed."""


def require(ok: bool, message: str) -> None:
    if not ok:
        raise QualityError(message)


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise QualityError(f"cannot read valid JSON from {path}: {exc}") from exc
    require(isinstance(value, dict), f"expected a JSON object: {path}")
    return value


def cmake_version(path: Path) -> str:
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as exc:
        raise QualityError(f"cannot read {path}: {exc}") from exc
    match = VERSION_RE.search(text)
    require(match is not None, f"missing Potreby project version in {path}")
    return match.group(1)


def read_project_version(root: Path) -> str:
    root = root.resolve()
    active = root / "02-Current-Source" / "v0.4.0"
    root_version = cmake_version(root / "CMakeLists.txt")
    runtime_version = cmake_version(active / "CMakeLists.txt")
    project = read_json(active / "project.json")
    require(project.get("schema") == "potreby.project.v1", "unexpected project.json schema")
    require(project.get("id") == "potreby", "project.json id must be potreby")
    declared = project.get("version")
    require(isinstance(declared, str), "project.json version must be a string")
    require(root_version == runtime_version == declared,
            f"version drift: root={root_version}, runtime={runtime_version}, project={declared}")
    require((active / "source" / "main.cpp").is_file(), "active native entry point is missing")
    return root_version


def preflight(root: Path, tag: str) -> str:
    version = read_project_version(root)
    require(tag == f"v{version}", f"release tag {tag!r} must match source version v{version}")
    return version


def validate_archive_member(member: tarfile.TarInfo) -> str:
    path = PurePosixPath(member.name.replace("\\", "/"))
    require("\x00" not in member.name, f"NUL in archive path rejected: {member.name!r}")
    require(not path.is_absolute(), f"absolute archive path rejected: {member.name}")
    require(not re.match(r"^[A-Za-z]:", path.as_posix()), f"drive-qualified archive path rejected: {member.name}")
    require(".." not in path.parts, f"path traversal rejected: {member.name}")
    normalized = "/".join(p for p in path.parts if p not in ("", "."))
    require(bool(normalized), f"empty archive path rejected: {member.name}")
    require(member.isdir() or member.isfile(), f"link or special archive entry rejected: {member.name}")
    return normalized


def run_packaged_binary(binary: Path, version: str) -> None:
    for option in ("--help", "--version", "--self-test"):
        try:
            result = subprocess.run([str(binary), option], text=True, capture_output=True,
                                    timeout=20, check=False)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise QualityError(f"packaged binary failed for {option}: {exc}") from exc
        require(result.returncode == 0,
                f"packaged binary {option} failed ({result.returncode}): {(result.stdout + result.stderr).strip()}")
        if option == "--version":
            require(version in result.stdout + result.stderr,
                    f"packaged binary did not report version {version}")


def verify_package(archive_path: Path, version: str) -> None:
    expected = f"Potreby-{version}-Linux-x86_64.tar.gz"
    require(archive_path.is_file() and not archive_path.is_symlink(), f"release archive missing or symlinked: {archive_path}")
    require(archive_path.name == expected, f"archive name must be {expected}")
    try:
        archive = tarfile.open(archive_path, "r:gz")
    except (OSError, tarfile.TarError) as exc:
        raise QualityError(f"cannot open TGZ package: {exc}") from exc
    with archive:
        members: dict[str, tarfile.TarInfo] = {}
        archive_members = archive.getmembers()
        require(len(archive_members) <= MAX_ARCHIVE_MEMBERS, "package contains too many archive entries")
        total_size = 0
        for member in archive_members:
            require(member.size <= MAX_ARCHIVE_MEMBER_BYTES, f"archive member exceeds size limit: {member.name}")
            total_size += member.size
            require(total_size <= MAX_ARCHIVE_TOTAL_BYTES, "package exceeds total uncompressed size limit")
            name = validate_archive_member(member)
            require(name not in members, f"duplicate archive path: {name}")
            members[name] = member
        required = {"bin/potreby", "share/doc/potreby/README.md", "share/doc/potreby/LICENSE"}
        require(required <= members.keys(), "package missing: " + ", ".join(sorted(required - members.keys())))
        binary_member = members["bin/potreby"]
        require(binary_member.isfile() and binary_member.mode & 0o111,
                "packaged bin/potreby is not executable")
        with tempfile.TemporaryDirectory(prefix="potreby-package-check-") as tmp:
            root = Path(tmp)
            for name, member in members.items():
                target = root / name
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                source = archive.extractfile(member)
                require(source is not None, f"cannot read archive member {name}")
                with source, target.open("wb") as output:
                    shutil.copyfileobj(source, output)
                target.chmod(member.mode & 0o777)
            run_packaged_binary(root / "bin" / "potreby", version)


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def write_manifest(args: argparse.Namespace) -> None:
    out = args.directory.resolve()
    require(args.tag.strip(), "tag/ref is required")
    require(GIT_SHA_RE.fullmatch(args.commit) and GIT_SHA_RE.fullmatch(args.source_commit),
            "commit IDs must be valid 40- or 64-digit Git object IDs")
    archive = out / f"Potreby-{args.version}-Linux-x86_64.tar.gz"
    binary = out / "potreby-linux-x86_64"
    require(archive.is_file() and binary.is_file() and not archive.is_symlink() and not binary.is_symlink(),
            "staging requires regular binary and TGZ files (symlinks are rejected)")
    manifest = {
        "schema": "potreby.release-manifest.v1", "schema_version": 1,
        "product": "Potreby", "version": args.version, "tag": args.tag,
        "commit": args.commit, "source_commit": args.source_commit,
        "source_date_epoch": args.source_date_epoch,
        "target": {"os": "linux", "architecture": "x86_64"},
        "build": {"configuration": "Release", "cmake_version": args.cmake_version,
                  "compiler_version": args.compiler_version, "native_backend": "C++20 / X11"},
        "verification": ["source-version-consistency", "native-build-and-ctest", "project-data-validation",
                         "release-tool-unit-tests", "cli-help-version-self-test", "xvfb-window-smoke-test",
                         "safe-package-paths", "packaged-binary-self-test", "sha256-checksum-validation"],
        "assets": [{"name": item.name, "size_bytes": item.stat().st_size, "sha256": digest(item)}
                   for item in (binary, archive)],
        "package_policy": {"redistributed_artwork": False, "audio_production_runtime": False,
                           "online_pvp_claimed": False,
                           "notes": "Linux x86_64 prototype only; archival and candidate assets are not admitted."}
    }
    manifest_path = out / "RELEASE-MANIFEST.json"
    manifest_path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    files = sorted(p for p in out.iterdir() if p.is_file() and p.name != "SHA256SUMS")
    require(len(files) == 3, "release staging must contain exactly the binary, archive and release manifest")
    (out / "SHA256SUMS").write_text("".join(f"{digest(p)}  {p.name}\n" for p in files), encoding="utf-8")


def verify_release(directory: Path, tag: str, version: str) -> None:
    root = directory.resolve()
    archive = root / f"Potreby-{version}-Linux-x86_64.tar.gz"
    binary = root / "potreby-linux-x86_64"
    manifest_file = root / "RELEASE-MANIFEST.json"
    sums_file = root / "SHA256SUMS"
    expected = {archive.name, binary.name, manifest_file.name, sums_file.name}
    actual = {p.name for p in root.iterdir() if p.is_file()}
    require(actual == expected, "release folder has missing or unexpected files")
    manifest = read_json(manifest_file)
    require(manifest.get("schema") == "potreby.release-manifest.v1" and manifest.get("schema_version") == 1,
            "invalid release manifest schema")
    require(manifest.get("version") == version and manifest.get("tag") == tag,
            "release manifest tag/version mismatch")
    require(manifest.get("target") == {"os": "linux", "architecture": "x86_64"},
            "release target mismatch")
    assets = manifest.get("assets")
    require(isinstance(assets, list) and len(assets) == 2, "manifest must describe binary and archive")
    asset_names = {asset.get("name") for asset in assets if isinstance(asset, dict)}
    require(asset_names == {archive.name, binary.name}, "manifest must include the binary and TGZ exactly once")
    for asset in assets:
        require(isinstance(asset, dict) and asset.get("name") in {archive.name, binary.name},
                "unexpected release asset record")
        path = root / asset["name"]
        require(path.is_file() and asset.get("size_bytes") == path.stat().st_size,
                f"release asset size mismatch: {asset.get('name')}")
        value = asset.get("sha256")
        require(isinstance(value, str) and HEX64_RE.fullmatch(value) and digest(path) == value,
                f"release asset digest mismatch: {asset.get('name')}")
    lines = sums_file.read_text(encoding="utf-8").splitlines()
    listed: set[str] = set()
    for line in lines:
        parts = line.split()
        require(len(parts) == 2 and HEX64_RE.fullmatch(parts[0]), f"malformed SHA256SUMS line: {line!r}")
        name = parts[1].lstrip("*")
        require(name in {archive.name, binary.name, manifest_file.name}, f"unexpected checksum path: {name}")
        require(name not in listed, f"duplicate checksum entry: {name}")
        listed.add(name)
        path = root / name
        require(path.is_file() and not path.is_symlink() and digest(path) == parts[0], f"checksum verification failed: {name}")
    require(listed == {archive.name, binary.name, manifest_file.name}, "SHA256SUMS coverage mismatch")
    verify_package(archive, version)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("version"); p.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    p = sub.add_parser("preflight"); p.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1]); p.add_argument("--tag", required=True)
    p = sub.add_parser("verify-package"); p.add_argument("--archive", type=Path, required=True); p.add_argument("--version", required=True)
    p = sub.add_parser("manifest"); p.add_argument("--directory", type=Path, required=True); p.add_argument("--tag", required=True); p.add_argument("--version", required=True); p.add_argument("--commit", required=True); p.add_argument("--source-commit", required=True); p.add_argument("--source-date-epoch", type=int, required=True); p.add_argument("--cmake-version", required=True); p.add_argument("--compiler-version", required=True)
    p = sub.add_parser("verify-release"); p.add_argument("--directory", type=Path, required=True); p.add_argument("--tag", required=True); p.add_argument("--version", required=True)
    args = parser.parse_args(argv)
    try:
        if args.command == "version":
            print(read_project_version(args.root))
        elif args.command == "preflight":
            print(preflight(args.root, args.tag))
        elif args.command == "verify-package":
            verify_package(args.archive, args.version); print("PACKAGE_QUALIFICATION:PASS")
        elif args.command == "manifest":
            write_manifest(args); print("RELEASE_MANIFEST:WRITTEN")
        elif args.command == "verify-release":
            verify_release(args.directory, args.tag, args.version); print("RELEASE_BUNDLE:PASS")
        return 0
    except (QualityError, OSError, ValueError, tarfile.TarError) as exc:
        print(f"RELEASE QUALITY FAILED: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
