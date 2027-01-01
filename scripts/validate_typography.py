#!/usr/bin/env python3
"""Validate the canonical 15-locale typography contract."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
REGISTRY = ROOT / "design-system" / "typography" / "registry.v1.json"
ASSET_ROOT = ROOT / "assets" / "fonts" / "unified-15"

def load_registry() -> dict:
    with REGISTRY.open("r", encoding="utf-8") as handle:
        return json.load(handle)

def validate(data: dict, strict_assets: bool = False) -> list[str]:
    errors: list[str] = []
    warnings: list[str] = []
    languages = data.get("languages")
    if not isinstance(languages, list):
        return ["languages must be an array"]
    if data.get("language_profile_count") != 15 or len(languages) != 15:
        errors.append("registry must contain exactly 15 language profiles")
    locales = [entry.get("locale") for entry in languages if isinstance(entry, dict)]
    if len(locales) != 15 or len(set(locales)) != 15:
        errors.append("locale tags must be present and unique")
    required = {"en", "uk", "ru", "es", "fr", "de", "pl", "pt", "tr", "it", "ar", "hi", "zh-Hans", "ja", "ko"}
    if set(locales) != required:
        errors.append("locale set does not match the approved 15-language target")
    for entry in languages:
        if not isinstance(entry, dict):
            errors.append("every language profile must be an object")
            continue
        for field in ("locale", "name", "script", "direction", "font_stack", "sample"):
            if not entry.get(field):
                errors.append(f"{entry.get('locale', '<unknown>')}: missing {field}")
        if entry.get("direction") not in {"ltr", "rtl"}:
            errors.append(f"{entry.get('locale', '<unknown>')}: direction must be ltr or rtl")
        if not isinstance(entry.get("font_stack"), list) or not entry.get("font_stack"):
            errors.append(f"{entry.get('locale', '<unknown>')}: font_stack must be a non-empty array")
    if data.get("binary_delivery", {}).get("located_font_files", 0) == 0:
        warnings.append("font binaries are not vendored; this is an integration contract, not a completed font release")
        if strict_assets:
            errors.append("strict asset mode requires real TTF/OTF/WOFF/WOFF2 files")
    if errors:
        return errors + warnings
    return warnings

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--strict-assets", action="store_true")
    args = parser.parse_args()
    try:
        data = load_registry()
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot load registry: {exc}", file=sys.stderr)
        return 2
    messages = validate(data, strict_assets=args.strict_assets)
    errors = [message for message in messages if message.startswith(("registry", "locale", "every", "ERROR", "strict", "en:", "uk:", "ru:", "es:", "fr:", "de:", "pl:", "pt:", "tr:", "it:", "ar:", "hi:", "zh-Hans:", "ja:", "ko:"))]
    for message in messages:
        print(("ERROR: " if message in errors else "WARN: ") + message)
    if errors:
        return 1
    print(f"OK: {len(data['languages'])} locale profiles; binary status={data['status']}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
