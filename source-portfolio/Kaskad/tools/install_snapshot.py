#!/usr/bin/env python3
"""Install an immutable, checksummed Kaskad research snapshot from a local archive.

The tool is offline-first: it never downloads releases, modifies the current
Python environment, installs executables, or replaces an existing snapshot.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import sys
import tarfile
import tempfile
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

MAX_FILES = 100_000
MAX_TOTAL_BYTES = 8 * 1024 * 1024 * 1024
CHUNK_SIZE = 1024 * 1024


class SnapshotInstallError(ValueError):
    """Invalid snapshot archive or unsafe installation target."""


def safe_archive_path(value: str) -> str:
    if not isinstance(value, str) or not value or "\\" in value or ":" in value:
        raise SnapshotInstallError("archive contains an invalid path")
    normalized = value.rstrip("/")
    path = PurePosixPath(normalized)
    if not normalized or path.is_absolute() or str(path) != normalized:
        raise SnapshotInstallError(f"non-canonical archive path: {value!r}")
    if any(part in {"", ".", ".."} for part in path.parts):
        raise SnapshotInstallError(f"unsafe archive path: {value!r}")
    return normalized


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while chunk := stream.read(CHUNK_SIZE):
            digest.update(chunk)
    return digest.hexdigest()


def install_snapshot(archive_path: str | Path, expected_sha256: str,
                     version: str, target_root: str | Path) -> dict[str, Any]:
    archive_file = Path(archive_path)
    root = Path(target_root)
    if archive_file.is_symlink() or not archive_file.is_file():
        raise SnapshotInstallError("snapshot archive must be a regular local file")
    if (not isinstance(expected_sha256, str) or len(expected_sha256) != 64
            or any(char not in "0123456789abcdef" for char in expected_sha256)):
        raise SnapshotInstallError("expected_sha256 must be 64 lowercase hexadecimal characters")
    if (not isinstance(version, str) or not version or len(version) > 80
            or any(char not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.+_-"
                   for char in version)):
        raise SnapshotInstallError("version contains unsupported characters")
    actual_digest = sha256_file(archive_file)
    if actual_digest != expected_sha256:
        raise SnapshotInstallError("archive SHA-256 does not match the supplied digest")
    if root.exists() and root.is_symlink():
        raise SnapshotInstallError("target root must not be a symbolic link")
    root.mkdir(parents=True, exist_ok=True)
    destination = root / version
    if destination.exists() or destination.is_symlink():
        raise SnapshotInstallError(f"snapshot version already exists: {destination}")

    stage = Path(tempfile.mkdtemp(prefix=".kaskad-snapshot-", dir=root))
    count = 0
    total = 0
    seen: set[str] = set()
    try:
        try:
            archive = tarfile.open(archive_file, mode="r:*")
        except (tarfile.TarError, OSError) as error:
            raise SnapshotInstallError(f"cannot open snapshot archive: {error}") from error
        with archive:
            members = archive.getmembers()
            if len(members) > MAX_FILES:
                raise SnapshotInstallError("snapshot contains too many archive entries")
            for member in members:
                relative = safe_archive_path(member.name)
                if relative == ".kaskad-install-receipt.json":
                    raise SnapshotInstallError("archive uses a reserved installer receipt path")
                if relative in seen:
                    raise SnapshotInstallError(f"duplicate archive path: {relative}")
                seen.add(relative)
                output = stage.joinpath(*PurePosixPath(relative).parts)
                if member.isdir():
                    output.mkdir(parents=True, exist_ok=True)
                    continue
                if not member.isfile():
                    raise SnapshotInstallError(f"unsupported archive entry: {member.name}")
                if member.size < 0:
                    raise SnapshotInstallError(f"negative size in archive entry: {member.name}")
                total += member.size
                if total > MAX_TOTAL_BYTES:
                    raise SnapshotInstallError("snapshot exceeds the expanded-size limit")
                source = archive.extractfile(member)
                if source is None:
                    raise SnapshotInstallError(f"cannot read archive entry: {member.name}")
                output.parent.mkdir(parents=True, exist_ok=True)
                with source, output.open("xb") as target:
                    shutil.copyfileobj(source, target, CHUNK_SIZE)
                count += 1
            if count == 0:
                raise SnapshotInstallError("snapshot archive contains no regular files")

        receipt = {
            "schema": "kaskad.snapshot-install-receipt.v1",
            "version": version,
            "archive_sha256": actual_digest,
            "file_count": count,
            "expanded_bytes": total,
            "installed_at": datetime.now(timezone.utc).isoformat(),
            "network_used": False,
            "source_files_modified": False,
        }
        (stage / ".kaskad-install-receipt.json").write_text(
            json.dumps(receipt, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
            encoding="utf-8",
        )
        os.replace(stage, destination)
    except Exception:
        shutil.rmtree(stage, ignore_errors=True)
        raise

    return {"status": "installed", "destination": str(destination), **receipt}


def _self_test() -> None:
    import tempfile
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        archive_path = root / "snapshot.tar.gz"
        source = root / "source.txt"
        source.write_text("K3 snapshot fixture\n", encoding="utf-8")
        with tarfile.open(archive_path, "w:gz") as archive:
            archive.add(source, arcname="docs/source.txt")
        digest = sha256_file(archive_path)
        result = install_snapshot(archive_path, digest, "0.9.1", root / "snapshots")
        assert result["status"] == "installed"
        assert (root / "snapshots/0.9.1/docs/source.txt").read_text(encoding="utf-8") == "K3 snapshot fixture\n"
        try:
            safe_archive_path("../escape")
        except SnapshotInstallError:
            pass
        else:
            raise AssertionError("archive traversal was not rejected")
    print("Kaskad snapshot installer self-test: PASS")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, nargs="?")
    parser.add_argument("--sha256")
    parser.add_argument("--version")
    parser.add_argument("--target", type=Path, default=Path.home() / "Documents" / "Kaskad" / "snapshots")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        _self_test()
        return 0
    if not args.archive or not args.sha256 or not args.version:
        parser.error("archive, --sha256 and --version are required")
    try:
        result = install_snapshot(args.archive, args.sha256, args.version, args.target)
    except (SnapshotInstallError, OSError) as error:
        print(f"kaskad-snapshot-installer: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
