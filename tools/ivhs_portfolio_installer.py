#!/usr/bin/env python3
"""Safe, user-space installer for versioned Ivan-VHS ZIP and TAR.GZ packages.

The installer verifies the archive digest, rejects unsafe archive entries, writes
an immutable version directory, and atomically updates a local active-version
pointer. It never downloads, executes, elevates, writes to system directories,
or removes previously installed versions.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import stat
import sys
import tarfile
import tempfile
import time
import zipfile
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any, BinaryIO

PROJECT_RE = re.compile(r"^[a-z][a-z0-9-]{0,63}$")
VERSION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,127}$")
SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
MAX_MEMBERS = 20_000
MAX_EXPANDED_BYTES = 1024 * 1024 * 1024
CHUNK_SIZE = 1024 * 1024
INSTALL_MARKER = ".ivhs-install.json"


class InstallerError(ValueError):
    """Invalid package or unsafe installation request."""


def default_install_root() -> Path:
    if os.name == "nt":
        base = os.environ.get("LOCALAPPDATA")
        return Path(base) / "Ivan-VHS" / "Apps" if base else Path.home() / "AppData" / "Local" / "Ivan-VHS" / "Apps"
    base = os.environ.get("XDG_DATA_HOME")
    return Path(base) / "ivan-vhs" / "apps" if base else Path.home() / ".local" / "share" / "ivan-vhs" / "apps"


def _validate_identity(project: str, version: str, expected_sha256: str) -> None:
    if not isinstance(project, str) or not PROJECT_RE.fullmatch(project):
        raise InstallerError("project must be a lowercase repository module id")
    if not isinstance(version, str) or not VERSION_RE.fullmatch(version) or version in {".", ".."}:
        raise InstallerError("version must be a safe, single path component")
    if not isinstance(expected_sha256, str) or not SHA256_RE.fullmatch(expected_sha256):
        raise InstallerError("expected SHA-256 must contain exactly 64 lowercase hexadecimal characters")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while True:
            chunk = stream.read(CHUNK_SIZE)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def _archive_path(name: str) -> PurePosixPath | None:
    if not isinstance(name, str) or "\x00" in name or "\\" in name:
        raise InstallerError("archive contains an invalid path")
    raw = name
    while raw.startswith("./"):
        raw = raw[2:]
    raw = raw.rstrip("/") if raw.endswith("/") else raw
    if raw in {"", "."}:
        return None
    if raw.startswith("/") or re.match(r"^[A-Za-z]:", raw):
        raise InstallerError(f"absolute archive path is forbidden: {name!r}")
    parts = raw.split("/")
    if any(part in {"", ".", ".."} for part in parts):
        raise InstallerError(f"unsafe archive path is forbidden: {name!r}")
    if any(":" in part for part in parts):
        raise InstallerError(f"platform-specific alternate data paths are forbidden: {name!r}")
    return PurePosixPath(*parts)


def _safe_directory(path: Path) -> None:
    if path.is_symlink():
        raise InstallerError(f"installation path must not be a symbolic link: {path}")
    path.mkdir(parents=True, exist_ok=True)
    if path.is_symlink() or not path.is_dir():
        raise InstallerError(f"installation path is not a regular directory: {path}")


def _target_path(root: Path, name: str) -> Path | None:
    relative = _archive_path(name)
    if relative is None:
        return None
    target = root.joinpath(*relative.parts)
    resolved = target.resolve(strict=False)
    if not resolved.is_relative_to(root.resolve()):
        raise InstallerError(f"archive path escapes the staging directory: {name!r}")
    return target


def _copy_stream(source: BinaryIO, target: Path, declared_size: int, total_written: int) -> int:
    target.parent.mkdir(parents=True, exist_ok=True)
    written = 0
    with target.open("xb") as output:
        while True:
            chunk = source.read(CHUNK_SIZE)
            if not chunk:
                break
            written += len(chunk)
            if written > declared_size or total_written + written > MAX_EXPANDED_BYTES:
                raise InstallerError("archive expands beyond its declared or configured size limit")
            output.write(chunk)
    if written != declared_size:
        raise InstallerError("archive member size does not match its directory entry")
    return written


def _extract_zip(archive: Path, destination: Path) -> tuple[int, int]:
    seen: set[str] = set()
    count = 0
    total = 0
    try:
        with zipfile.ZipFile(archive, "r") as bundle:
            entries = bundle.infolist()
            if len(entries) > MAX_MEMBERS:
                raise InstallerError("archive contains too many entries")
            for info in entries:
                target = _target_path(destination, info.filename)
                if target is None:
                    if info.is_dir():
                        continue
                    raise InstallerError("archive contains an empty file path")
                key = target.relative_to(destination).as_posix().casefold()
                if key == INSTALL_MARKER.casefold() or key in seen:
                    raise InstallerError(f"archive contains a reserved or duplicate path: {info.filename!r}")
                seen.add(key)
                if info.flag_bits & 0x1:
                    raise InstallerError("encrypted ZIP entries are not supported")
                mode = (info.external_attr >> 16) & 0xFFFF
                entry_type = stat.S_IFMT(mode)
                if entry_type not in (0, stat.S_IFREG, stat.S_IFDIR):
                    raise InstallerError(f"links and special ZIP entries are forbidden: {info.filename!r}")
                if info.is_dir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                if info.file_size < 0 or info.file_size + total > MAX_EXPANDED_BYTES:
                    raise InstallerError("archive exceeds the configured expanded-size limit")
                with bundle.open(info, "r") as source:
                    total += _copy_stream(source, target, info.file_size, total)
                os.chmod(target, 0o755 if mode & 0o111 else 0o644)
                count += 1
    except zipfile.BadZipFile as error:
        raise InstallerError("package is not a valid ZIP archive") from error
    if count == 0:
        raise InstallerError("package archive contains no regular files")
    return count, total


def _extract_tar(archive: Path, destination: Path) -> tuple[int, int]:
    seen: set[str] = set()
    count = 0
    total = 0
    try:
        with tarfile.open(archive, mode="r:gz") as bundle:
            entries = bundle.getmembers()
            if len(entries) > MAX_MEMBERS:
                raise InstallerError("archive contains too many entries")
            for member in entries:
                target = _target_path(destination, member.name)
                if target is None:
                    if member.isdir():
                        continue
                    raise InstallerError("archive contains an empty file path")
                key = target.relative_to(destination).as_posix().casefold()
                if key == INSTALL_MARKER.casefold() or key in seen:
                    raise InstallerError(f"archive contains a reserved or duplicate path: {member.name!r}")
                seen.add(key)
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                if not member.isfile():
                    raise InstallerError(f"links and special TAR entries are forbidden: {member.name!r}")
                if member.size < 0 or member.size + total > MAX_EXPANDED_BYTES:
                    raise InstallerError("archive exceeds the configured expanded-size limit")
                source = bundle.extractfile(member)
                if source is None:
                    raise InstallerError(f"cannot read archive member: {member.name!r}")
                with source:
                    total += _copy_stream(source, target, member.size, total)
                os.chmod(target, 0o755 if member.mode & 0o111 else 0o644)
                count += 1
    except (tarfile.TarError, OSError) as error:
        if isinstance(error, InstallerError):
            raise
        raise InstallerError(f"package is not a valid TAR.GZ archive: {error}") from error
    if count == 0:
        raise InstallerError("package archive contains no regular files")
    return count, total


def _write_json_atomic(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + f".tmp-{os.getpid()}")
    try:
        with temporary.open("x", encoding="utf-8", newline="\n") as stream:
            json.dump(value, stream, indent=2, ensure_ascii=False, sort_keys=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        try:
            temporary.unlink()
        except FileNotFoundError:
            pass


def install_archive(
    archive: Path,
    project: str,
    version: str,
    expected_sha256: str,
    root: Path | None = None,
    activate: bool = True,
) -> dict[str, Any]:
    """Verify and install one local archive as an immutable user-space version."""
    _validate_identity(project, version, expected_sha256)
    archive = Path(archive).expanduser().resolve(strict=True)
    if not archive.is_file():
        raise InstallerError("package archive must be a regular file")
    actual_digest = sha256_file(archive)
    if actual_digest != expected_sha256:
        raise InstallerError("package SHA-256 does not match the expected digest")
    if not (archive.name.lower().endswith(".zip") or archive.name.lower().endswith(".tar.gz")):
        raise InstallerError("only .zip and .tar.gz packages are supported")

    requested_root = Path(root).expanduser() if root is not None else default_install_root()
    if requested_root.is_symlink():
        raise InstallerError("installation root must not be a symbolic link")
    install_root = requested_root.resolve()
    _safe_directory(install_root)
    project_dir = install_root / project
    versions_dir = project_dir / "versions"
    _safe_directory(project_dir)
    _safe_directory(versions_dir)
    target = versions_dir / version
    if target.is_symlink():
        raise InstallerError("existing version path must not be a symbolic link")
    if target.exists():
        marker = target / INSTALL_MARKER
        if marker.is_symlink():
            raise InstallerError("installed version metadata must not be a symbolic link")
        try:
            record = json.loads(marker.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as error:
            raise InstallerError("version directory exists but has no valid installer record") from error
        if not isinstance(record, dict):
            raise InstallerError("version directory has an invalid installer record")
        if record.get("project") != project or record.get("version") != version or record.get("archive_sha256") != actual_digest:
            raise InstallerError("version already exists with different package contents")
        if activate:
            _activate(project_dir, project, version)
        return {"status": "already-installed", "project": project, "version": version, "path": str(target)}

    staging = Path(tempfile.mkdtemp(prefix=f".{version}.staging-", dir=versions_dir))
    payload = staging / "payload"
    payload.mkdir()
    try:
        if archive.name.lower().endswith(".zip"):
            file_count, expanded_bytes = _extract_zip(archive, payload)
        else:
            file_count, expanded_bytes = _extract_tar(archive, payload)
        record = {
            "schema": "ivan-vhs.portfolio-install-record.v1",
            "schema_version": 1,
            "project": project,
            "version": version,
            "archive_name": archive.name,
            "archive_sha256": actual_digest,
            "installed_at": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
            "file_count": file_count,
            "expanded_bytes": expanded_bytes,
            "execution_policy": "never-executed-by-installer",
        }
        _write_json_atomic(payload / INSTALL_MARKER, record)
        os.replace(payload, target)
    except Exception:
        shutil.rmtree(staging, ignore_errors=True)
        raise
    else:
        shutil.rmtree(staging, ignore_errors=True)

    if activate:
        _activate(project_dir, project, version)
    return {"status": "installed", "project": project, "version": version, "path": str(target)}


def _activate(project_dir: Path, project: str, version: str) -> None:
    version_dir = project_dir / "versions" / version
    if version_dir.is_symlink() or not version_dir.is_dir():
        raise InstallerError("requested version is not installed")
    marker = version_dir / INSTALL_MARKER
    if marker.is_symlink():
        raise InstallerError("installed version metadata must not be a symbolic link")
    try:
        record = json.loads(marker.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise InstallerError("installed version metadata is missing or invalid") from error
    if not isinstance(record, dict):
        raise InstallerError("installed version metadata is not an object")
    if record.get("project") != project or record.get("version") != version:
        raise InstallerError("installed version metadata does not match the requested project and version")
    pointer = {
        "schema": "ivan-vhs.portfolio-active-version.v1",
        "project": project,
        "active_version": version,
        "relative_path": f"versions/{version}",
        "updated_at": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
    }
    _write_json_atomic(project_dir / "current.json", pointer)


def list_installed(root: Path | None = None) -> list[dict[str, Any]]:
    requested_root = Path(root).expanduser() if root is not None else default_install_root()
    if requested_root.is_symlink():
        raise InstallerError("installation root must not be a symbolic link")
    install_root = requested_root.resolve()
    if not install_root.exists():
        return []
    if install_root.is_symlink() or not install_root.is_dir():
        raise InstallerError("installation root must be a regular directory")
    installed: list[dict[str, Any]] = []
    for project_dir in sorted(install_root.iterdir()):
        if project_dir.is_symlink() or not project_dir.is_dir() or not PROJECT_RE.fullmatch(project_dir.name):
            continue
        versions_dir = project_dir / "versions"
        if versions_dir.is_symlink() or not versions_dir.is_dir():
            continue
        for version_dir in sorted(versions_dir.iterdir()):
            if version_dir.is_symlink() or not version_dir.is_dir():
                continue
            marker = version_dir / INSTALL_MARKER
            if marker.is_symlink():
                continue
            try:
                record = json.loads(marker.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError):
                continue
            if isinstance(record, dict) and record.get("project") == project_dir.name and record.get("version") == version_dir.name:
                installed.append(record)
    return installed


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Install verified Ivan-VHS portable packages into a user-owned directory.")
    parser.add_argument("--root", type=Path, default=None, help="user package root (defaults to the platform user-data directory)")
    subparsers = parser.add_subparsers(dest="command", required=True)

    install = subparsers.add_parser("install", help="verify and install a local ZIP or TAR.GZ package")
    install.add_argument("--archive", type=Path, required=True)
    install.add_argument("--project", required=True)
    install.add_argument("--version", required=True)
    install.add_argument("--sha256", required=True)
    install.add_argument("--no-activate", action="store_true")

    activate = subparsers.add_parser("activate", help="select an already installed version without deleting others")
    activate.add_argument("--project", required=True)
    activate.add_argument("--version", required=True)

    subparsers.add_parser("list", help="list installed project versions")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = _build_parser().parse_args(argv)
    try:
        if args.command == "install":
            result = install_archive(
                args.archive, args.project, args.version, args.sha256,
                root=args.root, activate=not args.no_activate,
            )
        elif args.command == "activate":
            _validate_identity(args.project, args.version, "0" * 64)
            requested_root = Path(args.root).expanduser() if args.root is not None else default_install_root()
            if requested_root.is_symlink():
                raise InstallerError("installation root must not be a symbolic link")
            install_root = requested_root.resolve()
            _safe_directory(install_root)
            project_dir = install_root / args.project
            if project_dir.is_symlink():
                raise InstallerError("project path must not be a symbolic link")
            _activate(project_dir, args.project, args.version)
            result = {"status": "activated", "project": args.project, "version": args.version}
        else:
            result = {"status": "ok", "installed": list_installed(args.root)}
    except (InstallerError, OSError) as error:
        print(f"portfolio-installer: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, indent=2, ensure_ascii=False, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
