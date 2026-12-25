#!/usr/bin/env python3
"""Validate the canonical 563-record Duck catalogue against its three owners."""

from __future__ import annotations

import json
import sys
from collections import Counter
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "catalogs" / "pytyliki-system-programs.v1.json"
MANIFEST_PATH = ROOT / "catalogs" / "duck-three-system-programs.v1.json"

EXPECTED_TOTAL = 563
EXPECTED_COUNTS = {
    "DUCK-CORE": 361,
    "DUCK-STORAGE": 132,
    "DUCK-NET": 70,
}


def fail(message: str) -> None:
    raise SystemExit(f"duck-three-system-catalogue: FAIL: {message}")


def load_json(path: Path) -> dict:
    try:
        with path.open("r", encoding="utf-8") as stream:
            value = json.load(stream)
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read {path.relative_to(ROOT)}: {exc}")
    if not isinstance(value, dict):
        fail(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def main() -> int:
    source = load_json(SOURCE_PATH)
    manifest = load_json(MANIFEST_PATH)

    source_entries = source.get("programs")
    assignments = manifest.get("assignments")
    programs = manifest.get("programs")

    if not isinstance(source_entries, list) or not isinstance(assignments, list):
        fail("source programs and manifest assignments must be arrays")
    if not isinstance(programs, list) or len(programs) != 3:
        fail("manifest must declare exactly three owner programs")
    if source.get("catalogue", {}).get("registered_program_count") != EXPECTED_TOTAL:
        fail("source catalogue registered count is not 563")
    if manifest.get("source_catalogue", {}).get("declared_count") != EXPECTED_TOTAL:
        fail("manifest declared source count is not 563")
    if len(source_entries) != EXPECTED_TOTAL or len(assignments) != EXPECTED_TOTAL:
        fail("source and owner map must each contain exactly 563 records")

    category_owner: dict[str, str] = {}
    program_ids = set()
    for program in programs:
        program_id = program.get("id")
        if program_id in program_ids:
            fail(f"duplicate owner program ID: {program_id}")
        program_ids.add(program_id)
        categories = program.get("categories")
        if not isinstance(categories, list) or not categories:
            fail(f"{program_id} has no category list")
        for category in categories:
            if category in category_owner:
                fail(f"category is assigned to multiple owners: {category}")
            category_owner[category] = program_id

    source_by_id: dict[str, dict] = {}
    for entry in source_entries:
        program_id = entry.get("id")
        if not isinstance(program_id, str) or not program_id.startswith("duck.sys."):
            fail(f"invalid canonical source ID: {program_id!r}")
        if program_id in source_by_id:
            fail(f"duplicate canonical source ID: {program_id}")
        source_by_id[program_id] = entry

    assignment_by_id: dict[str, dict] = {}
    owner_counts: Counter[str] = Counter()
    category_counts: Counter[str] = Counter()
    required_metadata = {
        "name",
        "display_name",
        "purpose",
        "required_capabilities",
        "requested_effects",
        "pytyliki_primitives",
        "maturity",
        "runtime_adapter",
        "native_emission",
        "execution_policy",
    }

    for assignment in assignments:
        program_id = assignment.get("id")
        if not isinstance(program_id, str) or program_id in assignment_by_id:
            fail(f"invalid or duplicate assignment ID: {program_id!r}")
        assignment_by_id[program_id] = assignment

        source_entry = source_by_id.get(program_id)
        if source_entry is None:
            fail(f"assignment has no source record: {program_id}")

        category = source_entry.get("category")
        owner = category_owner.get(category)
        if owner is None:
            fail(f"source category has no owner: {category}")
        if assignment.get("category") != category:
            fail(f"category mismatch for {program_id}")
        if assignment.get("owner_program") != owner:
            fail(f"wrong owner for {program_id}: expected {owner}")

        missing = required_metadata.difference(assignment)
        if missing:
            fail(f"{program_id} lost source metadata fields: {sorted(missing)}")
        if assignment.get("required_capabilities") is None:
            fail(f"{program_id} has no capability declaration")
        if assignment.get("requested_effects") is None:
            fail(f"{program_id} has no effect declaration")

        owner_counts[owner] += 1
        category_counts[category] += 1

    if set(source_by_id) != set(assignment_by_id):
        missing = sorted(set(source_by_id) - set(assignment_by_id))[:5]
        extra = sorted(set(assignment_by_id) - set(source_by_id))[:5]
        fail(f"source/assignment ID sets differ; missing={missing}, extra={extra}")

    if dict(owner_counts) != EXPECTED_COUNTS:
        fail(f"owner counts differ: {dict(owner_counts)}")
    if manifest.get("consolidation", {}).get("owner_counts") != EXPECTED_COUNTS:
        fail("manifest summary owner counts do not match the assigned records")
    if len(category_owner) != 20 or len(category_counts) != 20:
        fail("the 20 canonical categories are not completely and uniquely mapped")
    if sum(owner_counts.values()) != EXPECTED_TOTAL:
        fail("owner counts do not add up to 563")

    print(
        "duck-three-system-catalogue: PASS "
        f"(records={EXPECTED_TOTAL}, "
        f"core={owner_counts['DUCK-CORE']}, "
        f"storage={owner_counts['DUCK-STORAGE']}, "
        f"net={owner_counts['DUCK-NET']}, "
        f"categories={len(category_owner)}, unique_ids={len(assignment_by_id)})"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
