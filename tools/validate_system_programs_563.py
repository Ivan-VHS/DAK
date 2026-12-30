#!/usr/bin/env python3
"""Validate the 563-program Duck OS Reaper policy package."""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "system-programs-563.v1.json"


def fail(message: str) -> None:
    raise SystemExit(message)


def main() -> int:
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    if catalog.get("schema") != "duck.system-program-catalog.v1":
        fail("unexpected system-program schema")
    programs = catalog.get("programs")
    if not isinstance(programs, list) or len(programs) != 563 or catalog.get("program_count") != 563:
        fail("catalog must contain exactly 563 programs")
    ids = [item.get("id") for item in programs]
    if ids != list(range(1, 564)):
        fail("program IDs must be contiguous and stable from 1 through 563")
    names = [item.get("name") for item in programs]
    if len(set(names)) != 563:
        fail("program names must be unique")

    registry = (ROOT / "DAK/system/system_programs_563.rpr").read_text(encoding="utf-8")
    for item in programs:
        name = item["name"]
        if not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", name):
            fail(f"invalid program name: {name}")
        if item.get("maturity") != "policy-only":
            fail(f"program {item['id']} overstates native execution maturity")
        source_path = ROOT / item["source"]
        if not source_path.is_file():
            fail(f"missing Reaper source: {item['source']}")
        source = source_path.read_text(encoding="utf-8")
        expected = (
            f'yield [{item["id"]}, "{name}", "{item["group"]}", '
            f'"{item["read_capability"]}", "{item["manage_capability"]}", '
            f'"{item["effect_class"]}", "policy-only"]'
        )
        if expected not in source or expected not in registry:
            fail(f"source/catalog descriptor mismatch for {item['id']}: {name}")
        if 'import "DAK/system/program_runtime.rpr" as runtime' not in source:
            fail(f"program {item['id']} does not use the shared admission runtime")
        if 'runtime["admission_decision"]' not in source:
            fail(f"program {item['id']} is missing its admission entrypoint")

    runtime = (ROOT / "DAK/system/program_runtime.rpr").read_text(encoding="utf-8")
    if "native-provider-required" not in runtime or "deny-explicit-operator-consent" not in runtime:
        fail("shared runtime is missing fail-closed native-provider and consent gates")

    test_source = (ROOT / "tests/reaper/system_programs_563_tests.rpr").read_text(encoding="utf-8")
    imported = re.findall(r'^import "DAK/system/programs/[0-9]{3}_[a-z0-9-]+\.rpr" as p[0-9]{3}$', test_source, re.M)
    if len(imported) != 563:
        fail(f"expected 563 Reaper module imports in integration tests, found {len(imported)}")

    module_files = list((ROOT / "DAK/system/programs").glob("*.rpr"))
    if len(module_files) != 563:
        fail(f"expected exactly 563 module files, found {len(module_files)}")

    print("Validated 563 unique IDs, 563 Reaper modules, registry parity and fail-closed admission.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
