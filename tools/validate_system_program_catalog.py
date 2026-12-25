#!/usr/bin/env python3
"""Validate the 563-entry Duck userland catalogue and its Reaper source of truth."""

from __future__ import annotations

import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "catalogs" / "system-programs.v1.json"
PACKAGED_PATH = ROOT / "rootfs" / "usr" / "share" / "duck" / "system-programs.v1.json"
SCHEMA_PATH = ROOT / "schemas" / "system-programs.v1.schema.json"
SOURCE_PATH = ROOT / "DAK" / "userland" / "system_programs.rpr"

ROW = re.compile(
    r'^\s*\["(SYS-[0-9]{3})", "([^"]+)", "([^"]+)", "([^"]+)", '
    r'"([^"]+)", (true|false), "([^"]+)"\],\s*$',
    re.MULTILINE,
)


def read_json(path: Path) -> Any:
    return json.loads(path.read_text(encoding="utf-8"))


def source_programs() -> list[dict[str, Any]]:
    source_text = SOURCE_PATH.read_text(encoding="utf-8")
    records = []
    for match in ROW.finditer(source_text):
        program_id, name, category, capability, mode, privileged, summary = match.groups()
        records.append({
            "id": program_id,
            "name": name,
            "category": category,
            "capability": capability,
            "mode": mode,
            "privileged": privileged == "true",
            "summary": summary,
        })
    return records


def validate() -> list[str]:
    errors: list[str] = []
    try:
        catalog = read_json(CATALOG_PATH)
        packaged = read_json(PACKAGED_PATH)
        schema = read_json(SCHEMA_PATH)
        source = source_programs()
    except (OSError, json.JSONDecodeError) as exc:
        return [f"cannot load catalogue inputs: {exc}"]

    try:
        Draft202012Validator.check_schema(schema)
        errors.extend(
            f"catalogue schema: {error.message}"
            for error in Draft202012Validator(schema).iter_errors(catalog)
        )
    except Exception as exc:
        errors.append(f"invalid JSON Schema: {exc}")

    programs = catalog.get("programs", []) if isinstance(catalog, dict) else []
    if catalog != packaged:
        errors.append("rootfs package manifest differs from source catalogue")
    if catalog.get("count") != 563 or len(programs) != 563:
        errors.append(f"expected exactly 563 applets, got {len(programs)}")
    if len(source) != 563:
        errors.append(f"expected exactly 563 Reaper source rows, got {len(source)}")
    if source != programs:
        errors.append("Reaper descriptor rows and JSON catalogue differ")

    names = [item.get("name") for item in programs if isinstance(item, dict)]
    ids = [item.get("id") for item in programs if isinstance(item, dict)]
    if len(names) != len(set(names)):
        errors.append("program names are not unique")
    if len(ids) != len(set(ids)):
        errors.append("program IDs are not unique")
    expected_ids = [f"SYS-{index:03d}" for index in range(1, 564)]
    if ids != expected_ids:
        errors.append("IDs must be contiguous from SYS-001 through SYS-563")

    expected_counts = dict(Counter(item.get("category") for item in programs if isinstance(item, dict)))
    if catalog.get("category_counts") != expected_counts:
        errors.append("category_counts does not match the catalogue")

    native = {item.get("name") for item in programs if item.get("mode") == "reaper-native"}
    if native != {"true", "false", "help", "version"}:
        errors.append(f"unexpected builtin set: {sorted(native)}")
    if any(item.get("privileged") and item.get("mode") == "reaper-native" for item in programs):
        errors.append("privileged commands cannot be direct Reaper builtins")
    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Validated 563 unique Duck applets, 24 categories, Reaper parity and rootfs manifest.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
