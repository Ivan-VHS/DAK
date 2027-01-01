#!/usr/bin/env python3
"""Validate the canonical 15-locale typography contract and local font payload."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
REGISTRY = ROOT / "design-system" / "typography" / "registry.v1.json"
ASSET_ROOT = ROOT / "assets" / "fonts" / "unified-15"
FONT_EXTENSIONS = {".ttf", ".otf", ".woff", ".woff2"}


def load_registry() -> dict:
    with REGISTRY.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def validate(
    data: dict,
    strict_assets: bool = False,
    asset_root: Path = ASSET_ROOT,
) -> list[str]:
    errors: list[str] = []
    warnings: list[str] = []
    languages = data.get("languages")

    if not isinstance(languages, list):
        return ["ERROR: languages must be an array"]

    if data.get("language_profile_count") != 15 or len(languages) != 15:
        errors.append("registry must contain exactly 15 language profiles")

    entries = [entry for entry in languages if isinstance(entry, dict)]
    if len(entries) != len(languages):
        errors.append("every language profile must be an object")

    locales = [entry.get("locale") for entry in entries]
    if len(locales) != 15 or len(set(locales)) != 15:
        errors.append("locale tags must be present and unique")

    required = {
        "en", "uk", "ru", "es", "fr", "de", "pl", "pt", "tr", "it",
        "ar", "hi", "zh-Hans", "ja", "ko",
    }
    if set(locales) != required:
        errors.append("locale set does not match the approved 15-language target")

    for entry in entries:
        locale = entry.get("locale") or "<unknown>"
        for field in ("locale", "name", "script", "direction", "font_stack", "sample"):
            if not entry.get(field):
                errors.append(f"{locale}: missing {field}")

        if entry.get("direction") not in {"ltr", "rtl"}:
            errors.append(f"{locale}: direction must be ltr or rtl")

        stack = entry.get("font_stack")
        if not isinstance(stack, list) or not stack:
            errors.append(f"{locale}: font_stack must be a non-empty array")

    font_files = []
    if asset_root.exists():
        font_files = sorted(
            path for path in asset_root.rglob("*")
            if path.is_file() and path.suffix.lower() in FONT_EXTENSIONS
        )

    if not font_files:
        message = "no TTF/OTF/WOFF/WOFF2 binaries found under assets/fonts/unified-15"
        if strict_assets:
            errors.append(message)
        else:
            warnings.append(message + "; custom-font release remains blocked")
    else:
        declared = data.get("binary_delivery", {}).get("located_font_files")
        if declared is not None and declared != len(font_files):
            warnings.append(
                f"registry reports {declared} font binaries but {len(font_files)} are present locally"
            )

    return [f"ERROR: {message}" for message in errors] + [
        f"WARN: {message}" for message in warnings
    ]


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate the shared 15-language typography registry."
    )
    parser.add_argument(
        "--strict-assets",
        action="store_true",
        help="fail unless real font binaries are present in the unified asset directory",
    )
    args = parser.parse_args()

    try:
        data = load_registry()
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot load registry: {exc}", file=sys.stderr)
        return 2

    messages = validate(data, strict_assets=args.strict_assets)
    for message in messages:
        print(message)

    if any(message.startswith("ERROR: ") for message in messages):
        return 1

    print(
        f"OK: {len(data['languages'])} locale profiles; "
        "font binaries are pending restoration"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
