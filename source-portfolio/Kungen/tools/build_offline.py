#!/usr/bin/env python3
"""Build a self-contained offline Kungen handbook and zip archive."""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DIST = ROOT / "dist"
OFFLINE_SITE = DIST / "offline"
ARCHIVE = DIST / "kungen-offline.zip"


def main() -> int:
    if not (ROOT / "mkdocs.yml").is_file():
        print("mkdocs.yml was not found.", file=sys.stderr)
        return 2

    DIST.mkdir(parents=True, exist_ok=True)
    if OFFLINE_SITE.exists():
        shutil.rmtree(OFFLINE_SITE)

    env = os.environ.copy()
    env["OFFLINE"] = "true"
    command = [
        sys.executable, "-m", "mkdocs", "build",
        "--strict", "--clean", "--site-dir", str(OFFLINE_SITE),
    ]

    print("Building offline handbook...")
    subprocess.run(command, cwd=ROOT, env=env, check=True)

    if not (OFFLINE_SITE / "index.html").is_file():
        print("Build completed without index.html.", file=sys.stderr)
        return 3

    if ARCHIVE.exists():
        ARCHIVE.unlink()

    with zipfile.ZipFile(ARCHIVE, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(OFFLINE_SITE.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(OFFLINE_SITE))

    print(f"Offline folder: {OFFLINE_SITE}")
    print(f"Offline archive: {ARCHIVE}")
    print("Extract the archive and open index.html.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(f"MkDocs build failed with exit code {error.returncode}.", file=sys.stderr)
        raise SystemExit(error.returncode)
