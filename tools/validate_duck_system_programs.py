#!/usr/bin/env python3
"""Validate Duck's 563-entry Pytyliki system-program specification catalogue."""
from __future__ import annotations

import json
import re
from collections import Counter
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "duck-system-programs.v1.json"
SCHEMA = ROOT / "schemas" / "duck-system-programs.v1.schema.json"
EXPECTED = 563
ID_RE = re.compile(r"^duck\.tool\.[a-z0-9][a-z0-9-]{1,63}$")
COMMAND_RE = re.compile(r"^[a-z][a-z0-9-]{1,63}$")


def fail(message: str) -> None:
    raise SystemExit(f"duck-system-programs: {message}")


def main() -> int:
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    schema = json.loads(SCHEMA.read_text(encoding="utf-8"))

    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        fail("schema must declare JSON Schema Draft 2020-12")
    Draft202012Validator.check_schema(schema)
    errors = list(Draft202012Validator(schema).iter_errors(catalog))
    if errors:
        fail(f"schema validation failed: {errors[0].message}")
    if catalog.get("schema") != "duckos.system-programs.v1":
        fail("unexpected catalogue schema identifier")
    if catalog.get("operating_system") != "Duck":
        fail("operating system identity must be Duck")
    if catalog.get("target") != {"architecture": "x86_64", "abi": "DABI64"}:
        fail("target must be x86_64 / DABI64")
    if catalog.get("program_count") != EXPECTED or len(catalog.get("programs", [])) != EXPECTED:
        fail(f"expected exactly {EXPECTED} program records")
    if catalog.get("specified_count") != EXPECTED:
        fail("specified_count must match the catalogue size")
    if any(catalog.get(key) != 0 for key in ("source_files_count", "implemented_count", "integrated_count", "installed_count")):
        fail("catalogue-only baseline must not claim source, build, integration or installation evidence")
    if catalog.get("catalogue_status") != "catalogue_only":
        fail("status must remain catalogue_only until executable evidence exists")
    if catalog.get("source_language") != "Pytyliki" or catalog.get("native_abi") != "duck.system-tool.v1":
        fail("language or native ABI boundary is inconsistent")

    programs = catalog["programs"]
    ids = [item.get("id") for item in programs]
    commands = [item.get("command") for item in programs]
    if len(set(ids)) != EXPECTED or len(set(commands)) != EXPECTED:
        fail("program IDs and command names must be unique")
    if [item.get("ordinal") for item in programs] != list(range(1, EXPECTED + 1)):
        fail("ordinals must be continuous and stable from 1 through 563")

    categories: Counter[str] = Counter()
    for item in programs:
        if not isinstance(item.get("id"), str) or not ID_RE.fullmatch(item["id"]):
            fail(f"invalid stable ID: {item.get('id')!r}")
        if not isinstance(item.get("command"), str) or not COMMAND_RE.fullmatch(item["command"]):
            fail(f"invalid command name: {item.get('command')!r}")
        if item["id"] != f"duck.tool.{item['command']}":
            fail(f"ID does not match command: {item['command']}")
        if item.get("source_language") != "Pytyliki" or item.get("source_repository") != "Ivan-VHS/Pytyliki":
            fail(f"wrong source ownership for {item['command']}")
        if item.get("native_abi") != "duck.system-tool.v1":
            fail(f"wrong ABI for {item['command']}")
        if item.get("source_file") is not None or item.get("source_state") != "not_written":
            fail(f"unverified source claim for {item['command']}")
        if item.get("execution_state") != "not_implemented" or item.get("package_state") != "not_packaged":
            fail(f"unverified execution/package claim for {item['command']}")
        if item.get("maturity_status") != "specified":
            fail(f"unverified maturity for {item['command']}")
        if not item.get("required_capabilities"):
            fail(f"missing capability boundary for {item['command']}")
        if item.get("default_mode") not in {"inspect_only", "plan_only"}:
            fail(f"unsafe default mode for {item['command']}")
        changes_state = "selected-resource.write" in item.get("effects", []) or "privileged.change" in item.get("effects", [])
        if changes_state and (item.get("default_mode") != "plan_only" or item.get("confirmation_required") is not True):
            fail(f"state-changing tool must be plan-only and confirmation-gated: {item['command']}")
        if item.get("privileged_authority_required") is True and "system.privileged.request" not in item.get("required_capabilities", []):
            fail(f"privileged tool lacks explicit capability: {item['command']}")
        limits = item.get("resource_limits", {})
        if limits.get("wall_time_ms", 0) <= 0 or limits.get("memory_bytes", 0) < 4096:
            fail(f"invalid execution budget for {item['command']}")
        if limits.get("output_bytes", 0) < 256 or limits.get("open_handles", 0) <= 0:
            fail(f"invalid output/handle budget for {item['command']}")
        if not item.get("planned_source_path", "").endswith(f"/{item['command']}.ptl"):
            fail(f"planned Pytyliki source path does not match command: {item['command']}")
        if not item.get("planned_install_path", "").endswith(f"/{item['command']}"):
            fail(f"planned install path does not match command: {item['command']}")
        categories[item["category"]] += 1

    if sum(categories.values()) != EXPECTED:
        fail("category totals do not reconcile to 563")
    if len(catalog.get("safety_invariants", [])) < 8:
        fail("safety invariants are incomplete")

    print(f"Validated {EXPECTED} Duck system-program specifications across {len(categories)} categories.")
    print("Execution evidence: 0 source files, 0 built, 0 integrated, 0 installed (accurately declared).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
