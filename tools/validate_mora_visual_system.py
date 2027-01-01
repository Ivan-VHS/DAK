#!/usr/bin/env python3
"""Validate Mora's canonical tokens and native/browser renderer wiring."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_json(path: Path) -> dict:
    with path.open("r", encoding="utf-8") as stream:
        value = json.load(stream)
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def main() -> int:
    theme_path = ROOT / "mora" / "theme.json"
    system_path = ROOT / "design-system" / "mora" / "mora-system.v2.json"
    css_path = ROOT / "design-system" / "mora" / "mora-system.css"
    qss_path = ROOT / "design-system" / "mora" / "mora-native.qss"
    adapter_path = ROOT / "integrations" / "mora" / "visual-adapter.v1.json"

    theme = read_json(theme_path)
    system = read_json(system_path)
    adapter = read_json(adapter_path)
    palettes = theme.get("palettes", {})
    require(set(palettes) == {"DAK"}, "Mora theme must expose exactly one user-facing palette: DAK")
    require(theme.get("defaultPalette") == "DAK", "Mora default palette must remain DAK")
    palette = palettes.get("DAK", {})

    require(system.get("schema") == "mora.visual-system.v2", "unexpected Mora system schema")
    require(system.get("version") == "2.0.0", "unexpected Mora system version")
    require(adapter.get("schema") == "mora.visual-adapter.v1", "unexpected DAK adapter schema")
    require(adapter.get("visual_system", {}).get("canonical_contract") == "design-system/mora/mora-system.v2.json",
            "DAK adapter does not target the canonical contract")

    def luminance(color: str) -> float:
        require(isinstance(color, str) and re.fullmatch(r"#[0-9A-Fa-f]{6}", color) is not None,
                f"invalid Mora color token: {color!r}")
        channels = [int(color[index:index + 2], 16) / 255.0 for index in (1, 3, 5)]
        linear = [channel / 12.92 if channel <= 0.04045
                  else ((channel + 0.055) / 1.055) ** 2.4 for channel in channels]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    def contrast(foreground: str, background: str) -> float:
        first, second = sorted((luminance(foreground), luminance(background)), reverse=True)
        return (first + 0.05) / (second + 0.05)

    for foreground, background, minimum in (
        ("text", "page", 4.5),
        ("secondary", "surface", 4.5),
        ("muted", "surface", 4.5),
        ("onAccent", "accent", 4.5),
        ("onBrand", "brand", 4.5),
        ("focus", "page", 3.0),
    ):
        require(foreground in palette and background in palette,
                f"missing Mora contrast pair: {foreground}/{background}")
        ratio = contrast(palette[foreground], palette[background])
        require(ratio >= minimum,
                f"Mora contrast {foreground}/{background} is {ratio:.2f}:1, below {minimum:.1f}:1")

    css = css_path.read_text(encoding="utf-8")
    qss = qss_path.read_text(encoding="utf-8")
    qml = (ROOT / "desktop-native" / "ui-foundry" / "qml" / "components" / "Theme.qml").read_text(encoding="utf-8")
    html = (ROOT / "desktop" / "index.html").read_text(encoding="utf-8")
    cpp = (ROOT / "desktop-native" / "src" / "main.cpp").read_text(encoding="utf-8")
    cmake = (ROOT / "desktop-native" / "CMakeLists.txt").read_text(encoding="utf-8")

    mappings = {
        "page": ("--mora-page", "page"),
        "surface": ("--mora-surface", "surface"),
        "elevated": ("--mora-elevated", "surfaceRaised"),
        "text": ("--mora-text", "text"),
        "secondary": ("--mora-secondary", "textSecondary"),
        "muted": ("--mora-muted", "textMuted"),
        "brand": ("--mora-brand", "accent"),
        "brandHover": ("--mora-brand-hover", "accentHover"),
        "border": ("--mora-border", "border"),
        "focus": ("--mora-focus", "accentHover"),
    }
    for json_key, (css_var, qml_name) in mappings.items():
        value = palette.get(json_key)
        require(isinstance(value, str) and value.startswith("#"), f"missing palette color: {json_key}")
        css_match = re.search(rf"{re.escape(css_var)}\s*:\s*(#[0-9A-Fa-f]{{6}})", css)
        require(css_match is not None and css_match.group(1).upper() == value.upper(),
                f"{css_var} is not synchronized with mora/theme.json")
        require(value.upper() in qml.upper(), f"QML theme does not contain canonical {json_key} color")
        require("{{" + json_key + "}}" in qss, f"native QSS is missing placeholder for {json_key}")

    qss_placeholders = set(re.findall(r"\{\{([A-Za-z]+)\}\}", qss))
    loader = (ROOT / "desktop-native" / "src" / "mora_theme.hpp").read_text(encoding="utf-8")
    for placeholder in qss_placeholders:
        require(f'QStringLiteral("{placeholder}")' in loader,
                f"native loader has no palette mapping for QSS placeholder {placeholder}")

    geometry = system.get("geometry", {})
    require(geometry.get("minimum_target_px") == theme.get("interaction", {}).get("minimumTargetPx"),
            "minimum interactive target differs between system contract and mora/theme.json")
    require(geometry.get("spacing_px") == theme.get("spacing"),
            "spacing scale differs between system contract and mora/theme.json")
    require(geometry.get("window_radius_px") == theme.get("shape", {}).get("windowRadius"),
            "window radius differs between system contract and mora/theme.json")
    require(geometry.get("card_radius_px") == theme.get("shape", {}).get("cardRadius"),
            "card radius differs between system contract and mora/theme.json")
    require(geometry.get("control_radius_px") == theme.get("shape", {}).get("controlRadius"),
            "control radius differs between system contract and mora/theme.json")

    require("../design-system/mora/mora-system.css" in html, "browser preview is not using the canonical CSS")
    require("MoraTheme::apply(app, root)" in cpp, "native Qt host is not loading the canonical QSS")
    require("mora-native.qss" in cmake, "native QSS is not installed with the package")
    require(len(system.get("ecosystem", {}).get("repositories", [])) == 10,
            "Mora ecosystem registry must enumerate all ten connected repositories")

    print("Mora visual system: canonical palette, browser tokens, QML colors and native QSS wiring are consistent.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"Mora visual system validation failed: {error}", file=sys.stderr)
        raise SystemExit(1)
