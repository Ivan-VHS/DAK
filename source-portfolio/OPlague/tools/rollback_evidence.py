"""Read-only evidence that the packages in a device snapshot are archived."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import sys
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import Any

from tools.federation import _read_json, _validated_snapshot

ROLLBACK_SCHEMA = "oplage.rollback-evidence.v1"
MAX_PACKAGE_FILES = 256
MAX_PACKAGE_BYTES = 2 * 1024 * 1024 * 1024
HASH_CHUNK_BYTES = 1024 * 1024
_SHA256 = re.compile(r"^[0-9a-f]{64}$")


def _canonical(value: Any) -> bytes:
    return json.dumps(
        value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
    ).encode("utf-8")


def _file_digest(path_value: str | os.PathLike[str]) -> tuple[str, str, int]:
    if not isinstance(path_value, (str, os.PathLike)):
        raise TypeError("package archive paths must be text or path-like values")
    path = Path(path_value).expanduser()
    if path.is_symlink():
        raise ValueError(f"symbolic-link package archive paths are not allowed: {path.name}")

    flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        descriptor = os.open(path, flags)
    except OSError as error:
        raise ValueError(f"cannot open package archive file {path.name}: {error}") from error

    try:
        before = os.fstat(descriptor)
        if not stat.S_ISREG(before.st_mode):
            raise ValueError(f"package archive entry must be a regular file: {path.name}")
        if before.st_size <= 0 or before.st_size > MAX_PACKAGE_BYTES:
            raise ValueError(f"package archive file size is outside the supported range: {path.name}")

        digest = hashlib.sha256()
        total = 0
        with os.fdopen(descriptor, "rb", closefd=False) as stream:
            while chunk := stream.read(HASH_CHUNK_BYTES):
                total += len(chunk)
                if total > MAX_PACKAGE_BYTES:
                    raise ValueError(f"package archive file exceeds the size limit: {path.name}")
                digest.update(chunk)

        after = os.fstat(descriptor)
        before_state = (
            before.st_dev, before.st_ino, before.st_size,
            before.st_mtime_ns, before.st_ctime_ns,
        )
        after_state = (
            after.st_dev, after.st_ino, after.st_size,
            after.st_mtime_ns, after.st_ctime_ns,
        )
        if before_state != after_state or total != before.st_size:
            raise ValueError(
                f"package archive file changed while it was being inspected: {path.name}"
            )
        if len(path.name) > 255 or any(
            ord(char) < 32 or ord(char) == 127 for char in path.name
        ):
            raise ValueError("package archive filename is not safe to report")
        return digest.hexdigest(), path.name, total
    finally:
        os.close(descriptor)


def build_rollback_evidence(
    snapshot: Mapping[str, Any], package_paths: Sequence[str | os.PathLike[str]]
) -> dict[str, Any]:
    """Compare archived package bytes with exact hashes in a prior snapshot.

    The function only reads the snapshot and package files. It never stages,
    extracts, installs, removes or restores a driver.
    """
    _validated_snapshot(snapshot, "snapshot")
    if (
        not isinstance(package_paths, (list, tuple))
        or len(package_paths) > MAX_PACKAGE_FILES
    ):
        raise ValueError(f"package_paths must contain at most {MAX_PACKAGE_FILES} files")

    archived_by_digest: dict[str, dict[str, Any]] = {}
    seen_names: set[str] = set()
    for path in package_paths:
        digest, name, size = _file_digest(path)
        if name in seen_names:
            raise ValueError(f"duplicate package archive filename: {name}")
        seen_names.add(name)
        archived_by_digest.setdefault(digest, {
            "file_name": name,
            "sha256": digest,
            "size_bytes": size,
        })

    package_evidence: list[dict[str, Any]] = []
    for index, package in enumerate(snapshot["packages"]):
        package_id = (
            package.get("package_id")
            or package.get("file_name")
            or f"package-{index}"
        )
        if (
            not isinstance(package_id, str)
            or not package_id.strip()
            or len(package_id) > 256
        ):
            raise ValueError(f"snapshot.packages[{index}].package_id is invalid")
        package_id = package_id.strip()
        expected = package.get("package_sha256")
        if not isinstance(expected, str) or _SHA256.fullmatch(expected) is None:
            package_evidence.append({
                "package_id": package_id,
                "expected_sha256": None,
                "archive_file": None,
                "status": "baseline_hash_missing",
            })
            continue

        archived = archived_by_digest.get(expected)
        package_evidence.append({
            "package_id": package_id,
            "expected_sha256": expected,
            "archive_file": archived,
            "status": "verified" if archived else "not_archived",
        })

    all_verified = bool(package_evidence) and all(
        item["status"] == "verified" for item in package_evidence
    )
    report: dict[str, Any] = {
        "schema": ROLLBACK_SCHEMA,
        "mode": "read_only",
        "baseline_snapshot_sha256": snapshot["snapshot_sha256"],
        "rollback_ready": all_verified,
        "rollback_executed": False,
        "install_attempted": False,
        "system_modified": False,
        "archive_file_count": len(package_paths),
        "baseline_package_count": len(package_evidence),
        "verified_package_count": sum(
            item["status"] == "verified" for item in package_evidence
        ),
        "packages": package_evidence,
        "semantics": (
            "Package bytes were hashed and compared with the baseline snapshot. "
            "This report does not prove device compatibility, signature trust, "
            "restore-point availability or successful rollback execution."
        ),
    }
    report["evidence_sha256"] = hashlib.sha256(_canonical(report)).hexdigest()
    return report


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Verify that prior driver package bytes are available for a later rollback"
        )
    )
    parser.add_argument(
        "--snapshot", required=True, help="previous read-only device snapshot JSON"
    )
    parser.add_argument(
        "--package", action="append", default=[],
        help="archived package file; repeat per file",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        snapshot = _read_json(args.snapshot)
        report = build_rollback_evidence(snapshot, args.package)
    except (OSError, TypeError, ValueError) as error:
        print(f"rollback evidence: {error}", file=sys.stderr)
        return 2

    rendered = json.dumps(
        report, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False
    )
    print(rendered)
    return 0 if report["rollback_ready"] else 3


if __name__ == "__main__":
    raise SystemExit(main())
