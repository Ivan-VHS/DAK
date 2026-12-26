#!/usr/bin/env python3
"""Verify Duck Foundry catalog hashes and Cyrillic glyph coverage."""
from __future__ import annotations
import hashlib
import json
import sys
from pathlib import Path
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parents[1]
REQUIRED = set(map(ord,
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
    "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ"
    "абвгдеёжзийклмнопрстуфхцчшщъыьэюя"
    "ІіЇїЄєҐґ"
))


def main() -> int:
    catalog_path = ROOT / "font-catalog.v1.json"
    if not catalog_path.is_file():
        raise RuntimeError("Unpack Duck-Foundry-150.zip into this directory first.")
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    entries = catalog.get("fonts", [])
    if len(entries) != 150:
        raise RuntimeError(f"Expected 150 catalog entries, found {len(entries)}")
    seen = set()
    for item in entries:
        path = ROOT / item["file"]
        if not path.is_file():
            raise RuntimeError(f"Missing font: {path}")
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest != item["sha256"]:
            raise RuntimeError(f"SHA-256 mismatch: {path.name}")
        if digest in seen:
            raise RuntimeError(f"Duplicate binary: {path.name}")
        seen.add(digest)
        font = TTFont(path, lazy=True)
        cmap = set()
        for table in font["cmap"].tables:
            cmap.update(table.cmap.keys())
        missing = REQUIRED - cmap
        font.close()
        if missing:
            chars = ", ".join(f"U+{point:04X}" for point in sorted(missing)[:12])
            raise RuntimeError(f"{path.name} lacks glyphs: {chars}")
    print(f"PASS: {len(entries)} unique binaries; Latin, Russian and Ukrainian glyphs verified.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
