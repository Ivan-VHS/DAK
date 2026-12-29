#!/usr/bin/env python3
"""Validate Kungen's sketch-derived technique and Renkei catalogues."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
TECHNIQUE_PATH = ROOT / "data/technique-catalog.json"
RENKEI_PATH = ROOT / "data/low-transition-renkei.json"
RENKEI_SCHEMA_PATH = ROOT / "data/schemas/low-transition-renkei.schema.json"

EXPECTED_FAMILIES = {
    "KUN-GD-": 15,
    "KUN-FW-": 24,
    "KUN-LV-": 24,
    "KUN-PV-": 16,
    "KUN-KN-": 16,
    "KUN-CR-": 16,
    "KUN-RC-": 15,
    "KUN-RH-": 16,
}
EXPECTED_BASE_IDS = {
    "KUN-MV-004",
    "KUN-UK-005",
    "KUN-GR-005",
    "KUN-MV-005",
    "KUN-MV-006",
    "KUN-MV-007",
}


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def fail(message: str) -> int:
    print(f"ERROR: {message}", file=sys.stderr)
    return 1


def main() -> int:
    try:
        technique_catalog = read_json(TECHNIQUE_PATH)
        renkei = read_json(RENKEI_PATH)
        schema = read_json(RENKEI_SCHEMA_PATH)
    except ValueError as exc:
        return fail(str(exc))

    technique_items = technique_catalog.get("items")
    if not isinstance(technique_items, list):
        return fail("technique catalogue must contain an items array")

    technique_ids = [item.get("id") for item in technique_items if isinstance(item, dict)]
    if len(technique_ids) != len(technique_items):
        return fail("technique catalogue contains a non-object item")
    if len(technique_ids) != len(set(technique_ids)):
        return fail("technique catalogue contains duplicate IDs")

    sketch_items = [
        item for item in technique_items
        if item.get("id") in EXPECTED_BASE_IDS
        or any(str(item.get("id", "")).startswith(prefix) for prefix in EXPECTED_FAMILIES)
    ]
    if len(sketch_items) != 148:
        return fail(f"expected 148 sketch-derived entries, found {len(sketch_items)}")

    sketch_ids = {item["id"] for item in sketch_items}
    if sketch_ids.intersection(EXPECTED_BASE_IDS) != EXPECTED_BASE_IDS:
        return fail("one or more six foundational transition IDs are missing")

    for prefix, expected_count in EXPECTED_FAMILIES.items():
        actual = sum(item["id"].startswith(prefix) for item in sketch_items)
        if actual != expected_count:
            return fail(f"{prefix} expected {expected_count} entries, found {actual}")

    for item in sketch_items:
        for field in ("category", "name_ru", "practice", "status", "language_status", "note"):
            if not item.get(field):
                return fail(f"{item.get('id')}: required field {field!r} is missing")
        if item["status"] != "candidate":
            return fail(f"{item['id']}: sketch-derived entry must remain candidate")
        if item["language_status"] != "authorial_kungen_name_no_japanese_claim":
            return fail(f"{item['id']}: authorial naming status is missing")

    validator = Draft202012Validator(schema)
    errors = sorted(validator.iter_errors(renkei), key=lambda error: list(error.path))
    if errors:
        for error in errors:
            location = ".".join(str(part) for part in error.path) or "<root>"
            print(f"ERROR: low-transition-renkei {location}: {error.message}", file=sys.stderr)
        return 1

    combo_ids = [item["id"] for item in renkei["items"]]
    link_ids = [item["id"] for item in renkei["links"]]
    expected_combo_ids = [f"RK-{index:02d}" for index in range(1, 25)]
    expected_link_ids = [f"RL-{index:02d}" for index in range(1, 49)]
    if combo_ids != expected_combo_ids:
        return fail("Renkei items must be ordered RK-01 through RK-24 without gaps")
    if link_ids != expected_link_ids:
        return fail("transition links must be ordered RL-01 through RL-48 without gaps")

    print(
        "OK: 148 unique sketch-derived Kihon candidates; "
        "24 Renkei forms; 48 transition links; JSON schema valid."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
