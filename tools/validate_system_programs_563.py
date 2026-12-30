#!/usr/bin/env python3
"""Validate the Duck OS 563-program v2 catalogue and hosted native adapters."""
from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOGUE = ROOT / "catalogs" / "system-programs-563.v2.json"
SCHEMA = ROOT / "schemas" / "system-programs-563.v2.schema.json"
SOURCE = ROOT / "DAK" / "system" / "programs_563.rpr"
COMPOSITION = ROOT / "DAK" / "system" / "composition_root.rpr"
ADAPTER_SOURCE = ROOT / "native" / "system_adapters" / "src" / "system_adapter_posix.c"
ADAPTER_HEADER = ROOT / "native" / "system_adapters" / "include" / "dak" / "native" / "system_adapter.h"

EXPECTED_NATIVE = (
    "sysinfo-snapshot", "clock-jitter", "file-magic-db", "atomic-write"
)
ROW_RE = re.compile(
    r'^\s*\["([a-z0-9][a-z0-9_-]*)", "([a-z0-9_]+)", "([a-z-]+)", '
    r'"(read|mutate)", "([^"]+)", "(low|medium|high)", (\d+), (\d+), '
    r'"(policy-only|native-adapter-available)"\],?$',
    re.MULTILINE,
)
WRAPPER_RE = re.compile(
    r'export craft ([a-z0-9_]+)\(request, grants, caller_state, explicit_approval, adapter_verified\) \{'
    r'\s+yield system_program_request\("([a-z0-9][a-z0-9_-]*)", request, grants, caller_state, explicit_approval, adapter_verified\)'
    r'\s+\}',
    re.MULTILINE,
)
NATIVE_LIST_RE = re.compile(
    r'static const char \*const programs\[\] = \{(.*?)\};',
    re.DOTALL,
)

def fail(message: str) -> None:
    raise SystemExit(message)

def load_json(path: Path) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read {path.relative_to(ROOT)}: {error}")
    if not isinstance(value, dict):
        fail(f"{path.relative_to(ROOT)} must contain an object")
    return value

