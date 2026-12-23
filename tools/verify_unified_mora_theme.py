#!/usr/bin/env python3
"""Verify that native and web Mora adapters match the canonical theme contract."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(relative: str) -> str:
    path = ROOT / relative
    if not path.is_file():
        raise SystemExit(f"missing theme adapter: {relative}")
    return path.read_text(encoding="utf-8")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"DAK theme mismatch: {message}")


def main() -> int:
    theme = json.loads(read("mora/theme.json"))
    require(theme.get("schema") == "mora.theme.v1", "unsupported canonical theme schema")
    palette = theme["palettes"][theme["defaultPalette"]]

    css = read("mobile/anthem.tokens.css")
    css_tokens = {
        "--anthem-chassis": palette["page"],
        "--anthem-screen": palette["page"],
        "--anthem-panel": palette["surface"],
        "--anthem-panel-raised": palette["elevated"],
        "--anthem-text": palette["text"],
        "--anthem-secondary": palette["secondary"],
        "--anthem-muted": palette["muted"],
        "--anthem-brand": palette["brand"],
        "--anthem-brand-strong": palette["brandHover"],
        "--anthem-on-brand": palette["onBrand"],
        "--anthem-border": palette["border"],
        "--anthem-focus": palette["focus"],
        "--anthem-danger": palette["danger"],
        "--anthem-success": palette["success"],
    }
    for name, value in css_tokens.items():
        require(
            re.search(rf"{re.escape(name)}:\\s*{re.escape(value)};", css, re.IGNORECASE)
            is not None,
            f"mobile token {name} must be {value}",
        )

    kotlin = read("mobile-dak/android/app/src/main/java/org/ivanvhs/dakanthem/MainActivity.kt")
    android_tokens = {
        "Graphite": palette["page"],
        "Panel": palette["surface"],
        "Signal": palette["brand"],
        "Amber": palette["brandHover"],
        "Muted": palette["muted"],
    }
    for name, value in android_tokens.items():
        expected = f"private val {name} = Color(0xFF{value.lstrip('#').upper()})"
        require(expected in kotlin, f"Android token {name} must match {value}")

    desktop = read("desktop-native/src/desktop_palette.c")
    match = re.search(r"kDefaultPalette\\s*=\\s*\\{(.*?)\\};", desktop, re.DOTALL)
    require(match is not None, "native desktop default palette initializer missing")
    desktop_values = [value.upper() for value in re.findall(r'"(#[0-9A-Fa-f]{6})"', match.group(1))]
    expected_desktop = [
        palette["page"], palette["surface"], palette["elevated"], palette["text"],
        palette["muted"], palette["border"], palette["brand"], palette["brandHover"],
        palette["onBrand"], palette["danger"], palette["selection"],
    ]
    require(
        desktop_values == [value.upper() for value in expected_desktop],
        "native desktop palette differs from mora/theme.json",
    )

    kernel = read("kernel/graphics/mora_kernel_shell.c")
    kernel_tokens = {
        "COLOR_CANVAS": palette["page"],
        "COLOR_PAPER": palette["surface"],
        "COLOR_LINEN": palette["elevated"],
        "COLOR_SAND": palette["border"],
        "COLOR_CLAY": palette["brand"],
        "COLOR_CHAMPAGNE": palette["brandHover"],
        "COLOR_INK": palette["text"],
        "COLOR_MUTED": palette["muted"],
        "COLOR_BURGUNDY": palette["selection"],
    }
    for name, value in kernel_tokens.items():
        expected = f"#define {name}"
        line = next((line for line in kernel.splitlines() if line.startswith(expected)), "")
        require(value.lstrip("#").lower() in line.lower(), f"kernel token {name} must match {value}")

    desktop_css = read("desktop-native/src/desktop_window.cpp")
    require("#FFD700" in desktop_css, "desktop Mora accent must use canonical brand yellow")
    require("#FFE600" not in desktop_css, "legacy non-canonical desktop yellow remains")

    print("DAK Mora palette matches across canonical JSON, web, Android, Qt and kernel shell.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
