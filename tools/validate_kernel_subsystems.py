#!/usr/bin/env python3
"""Validate the canonical DAK 55-subsystem map against the repository tree."""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / ".architecture" / "kernel-subsystems.v1.json"
ALLOWED_MATURITY = {"partial-source", "contract-only", "planned"}
EXPECTED_CORES = {"platform-core", "execution-trust-core", "device-io-fabric"}
EXPECTED_CORE_RANGES = {
    "platform-core": range(1, 16),
    "execution-trust-core": range(16, 31),
    "device-io-fabric": range(31, 56),
}
EXPECTED_LAYERS = {
    "boot", "memory", "scheduling", "sync", "security", "abi",
    "drivers", "storage", "network", "media", "observability",
}


def fail(message: str) -> None:
    print(f"kernel-subsystem validation: FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    try:
        data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read manifest: {exc}")

    if data.get("schema_version") != 1 or data.get("product") != "DAK":
        fail("unsupported schema version or product identity")

    layers = data.get("layers")
    if not isinstance(layers, list) or len(layers) != 11:
        fail("expected exactly 11 subsystem layers")
    layer_ids = {item.get("id") for item in layers if isinstance(item, dict)}
    if layer_ids != EXPECTED_LAYERS:
        fail("layer identifiers do not match the canonical 11-layer set")

    cores = data.get("core_architecture")
    if not isinstance(cores, list) or len(cores) != 3:
        fail("expected exactly three kernel cores")
    core_ids = {item.get("id") for item in cores if isinstance(item, dict)}
    if core_ids != EXPECTED_CORES:
        fail("core identifiers do not match the canonical three-core architecture")
    for core in cores:
        expected_range = EXPECTED_CORE_RANGES[core["id"]]
        if core.get("subsystem_range") != [expected_range.start, expected_range.stop - 1]:
            fail(f"invalid subsystem range for {core['id']}")
        if core.get("subsystem_count") != len(expected_range):
            fail(f"invalid subsystem count for {core['id']}")

    subsystems = data.get("subsystems")
    if not isinstance(subsystems, list) or len(subsystems) != 55:
        fail("expected exactly 55 subsystem records")
    if data.get("subsystem_count") != len(subsystems):
        fail("subsystem_count does not match the record count")

    expected_ids = {f"DAK-KS-{index:03d}" for index in range(1, 56)}
    seen_ids: set[str] = set()
    graph: dict[str, list[str]] = {}

    for record in subsystems:
        if not isinstance(record, dict):
            fail("subsystem record must be an object")

        subsystem_id = record.get("id")
        ordinal = record.get("ordinal")
        if not isinstance(subsystem_id, str) or subsystem_id in seen_ids:
            fail(f"missing or duplicate subsystem id: {subsystem_id!r}")
        seen_ids.add(subsystem_id)
        if not isinstance(ordinal, int) or isinstance(ordinal, bool):
            fail(f"ordinal must be an integer for {subsystem_id}")
        if subsystem_id != f"DAK-KS-{ordinal:03d}":
            fail(f"ordinal/id mismatch for {subsystem_id}")
        if record.get("layer") not in EXPECTED_LAYERS:
            fail(f"unknown layer for {subsystem_id}")
        expected_core = (
            "platform-core" if ordinal <= 15
            else "execution-trust-core" if ordinal <= 30
            else "device-io-fabric"
        )
        if record.get("core") != expected_core:
            fail(f"subsystem-to-core ownership mismatch for {subsystem_id}")
        if record.get("maturity") not in ALLOWED_MATURITY:
            fail(f"unknown maturity for {subsystem_id}")
        runtime_integration = record.get("runtime_integration")
        integration_evidence = record.get("integration_evidence")
        if runtime_integration not in {"not_proven", "stage1-bootstrap"}:
            fail(f"unknown runtime integration state for {subsystem_id}")
        if not isinstance(integration_evidence, list):
            fail(f"integration_evidence must be a list for {subsystem_id}")
        if (runtime_integration == "stage1-bootstrap") != bool(integration_evidence):
            fail(f"stage1 integration evidence does not match runtime state for {subsystem_id}")
        if record.get("hardware_qualification") != "not_proven":
            fail(f"catalogue must not overstate hardware qualification for {subsystem_id}")

        source_files = record.get("source_files")
        if not isinstance(source_files, list):
            fail(f"source_files must be a list for {subsystem_id}")
        if record["maturity"] == "planned" and source_files:
            fail(f"planned subsystem unexpectedly lists source files: {subsystem_id}")
        if record["maturity"] == "partial-source" and not source_files:
            fail(f"partial-source subsystem has no evidence files: {subsystem_id}")

        related_tests = record.get("related_tests", [])
        if not isinstance(related_tests, list):
            fail(f"related_tests must be a list for {subsystem_id}")
        for relative in source_files + related_tests + integration_evidence:
            if not isinstance(relative, str) or not relative:
                fail(f"invalid repository path in {subsystem_id}")
            candidate = (ROOT / relative).resolve()
            if ROOT not in candidate.parents or not candidate.is_file():
                fail(f"missing or unsafe repository path {relative!r} in {subsystem_id}")

        dependencies = record.get("dependencies")
        if not isinstance(dependencies, list) or len(dependencies) != len(set(dependencies)):
            fail(f"invalid dependency list for {subsystem_id}")
        graph[subsystem_id] = dependencies

    if seen_ids != expected_ids:
        fail("subsystem ids are not the contiguous DAK-KS-001..055 sequence")
    for core_id, expected_range in EXPECTED_CORE_RANGES.items():
        assigned = sorted(
            item["ordinal"] for item in subsystems if item.get("core") == core_id
        )
        if assigned != list(expected_range):
            fail(f"{core_id} does not own its exact contiguous subsystem range")

    for subsystem_id, dependencies in graph.items():
        for dependency in dependencies:
            if dependency not in graph:
                fail(f"{subsystem_id} references unknown dependency {dependency}")

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(node: str) -> None:
        if node in visiting:
            fail(f"dependency cycle detected at {node}")
        if node in visited:
            return
        visiting.add(node)
        for dependency in graph[node]:
            visit(dependency)
        visiting.remove(node)
        visited.add(node)

    for subsystem_id in graph:
        visit(subsystem_id)

    registry_header = ROOT / "kernel" / "subsystems" / "registry.h"
    registry_source = ROOT / "kernel" / "subsystems" / "registry.c"
    if not registry_header.is_file() or not registry_source.is_file():
        fail("runtime registry source/header are missing")

    print(
        "kernel-subsystem validation: PASS "
        f"({len(subsystems)} subsystems, {len(layers)} layers, "
        f"{len(visited)} dependency nodes)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
