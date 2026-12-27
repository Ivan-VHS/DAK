#!/usr/bin/env python3
"""Safely install the Potreby release-quality overlay into a matching checkout.

The installer is intentionally fail-closed: it verifies repository identity,
base revision, and hashes of every replaced file before changing anything.
"""
from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from datetime import datetime, timezone

BASE_COMMIT = "ba95ff70437e05be2639970550b89cc53a30b841a770283575ece01f85e95ba4"
EXPECTED_ORIGIN_PARTS = ("ivan-vhs/potreby", "ivan-vhs:potreby")

# Git blob object IDs of the exact files inspected on the intended base branch.
REPLACED_BASE_BLOBS = {
    "CMakeLists.txt": "660108ad809eb8a940bfe9fe7a7d02fff225f86e5b060a0906c9525a04461c4f",
    ".github/workflows/ci.yml": "ecee3cdc336f94cc7545462ccd69ac15edc57e866d4a13c5599f06f607370e68",
    ".github/workflows/release.yml": "9523abf8f4acc133eb304e35dccf59f6fc879360c690bd6cc7a1d38a6612734a",
    "docs/RELEASE_CHECKLIST.md": "d9355f4823a76fb02efb45ffe21a36936a96eddc6bde639e15f8507d5fc2ade3",
}

OVERLAY_FILES = (
    "CMakeLists.txt",
    ".github/workflows/ci.yml",
    ".github/workflows/release.yml",
    "docs/RELEASE_CHECKLIST.md",
    "docs/ECOSYSTEM_CALIBRATION.md",
    "ecosystem-calibration.v1.json",
    "tools/verify_release.py",
    "tools/test_verify_release.py",
    "tools/validate_ecosystem_calibration.py",
    "tools/test_ecosystem_calibration.py",
)


class ApplyError(RuntimeError):
    """Raised when the target checkout is not a safe match for this overlay."""


def git(repo: Path, *args: str) -> str:
    result = subprocess.run(
        ["git", *args], cwd=repo, check=False, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE,
    )
    if result.returncode:
        raise ApplyError(result.stderr.strip() or f"git {' '.join(args)} failed")
    return result.stdout.strip()


def file_blob_sha(path: Path, repo: Path) -> str:
    return git(repo, "hash-object", str(path))


def validate_repository(repo: Path) -> tuple[str, str]:
    root = Path(git(repo, "rev-parse", "--show-toplevel")).resolve()
    if root != repo.resolve():
        raise ApplyError(f"--repo must point to the repository root: {root}")

    origin = git(repo, "remote", "get-url", "origin").lower()
    if not any(token in origin for token in EXPECTED_ORIGIN_PARTS):
        raise ApplyError(f"unexpected Git origin for Potreby: {origin}")

    head = git(repo, "rev-parse", "HEAD")
    if head != BASE_COMMIT:
        raise ApplyError(
            "checkout is not at the inspected base commit. Expected "
            f"{BASE_COMMIT}, found {head}. Rebase/merge the overlay manually "
            "instead of overwriting a newer or different project state."
        )

    branch = git(repo, "branch", "--show-current")
    expected_branch = "codex/release-quality-calibration-20261225"
    if branch != expected_branch:
        raise ApplyError(
            f"expected working branch {expected_branch!r}, found {branch!r}"
        )

    for relative, expected_sha in REPLACED_BASE_BLOBS.items():
        path = repo / relative
        if not path.is_file() or path.is_symlink():
            raise ApplyError(f"required replacement target is missing or unsafe: {relative}")
        actual_sha = file_blob_sha(path, repo)
        if actual_sha != expected_sha:
            raise ApplyError(
                f"base file changed since inspection: {relative}; "
                f"expected blob {expected_sha}, found {actual_sha}"
            )

    # These anchors guard against applying the overlay to a similarly named repository.
    for relative in (
        "02-Current-Source/v0.4.0/CMakeLists.txt",
        "tools/validate_data.py",
        "Manifests/sprite-atlas-manifest.v1.json",
    ):
        if not (repo / relative).is_file():
            raise ApplyError(f"Potreby project anchor is missing: {relative}")

    return head, branch


