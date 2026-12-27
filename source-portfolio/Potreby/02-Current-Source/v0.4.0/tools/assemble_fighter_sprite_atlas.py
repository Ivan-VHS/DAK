#!/usr/bin/env python3
"""Assemble and verify the checked-in Potreby combat sprite atlas."""

from __future__ import annotations

import argparse
import base64
import binascii
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED_SHA256 = "475b498b007edfee27f1ad9020d4f02195e56bc4fdff8f0e766100d564cc62ec"
EXPECTED_SIZE = (640, 384)


def read_parts(parts_dir: Path) -> bytes:
    parts = sorted(parts_dir.glob("part-*.txt"))
    if not parts:
        raise ValueError(f"no part-*.txt files found in {parts_dir}")
    expected = [f"part-{index:02d}.txt" for index in range(1, len(parts) + 1)]
    actual = [part.name for part in parts]
    if actual != expected:
        raise ValueError(f"atlas parts must be contiguous and ordered: expected {expected}, got {actual}")
    encoded = "".join(part.read_text(encoding="ascii").strip() for part in parts)
    try:
        return base64.b64decode(encoded, validate=True)
    except (binascii.Error, ValueError) as error:
        raise ValueError(f"atlas source is not valid base64: {error}") from error


def validate_png(data: bytes) -> None:
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("assembled atlas is not a PNG file")
    width, height = struct.unpack(">II", data[16:24])
    if (width, height) != EXPECTED_SIZE:
        raise ValueError(f"expected atlas {EXPECTED_SIZE[0]}x{EXPECTED_SIZE[1]}, got {width}x{height}")
    actual = hashlib.sha256(data).hexdigest()
    if actual != EXPECTED_SHA256:
        raise ValueError(f"atlas SHA-256 mismatch: expected {EXPECTED_SHA256}, got {actual}")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--parts-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        data = read_parts(args.parts_dir)
        validate_png(data)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        temporary = args.output.with_suffix(args.output.suffix + ".tmp")
        temporary.write_bytes(data)
        temporary.replace(args.output)
    except (OSError, ValueError) as error:
        print(f"assemble_fighter_sprite_atlas: {error}", file=sys.stderr)
        return 1
    print(f"assembled {args.output} ({len(data)} bytes, SHA-256 {EXPECTED_SHA256})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
