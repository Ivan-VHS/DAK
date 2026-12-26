#!/usr/bin/env python3
"""Import Duck Foundry 150 into the Duck OS source tree after integrity checks."""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import stat
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
ALLOWED_ROOT_FILES = {
    "FONT_INDEX.md",
    "README.md",
    "duck-foundry-150.css",
    "font-catalog.v1.json",
    "font-preview.html",
    "font-sources.lock.json",
    "install_fonts.py",
}
ALLOWED_PREFIXES = ("fonts/", "licenses/", "tools/")


def safe_member(name: str) -> str:
    path = PurePosixPath(name)
    if path.is_absolute() or ".." in path.parts or not path.parts:
        raise ValueError(f"Unsafe archive path: {name!r}")
    normalized = path.as_posix()
    if normalized not in ALLOWED_ROOT_FILES and not normalized.startswith(ALLOWED_PREFIXES):
        raise ValueError(f"Unexpected archive member: {name!r}")
    return normalized


def load_catalog(archive: zipfile.ZipFile) -> tuple[dict, dict]:
    catalog = json.loads(archive.read("font-catalog.v1.json").decode("utf-8"))
    lock = json.loads(archive.read("font-sources.lock.json").decode("utf-8"))
    fonts = catalog.get("fonts", [])
    assets = lock.get("assets", [])
    if catalog.get("count") != 150 or len(fonts) != 150:
        raise ValueError(f"Expected 150 catalog entries, found {len(fonts)}")
    if lock.get("count") != 150 or len(assets) != 150:
        raise ValueError(f"Expected 150 source-lock entries, found {len(assets)}")
    if len({item["sha256"] for item in fonts}) != 150:
        raise ValueError("Catalog contains duplicate font binaries")
    catalog_by_file = {item["file"]: item["sha256"] for item in fonts}
    lock_by_file = {item["file"]: item["sha256"] for item in assets}
    if catalog_by_file != lock_by_file:
        raise ValueError("Catalog and source-lock manifest disagree")
    return catalog, lock


def verify_and_stage(archive_path: Path, target: Path, dry_run: bool) -> int:
    with zipfile.ZipFile(archive_path) as archive:
        names: dict[str, zipfile.ZipInfo] = {}
        for item in archive.infolist():
            if item.is_dir():
                continue
            name = safe_member(item.filename)
            mode = item.external_attr >> 16
            if stat.S_ISLNK(mode):
                raise ValueError(f"Symlinks are not allowed in the archive: {name}")
            if name in names:
                raise ValueError(f"Duplicate archive member: {name}")
            names[name] = item

        catalog, _ = load_catalog(archive)
        expected_fonts = {item["file"]: item["sha256"] for item in catalog["fonts"]}
        missing = sorted(set(expected_fonts) - set(names))
        if missing:
            raise ValueError(f"Archive is missing {len(missing)} font files: {missing[:5]}")

        required_files = {
            "font-catalog.v1.json",
            "font-sources.lock.json",
            "duck-foundry-150.css",
            "font-preview.html",
        }
        missing_metadata = sorted(required_files - set(names))
        if missing_metadata:
            raise ValueError(f"Archive is missing required metadata: {missing_metadata}")

        with tempfile.TemporaryDirectory(prefix=".duck-foundry-stage-", dir=target.parent) as temp:
            stage = Path(temp)
            selected = set(expected_fonts) | set(ALLOWED_ROOT_FILES)
            selected.update(name for name in names if name.startswith(("licenses/", "tools/")) )
            for name in sorted(selected):
                if name not in names:
                    continue
                info = names[name]
                data = archive.read(info)
                if name in expected_fonts:
                    digest = hashlib.sha256(data).hexdigest()
                    if digest != expected_fonts[name]:
                        raise ValueError(f"SHA-256 mismatch for {name}")
                output = stage / name
                output.parent.mkdir(parents=True, exist_ok=True)
                output.write_bytes(data)

            if len(list((stage / "fonts").glob("*"))) != 150:
                raise ValueError("Staged font count is not exactly 150")

            if dry_run:
                print(f"PASS: validated 150 font binaries; target would be {target}")
                return 0

            target.mkdir(parents=True, exist_ok=True)
            for source in stage.rglob("*"):
                if source.is_file():
                    relative = source.relative_to(stage)
                    destination = target / relative
                    destination.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(source, destination)

    print(f"Imported 150 verified font binaries into {target}")
    print("Next: run python tools/verify_fonts.py, then rebuild Duck/Mora.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="path to Duck-Foundry-150.zip")
    parser.add_argument("--target", type=Path, default=ROOT, help="Foundry directory in the Duck source tree")
    parser.add_argument("--dry-run", action="store_true", help="verify the archive without writing files")
    args = parser.parse_args()
    archive = args.archive.expanduser().resolve()
    target = args.target.expanduser().resolve()
    if not archive.is_file():
        raise FileNotFoundError(archive)
    target.parent.mkdir(parents=True, exist_ok=True)
    return verify_and_stage(archive, target, args.dry_run)


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, zipfile.BadZipFile, json.JSONDecodeError) as exc:
        print(f"duck-foundry-import: {exc}", file=sys.stderr)
        raise SystemExit(1)
