#!/usr/bin/env python3
"""Install the centrally published VHS Type Foundry 150 package."""
from __future__ import annotations
import argparse, io, json, sys, urllib.error, urllib.request, zipfile
from pathlib import Path, PurePosixPath

PACKAGE_URL = "https://raw.githubusercontent.com/Ivan-VHS/DAK/main/assets/type-foundry/VHS-Type-Foundry-150.zip"

def safe_target(root: Path, name: str) -> Path:
    part = PurePosixPath(name)
    if part.is_absolute() or ".." in part.parts:
        raise ValueError(f"Unsafe archive member: {name}")
    target = (root / Path(*part.parts)).resolve()
    if root.resolve() not in target.parents and target != root.resolve():
        raise ValueError(f"Archive member escapes destination: {name}")
    return target

def main() -> int:
    parser = argparse.ArgumentParser(description="Install VHS Type Foundry 150")
    parser.add_argument("--destination", type=Path, default=Path("assets/type-foundry"))
    args = parser.parse_args()
    req = urllib.request.Request(PACKAGE_URL, headers={"User-Agent": "VHS-Type-Foundry-Installer/1.0"})
    try:
        with urllib.request.urlopen(req, timeout=90) as response:
            payload = response.read()
    except urllib.error.HTTPError as exc:
        print("DAK font archive is not published yet; merge DAK PR #563 and wait for its build.", file=sys.stderr)
        return 2
    except (urllib.error.URLError, TimeoutError) as exc:
        print(f"Download failed: {exc}", file=sys.stderr)
        return 2
    root = args.destination
    try:
        with zipfile.ZipFile(io.BytesIO(payload)) as archive:
            names = archive.namelist()
            catalog_name = next((n for n in names if PurePosixPath(n).name == "catalog.json"), None)
            if not catalog_name:
                raise ValueError("catalog.json missing")
            catalog = json.loads(archive.read(catalog_name).decode("utf-8"))
            ttf = sum(n.lower().endswith(".ttf") for n in names)
            woff = sum(n.lower().endswith(".woff2") for n in names)
            if len(catalog) != 150 or ttf != 150 or woff != 150:
                raise ValueError(f"Expected 150 families / TTF / WOFF2, got {len(catalog)} / {ttf} / {woff}")
            root.mkdir(parents=True, exist_ok=True)
            for name in names:
                target = safe_target(root, name)
                if name.endswith("/"):
                    target.mkdir(parents=True, exist_ok=True)
                else:
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_bytes(archive.read(name))
    except (zipfile.BadZipFile, UnicodeDecodeError, json.JSONDecodeError, ValueError) as exc:
        print(f"Package validation failed: {exc}", file=sys.stderr)
        return 3
    print(f"Installed 150 families (150 TTF + 150 WOFF2) to {root}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
