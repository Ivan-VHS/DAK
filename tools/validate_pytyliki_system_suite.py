#!/usr/bin/env python3
"""Validate the versioned Pytyliki system-suite catalogue consumed by Duck."""
from __future__ import annotations
import argparse
import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOGUE = ROOT / "catalogs" / "pytyliki-system-suite.v1.json"
SCHEMA = ROOT / "schemas" / "pytyliki-system-suite.v1.schema.json"
EXPECTED = {"implemented": 17, "delegated": 17, "specified": 529}
PERMISSIONS = {
    "system.inspect", "process.metadata_read", "filesystem.metadata_read",
    "filesystem.content_read", "filesystem.write.user", "network.interface_read",
    "system.kernel_info_read", "storage.metadata_read", "desktop.display_read",
    "bench.run.bounded", "process.execute.selected", "clock.monotonic",
}


def read_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"{path}: {error}") from error


def validate(catalogue: dict, source: dict | None = None) -> list[str]:
    errors: list[str] = []
    if catalogue.get("schema") != "pytyliki.duck-system-suite.v1":
        errors.append("unknown catalogue schema")
    if catalogue.get("target_os") != "Duck" or catalogue.get("default_policy") != "deny":
        errors.append("target must be Duck and default policy must remain deny")
    programs = catalogue.get("programs")
    if not isinstance(programs, list) or len(programs) != 563:
        errors.append("programs must contain exactly 563 records")
        return errors

    ids = [item.get("id") for item in programs if isinstance(item, dict)]
    if len(ids) != len(programs) or len(set(ids)) != 563:
        errors.append("every program must have a unique stable ID")
    categories = {item.get("id") for item in catalogue.get("categories", []) if isinstance(item, dict)}
    counts = Counter()
    for item in programs:
        if not isinstance(item, dict):
            errors.append("program entries must be objects")
            continue
        maturity = item.get("maturity")
        counts[maturity] += 1
        if item.get("category") not in categories:
            errors.append(f"{item.get('id')}: unknown category")
        if item.get("permission") not in PERMISSIONS:
            errors.append(f"{item.get('id')}: capability is outside the reviewed allowlist")
        if maturity == "implemented":
            valid = item.get("executor") == "native" and bool(item.get("handler")) and item.get("dak_command") is None
        elif maturity == "delegated":
            valid = item.get("executor") == "dak-tools" and bool(item.get("dak_command")) and item.get("handler") is None
        elif maturity == "specified":
            valid = item.get("executor") == "not-shipped" and item.get("handler") is None and item.get("dak_command") is None
        else:
            valid = False
        if not valid:
            errors.append(f"{item.get('id')}: maturity, executor, handler and delegated command do not agree")

    if dict(counts) != EXPECTED:
        errors.append(f"maturity totals differ: {dict(counts)}")
    if catalogue.get("program_count") != 563 or catalogue.get("maturity_summary") != EXPECTED:
        errors.append("catalogue summary differs from the reviewed 563-program baseline")
    required = {
        "stable-program-ids", "read-only-by-default", "argv-only-no-shell",
        "bounded-input-and-output", "explicit-capability-checks",
        "no-implicit-device-or-firmware-writes", "maturity-is-evidence-backed",
        "delegated-tools-remain-owned-by-duck",
    }
    if not required.issubset(set(catalogue.get("shared_contracts", []))):
        errors.append("one or more mandatory safety contracts are missing")
    if source is not None and catalogue != source:
        errors.append("DAK catalogue differs from the Pytyliki source catalogue")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, help="optional canonical Pytyliki catalogue for parity checking")
    args = parser.parse_args()
    try:
        catalogue = read_json(CATALOGUE)
        schema = read_json(SCHEMA)
        source = read_json(args.source) if args.source else None
    except ValueError as error:
        print(error, file=sys.stderr)
        return 2
    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        print("schema must use JSON Schema draft 2020-12", file=sys.stderr)
        return 2
    errors = validate(catalogue, source)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Validated Duck System Suite: 563 stable IDs; 17 native, 17 delegated, 529 specified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
