#!/usr/bin/env python3
"""Validate Duck subsystem ownership, dependency, evidence and source-path contracts."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ID_RE = re.compile(r"^[a-z][a-z0-9_]*$")
MATURITY = ["specified", "implemented", "tested", "integrated", "release_verified"]
EVIDENCE = ["none", "source", "host_tests", "qemu", "hardware", "release"]
FLAGS = {"privileged", "hardware_bound", "user_space", "host_tooling"}
EXPECTED_COUNT = 44


def validate_payload(data: dict, root: Path | None = None) -> list[str]:
    errors: list[str] = []
    if data.get("schema") != "duck.subsystem-matrix.v1" or data.get("version") != 1:
        errors.append("unsupported schema/version")
    if data.get("product") != "Duck" or data.get("repository") != "Ivan-VHS/DAK":
        errors.append("unexpected product or repository identity")
    records = data.get("subsystems")
    if not isinstance(records, list):
        return errors + ["subsystems must be an array"]
    if len(records) != EXPECTED_COUNT:
        errors.append(f"expected {EXPECTED_COUNT} subsystem rows, got {len(records)}")
    if len(records) > 64:
        errors.append("C11 registry supports at most 64 subsystems")
    ids = [item.get("id") if isinstance(item, dict) else None for item in records]
    for item_id in ids:
        if not isinstance(item_id, str) or not ID_RE.fullmatch(item_id):
            errors.append(f"invalid subsystem id: {item_id!r}")
    if len(set(item_id for item_id in ids if isinstance(item_id, str))) != len(ids):
        errors.append("subsystem IDs must be unique")
    known = {item_id for item_id in ids if isinstance(item_id, str)}
    maturity_rank = {name: index for index, name in enumerate(MATURITY)}
    evidence_rank = {name: index for index, name in enumerate(EVIDENCE)}

    for item in records:
        if not isinstance(item, dict):
            continue
        item_id = item.get("id", "<missing>")
        primary = item.get("primary_languages")
        additional = item.get("additional_languages")
        if not isinstance(primary, list) or not primary or any(not isinstance(x, str) or not x.strip() for x in primary):
            errors.append(f"{item_id}: at least one primary language is required")
        elif len(primary) != len(set(primary)):
            errors.append(f"{item_id}: duplicate primary language")
        if not isinstance(additional, list) or any(not isinstance(x, str) or not x.strip() for x in additional):
            errors.append(f"{item_id}: invalid additional language list")
        elif len(additional) != len(set(additional)):
            errors.append(f"{item_id}: duplicate additional language")
        flags = item.get("flags")
        if not isinstance(flags, list) or len(flags) != len(set(flags)) or set(flags) - FLAGS:
            errors.append(f"{item_id}: invalid subsystem flags")
        dependencies = item.get("depends_on")
        if not isinstance(dependencies, list) or len(dependencies) != len(set(dependencies)):
            errors.append(f"{item_id}: invalid dependency list")
        else:
            for dependency in dependencies:
                if dependency not in known:
                    errors.append(f"{item_id}: unknown dependency {dependency}")
                if dependency == item_id:
                    errors.append(f"{item_id}: self-dependency")
        maturity = item.get("maturity")
        evidence = item.get("evidence")
        if maturity not in maturity_rank or evidence not in evidence_rank:
            errors.append(f"{item_id}: unknown maturity/evidence level")
        elif maturity_rank[maturity] >= maturity_rank["tested"] and evidence_rank[evidence] < evidence_rank["host_tests"]:
            errors.append(f"{item_id}: tested maturity requires host-test evidence")
        elif maturity == "integrated" and evidence_rank[evidence] < evidence_rank["qemu"]:
            errors.append(f"{item_id}: integrated maturity requires QEMU evidence")
        elif maturity == "release_verified" and evidence != "release":
            errors.append(f"{item_id}: release-verified maturity requires release evidence")
        if not isinstance(item.get("acceptance_gate"), str) or not item["acceptance_gate"].strip():
            errors.append(f"{item_id}: acceptance gate is missing")
        if maturity == "specified" and evidence != "none":
            errors.append(f"{item_id}: specified subsystem cannot claim implementation evidence")

    if not any("unknown dependency" in error for error in errors):
        adjacency = {item["id"]: item.get("depends_on", []) for item in records}
        visiting: set[str] = set()
        visited: set[str] = set()

        def visit(node: str) -> None:
            if node in visiting:
                errors.append(f"dependency cycle reaches {node}")
                return
            if node in visited:
                return
            visiting.add(node)
            for dependency in adjacency.get(node, []):
                if dependency in adjacency:
                    visit(dependency)
            visiting.remove(node)
            visited.add(node)

        for node in adjacency:
            visit(node)

    primitives = data.get("verified_primitives")
    if not isinstance(primitives, list) or not primitives:
        errors.append("verified_primitives must be a non-empty array")
    else:
        primitive_ids = [item.get("id") for item in primitives if isinstance(item, dict)]
        if len(primitive_ids) != len(set(primitive_ids)):
            errors.append("verified primitive IDs must be unique")
        for primitive in primitives:
            if not isinstance(primitive, dict):
                errors.append("verified primitive record must be an object")
                continue
            primitive_id = primitive.get("id", "<missing>")
            if primitive.get("state") != "tested" or primitive.get("evidence") != "host_tests":
                errors.append(f"{primitive_id}: primitives may only claim the declared host-tested level")
            source_paths = primitive.get("source_paths", [])
            test_paths = primitive.get("test_paths", [])
            if not source_paths or not test_paths:
                errors.append(f"{primitive_id}: source and test paths are required")
            if root is not None:
                for relative in [*source_paths, *test_paths]:
                    path = Path(relative)
                    if path.is_absolute() or ".." in path.parts:
                        errors.append(f"{primitive_id}: unsafe repository path {relative}")
                    elif not (root / path).is_file():
                        errors.append(f"{primitive_id}: missing repository evidence file {relative}")

    policy = data.get("advertisement_policy", {})
    if policy.get("minimum_general_maturity") != "integrated":
        errors.append("general advertisement floor must be integrated")
    if policy.get("minimum_general_evidence") != "qemu":
        errors.append("general advertisement floor must include QEMU evidence")
    if policy.get("minimum_hardware_evidence") != "hardware":
        errors.append("hardware advertisement must require hardware evidence")
    if policy.get("host_tests_are_not_hardware_evidence") is not True:
        errors.append("host tests must not be treated as hardware evidence")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--catalog", type=Path, default=None)
    args = parser.parse_args()
    root = args.root.resolve()
    catalog_path = args.catalog or root / "catalogs/duck-subsystem-matrix.v1.json"
    try:
        data = json.loads(catalog_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        parser.error(str(error))
    errors = validate_payload(data, root=root)
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print(f"Validated {len(data['subsystems'])} subsystem contracts, {len(data['verified_primitives'])} host-tested primitives and the advertisement policy.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
