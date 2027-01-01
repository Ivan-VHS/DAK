#!/usr/bin/env python3
"""Import SHA-256 peer repositories as exact tracked-tree snapshots."""

from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
PINS = ROOT / ".architecture" / "sha256-peer-source-pins.v1.json"
RECEIPTS = ROOT / ".architecture" / "source-import-receipts"


def run(command: list[str]) -> str:
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(f"{' '.join(command)}: {result.stderr.strip()}")
    return result.stdout.strip()


def safe_extract(archive: Path, target: Path) -> None:
    target.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive, "r:") as source:
        members = source.getmembers()
        for member in members:
            path = PurePosixPath(member.name)
            if path.is_absolute() or ".." in path.parts:
                raise RuntimeError(f"unsafe archive path: {member.name}")
        source.extractall(target, members=members, filter="data")


def main() -> int:
    if sys.version_info < (3, 12):
        raise RuntimeError("Python 3.12+ is required")
    manifest = json.loads(PINS.read_text(encoding="utf-8"))
    if manifest.get("source_object_format") != "sha256":
        raise RuntimeError("unexpected source object format")
    RECEIPTS.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="duck-peer-import-") as temp:
        root = Path(temp)
        for item in manifest["imports"]:
            project_id = item["id"]
            repo_url = item["url"]
            commit = item["source_commit"]
            destination_rel = item["target_path"]
            destination = ROOT / destination_rel
            if not destination.is_relative_to(ROOT) or destination == ROOT:
                raise RuntimeError(f"unsafe destination for {project_id}")
            clone = root / project_id
            archive = root / f"{project_id}.tar"

            run(["git", "clone", "--no-checkout", "--filter=blob:none", repo_url, str(clone)])
            object_format = subprocess.run(
                ["git", "-C", str(clone), "rev-parse", "--show-object-format"],
                capture_output=True, text=True, check=True
            ).stdout.strip()
            if object_format != "sha256":
                raise RuntimeError(f"{project_id}: expected sha256 repository, got {object_format}")
            run(["git", "-C", str(clone), "fetch", "--depth=1", "origin", commit])
            actual = subprocess.run(
                ["git", "-C", str(clone), "rev-parse", f"{commit}^{{commit}}"],
                capture_output=True, text=True, check=True
            ).stdout.strip()
            if actual != commit:
                raise RuntimeError(f"{project_id}: exact source commit was not fetched")
            nested = subprocess.run(
                ["git", "-C", str(clone), "ls-tree", "-r", commit],
                capture_output=True, text=True, check=True
            ).stdout
            if any(line.startswith("160000 commit ") for line in nested.splitlines()):
                raise RuntimeError(f"{project_id}: nested submodules need separate import handling")
            run(["git", "-C", str(clone), "archive", "--format=tar", "--output", str(archive), commit])

            if destination.exists():
                shutil.rmtree(destination)
            safe_extract(archive, destination)

            entries = [p for p in destination.rglob("*") if p.is_file() or p.is_symlink()]
            tracked_bytes = sum(p.stat().st_size for p in entries if not p.is_symlink())
            receipt = {
                "schema": "duck.source-import-receipt.v1",
                "repository": item["repository"],
                "source_ref": item["source_ref"],
                "source_commit": commit,
                "source_object_format": "sha256",
                "target_object_format": "sha1",
                "target_path": destination_rel,
                "tracked_files": len(entries),
                "tracked_bytes": tracked_bytes,
                "status": "complete"
            }
            (RECEIPTS / f"{project_id}.json").write_text(
                json.dumps(receipt, indent=2) + "\n", encoding="utf-8"
            )
            print(f"{project_id}: {len(entries)} tracked files, {tracked_bytes} bytes")

    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f"SHA256_SOURCE_IMPORT:FAIL: {error}", file=sys.stderr)
        raise SystemExit(1)