def collect_changes(overlay: Path, repo: Path) -> list[tuple[str, Path, Path | None]]:
    changes: list[tuple[str, Path, Path | None]] = []
    for relative in OVERLAY_FILES:
        source = overlay / relative
        if not source.is_file() or source.is_symlink():
            raise ApplyError(f"overlay file is missing or unsafe: {relative}")
        target = repo / relative
        if target.exists() and (target.is_symlink() or not target.is_file()):
            raise ApplyError(f"target path exists but is not a regular file: {relative}")
        if target.is_file():
            source_bytes = source.read_bytes()
            target_bytes = target.read_bytes()
            if source_bytes == target_bytes:
                continue
            if relative not in REPLACED_BASE_BLOBS:
                raise ApplyError(
                    f"new overlay path already exists with different content: {relative}"
                )
        changes.append((relative, source, target if target.exists() else None))
    return changes


def apply_changes(repo: Path, changes: list[tuple[str, Path, Path | None]], backup_root: Path) -> None:
    backup_root.mkdir(parents=True, exist_ok=False)
    staged: list[tuple[Path, Path]] = []
    try:
        # Prepare every replacement before touching the checkout.
        for index, (relative, source, target) in enumerate(changes):
            destination = repo / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            temp_path = destination.with_name(destination.name + f".overlay-{os.getpid()}-{index}.tmp")
            temp_path.write_bytes(source.read_bytes())
            staged.append((temp_path, destination))
            if target is not None:
                backup = backup_root / relative
                backup.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(target, backup)

        for temp_path, destination in staged:
            os.replace(temp_path, destination)
    except Exception:
        for temp_path, _ in staged:
            try:
                temp_path.unlink(missing_ok=True)
            except OSError:
                pass
        # Restore replaced files if any atomic replacement already happened.
        for relative, _, target in changes:
            backup = backup_root / relative
            destination = repo / relative
            if target is not None and backup.is_file():
                shutil.copy2(backup, destination)
            elif target is None and destination.exists():
                destination.unlink()
        raise


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, required=True, help="Root of the Potreby Git checkout")
    parser.add_argument("--apply", action="store_true", help="Write files; without this flag only show the plan")
    parser.add_argument("--stage", action="store_true", help="Run git add for overlay paths after applying")
    parser.add_argument("--backup-dir", type=Path, help="Backup location (defaults inside .git)")
    args = parser.parse_args(argv)

    overlay = Path(__file__).resolve().parent
    repo = args.repo.resolve()
    try:
        head, branch = validate_repository(repo)
        changes = collect_changes(overlay, repo)
        print(f"Target: Ivan-VHS/Potreby at {head} ({branch})")
        if not changes:
            print("Overlay is already installed; no changes are needed.")
            return 0
        print(f"Files to install: {len(changes)}")
        for relative, _, old_target in changes:
            print(f"  {'replace' if old_target else 'add':7} {relative}")
        if not args.apply:
            print("Dry run only. Re-run with --apply to install these files.")
            return 0

        if args.backup_dir:
            backup_root = args.backup_dir.resolve()
        else:
            git_dir = Path(git(repo, "rev-parse", "--git-dir"))
            if not git_dir.is_absolute():
                git_dir = (repo / git_dir).resolve()
            stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
            backup_root = git_dir / "potreby-quality-calibration-backups" / stamp

        apply_changes(repo, changes, backup_root)
        print(f"Installed. Original files backed up at: {backup_root}")
        if args.stage:
            git(repo, "add", "--", *[relative for relative, _, _ in changes])
            print("Overlay paths staged for review; no commit or push was made.")
        else:
            print("No files were staged. Review the diff before committing.")
        return 0
    except (ApplyError, OSError, subprocess.SubprocessError) as error:
        print(f"overlay installation failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
