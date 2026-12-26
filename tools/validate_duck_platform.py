#!/usr/bin/env python3
"""Validate Duck's platform-layer inventory without implying hardware support."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "platform" / "duck" / "platform_manifest.v1.json"
ALLOWED_MATURITY = {"implemented", "partial", "specified", "not_started"}
REQUIRED_LAYER_FIELDS = {
    "id", "label", "primary_language", "additional_languages", "maturity",
    "source_paths", "implemented", "not_claimed", "acceptance_gate",
}


def validate_manifest(root: Path = ROOT) -> list[str]:
    manifest_path = root / "platform" / "duck" / "platform_manifest.v1.json"
    try:
        payload: dict[str, Any] = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"cannot load manifest: {exc}"]

    errors: list[str] = []
    if payload.get("schema_version") != 1:
        errors.append("schema_version must equal 1")
    if payload.get("product") != "Duck":
        errors.append("product identity must be Duck")
    if payload.get("support_guarantee") is not False:
        errors.append("support_guarantee must remain false until hardware is qualified")

    allowed = set(payload.get("maturity_values", []))
    if allowed != ALLOWED_MATURITY:
        errors.append("maturity_values must match the canonical maturity vocabulary")

    layers = payload.get("layers")
    if not isinstance(layers, list) or not layers:
        return errors + ["layers must be a non-empty array"]

    seen: set[str] = set()
    for index, layer in enumerate(layers):
        if not isinstance(layer, dict):
            errors.append(f"layers[{index}] must be an object")
            continue
        missing = REQUIRED_LAYER_FIELDS - set(layer)
        if missing:
            errors.append(f"layers[{index}] missing fields: {', '.join(sorted(missing))}")
            continue
        layer_id = layer["id"]
        if not isinstance(layer_id, str) or not layer_id:
            errors.append(f"layers[{index}].id must be a non-empty string")
            continue
        if layer_id in seen:
            errors.append(f"duplicate layer id: {layer_id}")
        seen.add(layer_id)
        if layer["maturity"] not in allowed:
            errors.append(f"{layer_id}: invalid maturity {layer['maturity']!r}")
        if not isinstance(layer["source_paths"], list) or not layer["source_paths"]:
            errors.append(f"{layer_id}: source_paths must be a non-empty array")
        else:
            for relative in layer["source_paths"]:
                if not isinstance(relative, str) or not (root / relative).exists():
                    errors.append(f"{layer_id}: source path does not exist: {relative!r}")
        for field in ("implemented", "not_claimed", "acceptance_gate"):
            if not isinstance(layer[field], str) or not layer[field].strip():
                errors.append(f"{layer_id}: {field} must be a non-empty explanation")

    if len(seen) != len(layers):
        errors.append("one or more layer records do not have a unique id")
    return errors


def main() -> int:
    errors = validate_manifest()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    payload = json.loads(MANIFEST.read_text(encoding="utf-8"))
    print(f"Duck platform manifest: ok ({len(payload['layers'])} layers)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
