#!/usr/bin/env python3
"""Offline, integrity-checked VentuSample sample-pack installer.

Packs are installed into immutable id/version directories. The installer never
executes content, never contacts the network, and refuses to alter a library
while an explicit VentuSample session lock is present.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import stat
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath
from typing import Any

MANIFEST_NAME = "sample-pack.json"
SCHEMA = "ventusample.sample-pack.v1"
MAX_ENTRIES = 20_000
MAX_TOTAL_BYTES = 2 * 1024 * 1024 * 1024
MAX_MANIFEST_BYTES = 1024 * 1024


class PackInstallError(ValueError):
    """Invalid sample pack or unsafe installation state."""


def safe_member_name(name: str) -> str:
    if not isinstance(name, str) or not name or "\\" in name or "\x00" in name:
        raise PackInstallError("archive contains an invalid path")
    path = PurePosixPath(name)
    if path.is_absolute() or str(path) != name or any(part in {"", ".", ".."} for part in path.parts):
        raise PackInstallError(f"unsafe archive path: {name!r}")
    return name


def _hash_file(path: Path) -> tuple[int, str]:
    digest = hashlib.sha256()
    size = 0
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            size += len(chunk)
            if size > MAX_TOTAL_BYTES:
                raise PackInstallError("sample file exceeds the package size limit")
            digest.update(chunk)
    return size, digest.hexdigest()


def _read_manifest(archive: zipfile.ZipFile) -> dict[str, Any]:
    candidates = [item for item in archive.infolist() if item.filename == MANIFEST_NAME]
    if len(candidates) != 1 or candidates[0].file_size > MAX_MANIFEST_BYTES:
        raise PackInstallError(f"archive must contain one bounded {MANIFEST_NAME}")
    try:
        manifest = json.loads(archive.read(candidates[0]).decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise PackInstallError(f"invalid sample pack manifest: {error}") from error
    if not isinstance(manifest, dict) or set(manifest) != {"schema", "id", "version", "files"}:
        raise PackInstallError("sample pack manifest has unexpected fields")
    if manifest["schema"] != SCHEMA:
        raise PackInstallError(f"manifest schema must be {SCHEMA}")
    for field in ("id", "version"):
        value = manifest[field]
        if not isinstance(value, str) or not value or len(value) > 80:
            raise PackInstallError(f"{field} must contain 1..80 characters")
        if any(char not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-" for char in value):
            raise PackInstallError(f"{field} contains an unsafe character")
    files = manifest["files"]
    if not isinstance(files, list) or not files or len(files) > MAX_ENTRIES:
        raise PackInstallError("manifest files must be a non-empty bounded list")
    seen: set[str] = set()
    for item in files:
        if not isinstance(item, dict) or set(item) != {"path", "size_bytes", "sha256"}:
            raise PackInstallError("manifest contains a malformed file entry")
        path = safe_member_name(item["path"])
        if path == MANIFEST_NAME or path in seen:
            raise PackInstallError(f"duplicate or reserved package path: {path}")
        seen.add(path)
        if not isinstance(item["size_bytes"], int) or isinstance(item["size_bytes"], bool) or item["size_bytes"] < 0:
            raise PackInstallError(f"invalid size for {path}")
        digest = item["sha256"]
        if not isinstance(digest, str) or len(digest) != 64 or any(c not in "0123456789abcdef" for c in digest):
            raise PackInstallError(f"invalid SHA-256 for {path}")
    return manifest


def install_sample_pack(archive_path: str | Path, library_root: str | Path) -> dict[str, Any]:
    archive_file = Path(archive_path)
    library = Path(library_root)
    if archive_file.is_symlink() or not archive_file.is_file():
        raise PackInstallError("archive must be a regular local file")
    if library.exists() and library.is_symlink():
        raise PackInstallError("sample library root must not be a symbolic link")
    library.mkdir(parents=True, exist_ok=True)
    if (library / ".ventusample-session.lock").exists():
        raise PackInstallError("an active session lock is present; close the session before installing")
    try:
        with zipfile.ZipFile(archive_file, "r") as archive:
            entries = archive.infolist()
            if len(entries) > MAX_ENTRIES + 1:
                raise PackInstallError("archive contains too many entries")
            names: set[str] = set()
            total = 0
            for entry in entries:
                name = safe_member_name(entry.filename.rstrip("/")) if entry.filename.rstrip("/") else ""
                mode = (entry.external_attr >> 16) & 0xFFFF
                kind = stat.S_IFMT(mode)
                if stat.S_ISLNK(mode) or kind not in {0, stat.S_IFREG, stat.S_IFDIR}:
                    raise PackInstallError(f"unsupported archive entry type: {entry.filename}")
                if name in names:
                    raise PackInstallError(f"duplicate archive entry: {name}")
                names.add(name)
                if not entry.is_dir():
                    total += entry.file_size
                    if total > MAX_TOTAL_BYTES:
                        raise PackInstallError("archive exceeds the extracted-size limit")
            manifest = _read_manifest(archive)
            declared = {item["path"]: item for item in manifest["files"]}
            archived = {entry.filename for entry in entries if not entry.is_dir()} - {MANIFEST_NAME}
            if archived != set(declared):
                raise PackInstallError("archive file list does not match the manifest")

            package_root = library / manifest["id"]
            if package_root.is_symlink():
                raise PackInstallError("sample pack destination must not be a symbolic link")
            package_root.mkdir(parents=True, exist_ok=True)
            if package_root.resolve().parent != library.resolve():
                raise PackInstallError("sample pack destination escapes the selected library")
            destination = package_root / manifest["version"]
            if destination.exists() or destination.is_symlink():
                raise PackInstallError(f"sample pack version already exists: {destination}")
            parent = destination.parent
            stage = Path(tempfile.mkdtemp(prefix=".ventu-pack-", dir=parent))
            try:
                for relative, expected in declared.items():
                    source = archive.open(relative, "r")
                    output = stage.joinpath(*PurePosixPath(relative).parts)
                    output.parent.mkdir(parents=True, exist_ok=True)
                    with source, output.open("xb") as target:
                        shutil.copyfileobj(source, target, 1024 * 1024)
                    size, digest = _hash_file(output)
                    if size != expected["size_bytes"] or digest != expected["sha256"]:
                        raise PackInstallError(f"integrity check failed for {relative}")
                os.replace(stage, destination)
            except Exception:
                shutil.rmtree(stage, ignore_errors=True)
                raise
    except (zipfile.BadZipFile, OSError, RuntimeError) as error:
        if isinstance(error, PackInstallError):
            raise
        raise PackInstallError(f"cannot read or install sample pack: {error}") from error

    return {"status": "installed", "pack_id": manifest["id"], "version": manifest["version"],
            "destination": str(destination), "files": len(manifest["files"]),
            "network_used": False, "application_code_executed": False}


def _self_test() -> None:
    import tempfile
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        sample = b"kick sample"
        digest = hashlib.sha256(sample).hexdigest()
        manifest = {"schema": SCHEMA, "id": "test-pack", "version": "1.0.0",
                    "files": [{"path": "drums/kick.wav", "size_bytes": len(sample), "sha256": digest}]}
        archive_path = root / "pack.zip"
        with zipfile.ZipFile(archive_path, "w") as archive:
            archive.writestr(MANIFEST_NAME, json.dumps(manifest))
            archive.writestr("drums/kick.wav", sample)
        result = install_sample_pack(archive_path, root / "library")
        assert result["status"] == "installed"
        assert (root / "library/test-pack/1.0.0/drums/kick.wav").read_bytes() == sample
        try:
            safe_member_name("../escape")
        except PackInstallError:
            pass
        else:
            raise AssertionError("archive traversal was not rejected")
    print("VentuSample pack installer self-test: PASS")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, nargs="?")
    parser.add_argument("--library", type=Path, default=Path.home() / "Music" / "VentuSample" / "Library")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        _self_test()
        return 0
    if not args.archive:
        parser.error("a local sample-pack ZIP archive is required")
    try:
        result = install_sample_pack(args.archive, args.library)
    except PackInstallError as error:
        print(f"ventusample-pack-installer: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
