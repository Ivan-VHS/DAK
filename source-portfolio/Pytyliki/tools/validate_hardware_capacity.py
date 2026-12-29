#!/usr/bin/env python3
"""Keep x86_64 hardware facts and bounded KREMNIY implementation limits aligned."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit("hardware capacity audit: FAIL: " + message)


def read_json(relative: str) -> dict:
    return json.loads((ROOT / relative).read_text(encoding="utf-8"))


def macro_value(source: str, name: str) -> int:
    match = re.search(
        r"^#define\s+" + re.escape(name) +
        r"\s+(?:UINT32_C\(([0-9]+)\)|([0-9]+)u)\s*$",
        source,
        re.MULTILINE,
    )
    require(match is not None, f"missing numeric macro {name}")
    value = match.group(1) or match.group(2)
    return int(value)

def main() -> int:
    audit = read_json("spec/hardware-capacity-audit.v1.json")
    contract = read_json("contracts/pytyliki-layout.v1.json")
    target = read_json("spec/targets/x86_64-sysv64-freestanding-noalloc.v1.json")
    abi_schema = read_json("spec/abi-layout.v1.schema.json")
    frontend_h = (ROOT / "src/kremniy_frontend.h").read_text(encoding="utf-8")
    frontend_c = (ROOT / "src/kremniy_frontend.c").read_text(encoding="utf-8")
    layout_h = (ROOT / "src/layout_contract.h").read_text(encoding="utf-8")
    test_c = (ROOT / "tests/test_kremniy_frontend.c").read_text(encoding="utf-8")

    require(audit.get("schema") == "pytyliki.hardware-capacity-audit/v1", "unsupported audit schema")
    require(target.get("pointer_bits") == 64 and target.get("data_model") == "LP64", "target pointer model drift")
    limits = audit["kremniy_frontend_workspace"]
    contract_limits = contract["frontend"]["limits"]

    source_cap = macro_value(frontend_h, "KREMNIY_MAX_SOURCE_BYTES")
    for macro, field in (
        ("KREMNIY_MAX_TYPES", "declared_types"),
        ("KREMNIY_MAX_FIELDS", "fields_per_aggregate"),
        ("KREMNIY_MAX_REGIONS", "memory_regions"),
        ("KREMNIY_MAX_IRQS", "irq_declarations"),
        ("KREMNIY_MAX_BARRIERS", "barrier_declarations"),
    ):
        observed = macro_value(frontend_c, macro)
        require(observed == limits[field], f"{macro}={observed} but audit says {limits[field]}")

    require(source_cap == limits["source_bytes"], "source byte budget drift")
    require(
        macro_value(frontend_c, "KREMNIY_NAME_CAP") - 1 == limits["identifier_bytes"],
        "identifier byte capacity drift",
    )
    for field in (
        "source_bytes", "declared_types", "fields_per_aggregate",
        "memory_regions", "irq_declarations", "barrier_declarations",
    ):
        require(contract_limits[field] == limits[field], f"contract limit drift: {field}")
    require(
        contract_limits["identifier_bytes"] == limits["identifier_bytes"],
        "contract limit drift: identifier_bytes",
    )

    descriptor_cap = macro_value(layout_h, "PL_LAYOUT_MAX_FIELDS")
    require(
        descriptor_cap == audit["generic_descriptor_abi"]["max_fields_per_aggregate"],
        "descriptor ABI field capacity drift",
    )
    require(
        abi_schema["properties"]["fields"]["maxItems"] == descriptor_cap,
        "JSON schema field capacity differs from C ABI",
    )

    vectors = next(
        item for item in audit["hardware_and_abi_facts"]
        if item["id"] == "usable-interrupt-vectors"
    )
    require(
        vectors["count"] == vectors["maximum"] - vectors["minimum"] + 1,
        "interrupt vector count arithmetic mismatch",
    )
    require(limits["irq_declarations"] == vectors["count"], "frontend IRQ capacity must cover every usable vector")
    require(limits["memory_regions"] == 256, "memory-region capacity must remain at the reviewed 256-entry boundary")

    require(
        "KREMNIY_MAX_PARSER_WORKSPACE_BYTES (128u * 1024u)" in frontend_c,
        "compile-time parser workspace budget is missing",
    )
    require("test_expanded_hardware_table_capacities" in test_c, "exact boundary conformance test is missing")
    for phrase in (
        "report.region_count == 256u",
        "report.irq_count == 224u",
        "KREMNIY_LIMIT_EXCEEDED",
    ):
        require(phrase in test_c, f"boundary test is missing: {phrase}")

    print("PYTYLIKI_HARDWARE_CAPACITY_AUDIT:PASS regions=256 irq_vectors=224 descriptor_fields=256")
    return 0


if __name__ == "__main__":
    sys.exit(main())
