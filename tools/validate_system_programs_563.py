#!/usr/bin/env python3
"""Validate the 563-entry Duck OS Reaper system-program catalogue."""
from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOGUE = ROOT / "catalogs" / "system-programs-563.v1.json"
SCHEMA = ROOT / "schemas" / "system-programs-563.v1.schema.json"
SOURCE = ROOT / "DAK" / "system" / "programs_563.rpr"
COMPOSITION = ROOT / "DAK" / "system" / "composition_root.rpr"

ROW_RE = re.compile(
    r'^\s*\["([a-z0-9][a-z0-9_-]*)", "([a-z0-9_]+)", "([a-z-]+)", '
    r'"(read|mutate)", "([^"]+)", "(low|medium|high)", (\d+), (\d+), "policy-only"\],?$',
    re.MULTILINE,
)
WRAPPER_RE = re.compile(
    r'export craft ([a-z0-9_]+)\(request, grants, caller_state, explicit_approval, adapter_verified\) \{'
    r'\s+yield system_program_request\("([a-z0-9][a-z0-9_-]*)", request, grants, caller_state, explicit_approval, adapter_verified\)'
    r'\s+\}',
    re.MULTILINE,
)

def fail(message: str) -> None:
    raise SystemExit(message)

def main() -> int:
    try:
        catalogue = json.loads(CATALOGUE.read_text(encoding="utf-8"))
        schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        source = SOURCE.read_text(encoding="utf-8")
        composition = COMPOSITION.read_text(encoding="utf-8")
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read catalogue contract: {error}")

    if catalogue.get("schema") != "duck.system-program-catalogue.v1" or catalogue.get("version") != 1:
        fail("unsupported system-program catalogue schema")
    if catalogue.get("project") != "Duck OS" or catalogue.get("repository") != "Ivan-VHS/DAK":
        fail("catalogue project or repository identity mismatch")
    if catalogue.get("status") != "policy-integrated" or catalogue.get("native_execution") is not False:
        fail("native execution must not be claimed by policy-only entrypoints")
    if catalogue.get("total_programs") != 563:
        fail("catalogue must declare exactly 563 programs")

    programs = catalogue.get("programs")
    categories = catalogue.get("categories")
    if not isinstance(programs, list) or len(programs) != 563:
        fail("catalogue must contain exactly 563 program records")
    if not isinstance(categories, list) or len(categories) != 18:
        fail("catalogue must contain exactly 18 categories")

    ids = [item.get("id") for item in programs]
    entrypoints = [item.get("entrypoint") for item in programs]
    if len(set(ids)) != 563 or len(set(entrypoints)) != 563:
        fail("program IDs and entrypoints must be unique")
    if [item.get("ordinal") for item in programs] != list(range(1, 564)):
        fail("program ordinals must be contiguous from 1 through 563")

    category_ids = [item.get("id") for item in categories]
    if len(set(category_ids)) != 18:
        fail("category IDs must be unique")
    counts = Counter(item.get("category") for item in programs)
    for category in categories:
        if category.get("program_count") != counts[category.get("id")]:
            fail("category count mismatch for " + str(category.get("id")))
    if set(counts) != set(category_ids):
        fail("every program must belong to exactly one declared category")

    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        fail("catalogue schema must use JSON Schema Draft 2020-12")
    props = schema.get("properties", {})
    if props.get("total_programs", {}).get("const") != 563:
        fail("schema does not enforce the exact program count")
    if props.get("programs", {}).get("minItems") != 563 or props.get("programs", {}).get("maxItems") != 563:
        fail("schema must enforce exactly 563 records")

    rows = ROW_RE.findall(source)
    if len(rows) != 563:
        fail(f"Reaper source must contain exactly 563 catalogue descriptors, found {len(rows)}")
    source_records = {
        row[0]: {
            "entrypoint": row[1], "category": row[2], "operation": row[3],
            "capability": row[4], "risk": row[5], "max_args": int(row[6]),
            "max_output_bytes": int(row[7]),
        }
        for row in rows
    }
    if len(source_records) != 563:
        fail("Reaper source contains duplicate catalogue descriptor IDs")

    wrappers = WRAPPER_RE.findall(source)
    if len(wrappers) != 563 or len(set(name for name, _ in wrappers)) != 563:
        fail("Reaper source must export exactly 563 unique program entrypoints")
    wrapper_by_id = {program_id: entrypoint for entrypoint, program_id in wrappers}
    if len(wrapper_by_id) != 563:
        fail("Reaper wrapper IDs must be unique")

    for item in programs:
        program_id = item["id"]
        expected = {
            "entrypoint": item["entrypoint"], "category": item["category"],
            "operation": item["operation"], "capability": item["capability"],
            "risk": item["risk"], "max_args": item["max_args"],
            "max_output_bytes": item["max_output_bytes"],
        }
        if source_records.get(program_id) != expected:
            fail("JSON and Reaper descriptors differ for " + program_id)
        if wrapper_by_id.get(program_id) != item["entrypoint"]:
            fail("missing Reaper wrapper for " + program_id)

    for required in (
        "system_program_catalogue_valid()", "system_program_admit(",
        "deny-capability", "explicit approval", "verified native adapter",
        "native_broker_required_not_executed",
    ):
        if required not in source:
            fail("Reaper safety contract missing: " + required)

    if 'import "DAK/system/programs_563.rpr" as system_programs' not in composition:
        fail("system programme module is not imported by the composition root")
    if 'system_programs["system_program_catalogue_valid"]()' not in composition:
        fail("composition root does not validate the 563-program catalogue")

    print("Validated 563 unique Reaper entrypoints across 18 categories.")
    print("Validated JSON/Reaper parity, schema envelope, capability gates and composition-root integration.")
    print("Native syscall execution remains explicitly pending a verified system broker.")
    for category in categories:
        print(f'  {category["id"]}: {category["program_count"]}')
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