def main() -> int:
    catalogue = load_json(CATALOGUE)
    schema = load_json(SCHEMA)
    try:
        source = SOURCE.read_text(encoding="utf-8")
        composition = COMPOSITION.read_text(encoding="utf-8")
        adapter_source = ADAPTER_SOURCE.read_text(encoding="utf-8")
        adapter_header = ADAPTER_HEADER.read_text(encoding="utf-8")
        adapter_tests = (ROOT / "native" / "system_adapters" / "tests" / "test_native_system_adapter.c").read_text(encoding="utf-8")
    except OSError as error:
        fail(f"cannot read implementation source: {error}")

    if catalogue.get("schema") != "duck.system-program-catalogue.v2" or catalogue.get("version") != 2:
        fail("unsupported system-program catalogue v2 schema")
    if catalogue.get("project") != "Duck OS" or catalogue.get("repository") != "Ivan-VHS/DAK":
        fail("catalogue project or repository identity mismatch")
    if catalogue.get("status") != "hosted-adapter-partial":
        fail("catalogue status must reflect partial hosted-adapter implementation")
    if catalogue.get("native_execution") is not False or catalogue.get("hosted_execution") is not True:
        fail("hosted execution must be distinct from Duck kernel execution")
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

    coverage = catalogue.get("native_adapter_coverage", {})
    if coverage.get("backend") != "posix-hosted-v1" or coverage.get("duck_kernel_execution") is not False:
        fail("native adapter coverage must be POSIX hosted and must not claim kernel execution")
    if coverage.get("implemented_program_count") != 4 or coverage.get("total_program_count") != 563:
        fail("native adapter coverage counts must be exactly four of 563")
    if coverage.get("implemented_program_ids") != list(EXPECTED_NATIVE):
        fail("native adapter coverage IDs are out of sync with the reviewed allowlist")
    if set(coverage.get("capability_mapping", {})) != set(EXPECTED_NATIVE):
        fail("native adapter capability mapping must cover exactly the four implemented IDs")

    native_records = {item.get("id") for item in programs if item.get("maturity") == "native-adapter-available"}
    if native_records != set(EXPECTED_NATIVE):
        fail("exactly the four native-adapter IDs must have native-adapter-available maturity")

    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        fail("catalogue schema must use JSON Schema Draft 2020-12")
    properties = schema.get("properties", {})
    if properties.get("total_programs", {}).get("const") != 563:
        fail("schema does not enforce exact program count")
    if properties.get("programs", {}).get("minItems") != 563 or properties.get("programs", {}).get("maxItems") != 563:
        fail("schema must enforce exactly 563 records")
    if properties.get("native_adapter_coverage", {}).get("properties", {}).get("implemented_program_count", {}).get("const") != 4:
        fail("schema must enforce exactly four native adapters")

    rows = ROW_RE.findall(source)
    if len(rows) != 563:
        fail(f"Reaper source must contain exactly 563 catalogue descriptors, found {len(rows)}")
    source_records = {
        row[0]: {
            "entrypoint": row[1], "category": row[2], "operation": row[3],
            "capability": row[4], "risk": row[5], "max_args": int(row[6]),
            "max_output_bytes": int(row[7]), "maturity": row[8],
        }
        for row in rows
    }
    if len(source_records) != 563:
        fail("Reaper source contains duplicate descriptor IDs")

    wrappers = WRAPPER_RE.findall(source)
    if len(wrappers) != 563 or len(set(name for name, _ in wrappers)) != 563:
        fail("Reaper source must export exactly 563 unique program entrypoints")
    wrapper_by_id = {program_id: entrypoint for entrypoint, program_id in wrappers}
    if len(wrapper_by_id) != 563:
        fail("Reaper wrapper IDs must be unique")

    for item in programs:
        program_id = item["id"]
        expected_execution = "posix-hosted-v1" if program_id in EXPECTED_NATIVE else "verified-native-broker-required"
        expected = {
            "entrypoint": item["entrypoint"], "category": item["category"],
            "operation": item["operation"], "capability": item["capability"],
            "risk": item["risk"], "max_args": item["max_args"],
            "max_output_bytes": item["max_output_bytes"], "maturity": item["maturity"],
        }
        if source_records.get(program_id) != expected:
            fail("JSON and Reaper descriptors differ for " + program_id)
        if item.get("execution") != expected_execution:
            fail("execution maturity mismatch for " + program_id)
        if wrapper_by_id.get(program_id) != item["entrypoint"]:
            fail("missing Reaper wrapper for " + program_id)

    native_list = NATIVE_LIST_RE.search(adapter_source)
    if native_list is None:
        fail("native C adapter allowlist is missing")
    c_native_ids = tuple(re.findall(r'"([^"]+)"', native_list.group(1)))
    if c_native_ids != EXPECTED_NATIVE or len(c_native_ids) != 4:
        fail("Reaper/C/catalogue adapter allowlists do not match exactly")
    for required in (
        "dak_native_system_adapter_init", "dak_native_system_adapter_invoke",
        "dak_native_system_program_execute", "DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE",
        "request_approved_effects", "O_NOFOLLOW", "AT_SYMLINK_NOFOLLOW", "O_EXCL", "linkat",
    ):
        if required not in adapter_source + adapter_header:
            fail("native adapter implementation contract missing: " + required)

    if '"atomic-write", 0U, &request' not in adapter_tests:
        fail("native tests must reject atomic writes without per-call approval")
    if "DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE, &request" not in adapter_tests:
        fail("native tests must cover an explicitly approved create-only write")
    if '"sysinfo-snapshot",\n        DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE' not in adapter_tests:
        fail("native tests must reject write-effect approval on read-only programs")
    if 'request_approved_effects != 0U && strcmp(id, "atomic-write") != 0' not in adapter_source:
        fail("write-effect approval must be scoped to atomic-write")
    non_posix_stub = adapter_source.rsplit("#else", 1)[-1]
    if "const char *id,uint64_t effects" not in non_posix_stub:
        fail("non-POSIX adapter stub must match the versioned approval ABI")

    for required in (
        "system_program_catalogue_valid()",
        "system_program_native_adapter_catalogue_valid()",
        "native_broker_handoff_required",
    ):
        if required not in source:
            fail("Reaper native adapter handoff contract missing: " + required)
    if 'import "DAK/system/programs_563.rpr" as system_programs' not in composition:
        fail("system program module is not imported by composition root")
    if 'system_programs["system_program_catalogue_valid"]()' not in composition:
        fail("composition root does not validate the 563-program catalogue")
    if 'system_programs["system_program_native_adapter_catalogue_valid"]()' not in composition:
        fail("composition root does not validate native adapter coverage")

    print("Validated 563 unique Reaper entrypoints across 18 categories.")
    print("Validated JSON v2/Reaper descriptor parity and all 563 wrappers.")
    print("Validated the exact four-program POSIX adapter allowlist and capability coverage.")
    print("Duck kernel execution remains explicitly unclaimed.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
