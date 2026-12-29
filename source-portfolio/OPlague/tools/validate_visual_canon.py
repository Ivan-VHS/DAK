#!/usr/bin/env python3
"""Validate UI source colors against the Duck Sovereign / Technical Atlas canon."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ALLOWED = {
    "#070707", "#151515", "#242424", "#3A3A3A", "#3A3100",
    "#A6A6A6", "#F5F5F5", "#D7D7D7", "#FFFFFF", "#FFD400", "#FFE45C",
    "#B42332", "#8F1D2A", "#38C58A", "#FF6B72", "#6CA8FF", "#FFF7D6", "#256B4D",
    "#FAF8F2", "#F0EEE6", "#171717", "#414141", "#5D5D5D",
    "#805D00", "#694B00", "#A12630", "#851C27", "#D5D0C4", "#765400",
    "#F3E7B8", "#2B2108", "#656565", "#176B45", "#205D99", "#385845",
}
HEX = re.compile(r"#[0-9A-Fa-f]{6}\b")
RGB = re.compile(r"\bRGB\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)", re.IGNORECASE)

AA_TEXT_PAIRS = (
    ("#FFFFFF", "#070707"),
    ("#F5F5F5", "#151515"),
    ("#A6A6A6", "#070707"),
    ("#070707", "#FFD400"),
    ("#FFF7D6", "#3A3100"),
    ("#171717", "#FAF8F2"),
    ("#5D5D5D", "#FAF8F2"),
    ("#FFFFFF", "#805D00"),
    ("#FFFFFF", "#A12630"),
    ("#2B2108", "#F3E7B8"),
    ("#176B45", "#FAF8F2"),
    ("#765400", "#FAF8F2"),
    ("#205D99", "#FAF8F2"),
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
        for foreground, background in AA_TEXT_PAIRS:
            ratio = contrast_ratio(foreground, background)
            if ratio < 4.5:
                raise ValueError(
                    f"required AA text pair failed: {foreground} on {background} = {ratio:.2f}:1"
                )
        print("OK MORA Light/Dark ordinary-text pairs satisfy WCAG AA (4.5:1)")
    except (OSError, UnicodeError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
