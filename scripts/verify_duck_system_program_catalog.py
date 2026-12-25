#!/usr/bin/env python3
"""Verify the Duck system-program catalogue and its checked-in Reaper/C projections."""
from __future__ import annotations
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
catalog_path = ROOT / "reaper/system-programs/catalog.v1.json"
rpr_path = ROOT / "reaper/system-programs/all.rpr"
native_path = ROOT / "native/reaper/src/system_programs.c"

def fail(message: str) -> None:
    print(f"DUCK_SYSTEM_PROGRAM_CATALOG:FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)

def main() -> int:
    try:
        catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
        rpr = rpr_path.read_text(encoding="utf-8")
        native = native_path.read_text(encoding="utf-8")
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read required artifact: {error}")
    programs = catalog.get("programs")
    if catalog.get("schema") != "duck.system-program-catalog.v1" or catalog.get("operating_system") != "Duck":
        fail("catalog schema or OS identity mismatch")
    if catalog.get("source_language") != "Reaper" or catalog.get("count") != 563:
        fail("language identity or catalog count mismatch")
    if not isinstance(programs, list) or len(programs) != 563:
        fail("exactly 563 program records are required")
    ids = [item.get("id") for item in programs]
    commands = [item.get("command") for item in programs]
    if len(set(ids)) != 563 or len(set(commands)) != 563:
        fail("IDs and command names must be unique")
    if ids != [f"DUCK-SYS-{index:04d}" for index in range(1, 564)]:
        fail("stable IDs must be sequential")
    for item in programs:
        if item.get("access") not in {"read-only", "mutating", "privileged"}:
            fail(f"invalid access class: {item.get('id')}")
        if item.get("requires_confirmation") != (item["access"] != "read-only"):
            fail(f"confirmation policy mismatch: {item.get('id')}")
        symbol = item.get("source_symbol", "")
        if f"craft {symbol}(payload)" not in rpr or f"export {symbol}" not in rpr:
            fail(f"Reaper function missing: {item.get('id')}")
        if f'"{item["id"]}", "{item["command"]}"' not in rpr:
            fail(f"Reaper request descriptor missing: {item.get('id')}")
    native_ids = re.findall(r'PROGRAM\("(DUCK-SYS-[0-9]{4})"', native)
    if native_ids != ids:
        fail("native registry does not match manifest order and IDs")
    routes = sum(item.get("maturity") == "host-abi-route" for item in programs)
    adapters = len(programs) - routes
    if catalog.get("direct_host_abi_routes") != routes or catalog.get("adapter_required") != adapters:
        fail("maturity counters do not match records")
    print(f"DUCK_SYSTEM_PROGRAM_CATALOG:PASS programs=563 host_abi_routes={routes} adapter_required={adapters}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
