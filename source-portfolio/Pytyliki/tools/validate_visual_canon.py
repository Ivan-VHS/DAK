#!/usr/bin/env python3
"""Validate UI source colors against the DAK Sovereign Canon."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ALLOWED = {
    # Graphite / gold / neutral dark profile.
    "#050505", "#070707", "#101010", "#171717", "#343434",
    "#FFFFFF", "#E5E5E5", "#A6A6A6", "#A3A3A3",
    "#FFD700", "#FFE36E", "#FFE6A3", "#FF7777", "#FF9A9A",
    "#6EDAA3", "#79B8FF", "#3B3000",
    # Warm-paper light profile.
    "#F7F1E6", "#FFFDF8", "#2B2118", "#514334", "#6D5E4E",
    "#D6C6AE", "#805400", "#966B24", "#A63D36", "#F2E6D1",
}
HEX = re.compile(r"#[0-9A-Fa-f]{6}\b")
RGB = re.compile(r"\bRGB\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)", re.IGNORECASE)

AAA_TEXT_PAIRS = (
    ("#FFFFFF", "#050505"),
    ("#E5E5E5", "#101010"),
    ("#A6A6A6", "#050505"),
    ("#070707", "#FFD700"),
    ("#2B2118", "#F7F1E6"),
    ("#514334", "#F7F1E6"),
)
def rgb_hex(red: str, green: str, blue: str) -> str:
    values = tuple(int(item) for item in (red, green, blue))
    if any(item < 0 or item > 255 for item in values):
        raise ValueError(f"RGB component outside 0..255: {values}")
    return "#" + "".join(f"{item:02X}" for item in values)


def luminance(color: str) -> float:
    channels = [int(color[index:index + 2], 16) / 255 for index in (1, 3, 5)]
    linear = [
        channel / 12.92 if channel <= 0.04045
        else ((channel + 0.055) / 1.055) ** 2.4
        for channel in channels
    ]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast_ratio(foreground: str, background: str) -> float:
    first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
    return (first + 0.05) / (second + 0.05)


def inspect(path: Path) -> list[str]:
    source = path.read_text(encoding="utf-8")
    found = [value.upper() for value in HEX.findall(source)]
    for match in RGB.finditer(source):
        found.append(rgb_hex(*match.groups()))
    if not found:
        raise ValueError(f"{path}: no explicit UI color declarations found")
    invalid = sorted(set(found) - ALLOWED)
    if invalid:
        raise ValueError(f"{path}: non-canonical UI colors: {', '.join(invalid)}")
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path, help="UI theme source files to inspect")
    args = parser.parse_args()

    try:
        for path in args.files:
            colors = inspect(path)
            print(f"OK {path}: {len(colors)} canonical color declarations")
        for foreground, background in AAA_TEXT_PAIRS:
            ratio = contrast_ratio(foreground, background)
            if ratio < 7.0:
                raise ValueError(
                    f"required AAA text pair failed: {foreground} on {background} = {ratio:.2f}:1"
                )
        print("OK canonical ordinary-text pairs satisfy WCAG AAA (7:1)")
    except (OSError, UnicodeError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
