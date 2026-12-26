#!/usr/bin/env python3
"""Generate the C11 Duck subsystem descriptor table from the canonical JSON matrix."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

MATURITY = {
    "specified": "DUCK_MATURITY_SPECIFIED",
    "implemented": "DUCK_MATURITY_IMPLEMENTED",
    "tested": "DUCK_MATURITY_TESTED",
    "integrated": "DUCK_MATURITY_INTEGRATED",
    "release_verified": "DUCK_MATURITY_RELEASE_VERIFIED",
}
EVIDENCE = {
    "none": "DUCK_EVIDENCE_NONE",
    "source": "DUCK_EVIDENCE_SOURCE",
    "host_tests": "DUCK_EVIDENCE_HOST_TESTS",
    "qemu": "DUCK_EVIDENCE_QEMU",
    "hardware": "DUCK_EVIDENCE_HARDWARE",
    "release": "DUCK_EVIDENCE_RELEASE",
}
FLAGS = {
    "privileged": "DUCK_SUBSYSTEM_FLAG_PRIVILEGED",
    "hardware_bound": "DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND",
    "user_space": "DUCK_SUBSYSTEM_FLAG_USER_SPACE",
    "host_tooling": "DUCK_SUBSYSTEM_FLAG_HOST_TOOLING",
}
ID_RE = re.compile(r"^[a-z][a-z0-9_]*$")


def load_and_validate(path: Path) -> dict:
    data = json.loads(path.read_text(encoding="utf-8"))
    if data.get("schema") != "duck.subsystem-matrix.v1" or data.get("version") != 1:
        raise ValueError("unsupported subsystem matrix schema/version")
    records = data.get("subsystems")
    if not isinstance(records, list) or not 1 <= len(records) <= 64:
        raise ValueError("subsystems must contain between 1 and 64 records")
    ids = [item.get("id") for item in records]
    if any(not isinstance(item, str) or not ID_RE.fullmatch(item) for item in ids):
        raise ValueError("every subsystem id must be lowercase snake_case")
    if len(set(ids)) != len(ids):
        raise ValueError("subsystem IDs must be unique")
    index = {item_id: position for position, item_id in enumerate(ids)}
    for record in records:
        if record.get("maturity") not in MATURITY or record.get("evidence") not in EVIDENCE:
            raise ValueError(f"{record.get('id')}: unknown maturity/evidence")
        primary = record.get("primary_languages")
        additional = record.get("additional_languages", [])
        if not isinstance(primary, list) or not primary or len(set(primary)) != len(primary):
            raise ValueError(f"{record.get('id')}: invalid primary language list")
        if not isinstance(additional, list) or len(set(additional)) != len(additional):
            raise ValueError(f"{record.get('id')}: invalid additional language list")
        if set(record.get("flags", [])) - FLAGS.keys():
            raise ValueError(f"{record.get('id')}: unknown flags")
        deps = record.get("depends_on", [])
        if len(set(deps)) != len(deps) or any(dep not in index for dep in deps):
            raise ValueError(f"{record.get('id')}: duplicate or unknown dependency")
        if record["id"] in deps:
            raise ValueError(f"{record['id']}: self-dependency")
    indegree = {item_id: 0 for item_id in ids}
    consumers = {item_id: [] for item_id in ids}
    for record in records:
        for dep in record["depends_on"]:
            indegree[record["id"]] += 1
            consumers[dep].append(record["id"])
    queue = [item_id for item_id in ids if indegree[item_id] == 0]
    visited = 0
    while queue:
        node = queue.pop()
        visited += 1
        for consumer in consumers[node]:
            indegree[consumer] -= 1
            if indegree[consumer] == 0:
                queue.append(consumer)
    if visited != len(ids):
        raise ValueError("subsystem dependency graph contains a cycle")
    return data


def generate(data: dict) -> str:
    records = data["subsystems"]
    index = {item["id"]: position for position, item in enumerate(records)}
    lines = [
        "/* Generated from catalogs/duck-subsystem-matrix.v1.json; do not edit. */",
        '#include "duck/subsystem_registry.h"',
        "",
        "const duck_subsystem_descriptor duck_subsystem_catalog[] = {",
    ]
    for record in records:
        mask = sum(1 << index[dep] for dep in record["depends_on"])
        flags = [FLAGS[value] for value in record["flags"]]
        flag_expr = " | ".join(flags) if flags else "0u"
        lines.append(
            "    { " + json.dumps(record["id"]) + ", " + json.dumps(record["name"]) +
            f", UINT64_C(0x{mask:016x}), {flag_expr}, " +
            MATURITY[record["maturity"]] + ", " + EVIDENCE[record["evidence"]] + ", 0u },"
        )
    lines.extend([
        "};",
        "",
        "const size_t duck_subsystem_catalog_count =",
        "    sizeof(duck_subsystem_catalog) / sizeof(duck_subsystem_catalog[0]);",
        "",
        "const duck_subsystem_registry duck_subsystem_catalog_registry = {",
        "    duck_subsystem_catalog,",
        "    sizeof(duck_subsystem_catalog) / sizeof(duck_subsystem_catalog[0]),",
        "    DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION",
        "};",
        "",
    ])
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    try:
        data = load_and_validate(args.input)
        generated = generate(data)
    except (OSError, ValueError, json.JSONDecodeError) as error:
        parser.error(str(error))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    temporary = args.output.with_suffix(args.output.suffix + ".tmp")
    temporary.write_text(generated, encoding="utf-8", newline="\n")
    temporary.replace(args.output)
    print(f"Generated {len(data['subsystems'])} Duck subsystem descriptors.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
