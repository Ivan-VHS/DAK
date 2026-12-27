#!/usr/bin/env python3
"""Safely apply the Potreby release-quality overlay to an existing checkout."""

from __future__ import annotations

import argparse
import hashlib
import shutil
import sys
from datetime import datetime, timezone
from pathlib import Path

OVERLAY_ROOT = Path(__file__).resolve().parent
EXCLUDED = {"APPLY.md", "SHA256SUMS", "apply_overlay.py"}
REQUIRED_CHECKOUT_FILES = (
    "CMakeLists.txt",
    "02-Current-Source/v0.4.0/CMakeLists.txt",
    "02-Current-Source/v0.4.0/project.json",
    "03-DAK-Integration/manifest.v1.json",
    "tools/install_transaction.py",
)


class ApplyError(RuntimeError):
    pass


def checksum(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def read_checksums() -> dict[str, str]:
    manifest = OVERLAY_ROOT / "SHA256SUMS"
    values: dict[str, str] = {}
    for line in manifest.read_text(encoding="utf-8").splitlines():
        digest, name = line.split("  ", 1)
        values[name] = digest
    return values


def overlay_files() -> list[Path]:
    return sorted(
        path for path in OVERLAY_ROOT.rglob("*")
        if path.is_file()
        and "__pycache__" not in path.parts
        and path.name not in EXCLUDED
    )


def apply(repo_root: Path, dry_run: bool = False) -> list[str]:
    repo_root = repo_root.resolve()
    for relative in REQUIRED_CHECKOUT_FILES:
        path = repo_root / relative
        if not path.is_file():
            raise ApplyError(f"not a Potreby checkout or required base file missing: {relative}")

    checksums = read_checksums()
    files = overlay_files()
    relative_paths = [path.relative_to(OVERLAY_ROOT).as_posix() for path in files]
    expected_checksums = set(relative_paths) | {"APPLY.md", "apply_overlay.py"}
    if set(checksums) != expected_checksums:
        missing = sorted(expected_checksums - set(checksums))
        stale = sorted(set(checksums) - expected_checksums)
        raise ApplyError(f"overlay checksum inventory mismatch; unlisted={missing}, absent={stale}")

    for relative, expected_digest in checksums.items():
        source = (OVERLAY_ROOT / relative).resolve()
        if not source.is_relative_to(OVERLAY_ROOT) or not source.is_file():
            raise ApplyError(f"overlay checksum path is missing or unsafe: {relative}")
        if checksum(source) != expected_digest:
            raise ApplyError(f"overlay SHA-256 mismatch: {relative}")

    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    backup_root = repo_root / ".potreby-calibration-backup" / stamp
    changed: list[str] = []
    for source in files:
        relative = source.relative_to(OVERLAY_ROOT)
        destination = repo_root / relative
        if dry_run:
            changed.append(relative.as_posix())
            continue
        destination.parent.mkdir(parents=True, exist_ok=True)
        if destination.exists():
            backup = backup_root / relative
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(destination, backup)
        temporary = destination.with_name(destination.name + ".potreby-new")
        shutil.copy2(source, temporary)
        temporary.replace(destination)
        changed.append(relative.as_posix())

    if not dry_run:
        print(f"Backup directory: {backup_root}")
    return changed


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repo_root", nargs="?", type=Path, default=Path.cwd())
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    try:
        changed = apply(args.repo_root, args.dry_run)
    except (ApplyError, OSError, ValueError) as error:
        print(f"POTREBY_OVERLAY:FAIL {error}", file=sys.stderr)
        return 1
    mode = "DRY_RUN" if args.dry_run else "APPLIED"
    print(f"POTREBY_OVERLAY:{mode} ({len(changed)} files)")
    for relative in changed:
        print(f"  {relative}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
