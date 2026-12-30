#!/usr/bin/env python3
"""Validate the integrated Pytyliki Workbench capability catalogue."""
from __future__ import annotations

import json
import re
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "workbench-capabilities.v1.json"
EXPECTED_SUITES = {
    "process-observatory": 14,
    "file-integrity": 31,
    "memory-insights": 15,
    "runtime-observability": 12,
    "ipc-network-lab": 7,
    "security-posture": 6,
    "device-evidence": 8,
    "system-events": 3,
}
ALLOWED_OWNERS = {
    "Ivan-VHS/Pytyliki",
    "Ivan-VHS/DAK",
    "Ivan-VHS/OPlague",
    "Ivan-VHS/Reaper",
    "Ivan-VHS/VentuSample",
}
ALLOWED_MATURITY = {"planned", "partial", "existing"}
ALLOWED_EFFECTS = {
    "read_only",
    "preview_only",
    "simulation_only",
    "bounded_benchmark",
    "explicit_output_only",
    "operator_approval",
}
FORBIDDEN_PRODUCT_LABELS = (
    "ToolNG",
    "Kloz",
    "ReaperCripple",
    "SaintSI",
    "SAMBU",
)


def load_catalog(path: Path = CATALOG) -> dict[str, Any]:
    payload = json.loads(path.read_text(encoding="utf-8"))
    if payload.get("schema") != "pytyliki.integrated-workbench-capabilities.v1":
        raise ValueError("unsupported capability catalogue schema")
    if payload.get("version") != 1:
        raise ValueError("unsupported capability catalogue version")

    suites = payload.get("suites")
    capabilities = payload.get("capabilities")
    if not isinstance(suites, list) or not isinstance(capabilities, list):
        raise ValueError("suites and capabilities must be arrays")

    suite_map = {item.get("id"): item for item in suites if isinstance(item, dict)}
    if set(suite_map) != set(EXPECTED_SUITES):
        raise ValueError("suite IDs do not match the canonical Workbench surfaces")
    for suite_id, expected_count in EXPECTED_SUITES.items():
        if suite_map[suite_id].get("capability_count") != expected_count:
            raise ValueError(f"{suite_id}: declared capability count is incorrect")
        if suite_map[suite_id].get("owner") not in ALLOWED_OWNERS:
            raise ValueError(f"{suite_id}: unknown canonical owner")

    ids: list[str] = []
    order: list[int] = []
    counts = {suite_id: 0 for suite_id in EXPECTED_SUITES}
    for item in capabilities:
        if not isinstance(item, dict):
            raise ValueError("each capability must be an object")
        capability_id = item.get("id")
        if not isinstance(capability_id, str) or not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", capability_id):
            raise ValueError("capability IDs must be stable lowercase kebab-case")
        ids.append(capability_id)
        if item.get("suite") not in suite_map:
            raise ValueError(f"{capability_id}: unknown suite")
        counts[item["suite"]] += 1
        if item.get("owner") not in ALLOWED_OWNERS:
            raise ValueError(f"{capability_id}: unknown owner")
        if item.get("maturity") not in ALLOWED_MATURITY:
            raise ValueError(f"{capability_id}: invalid maturity")
        if item.get("effect_policy") not in ALLOWED_EFFECTS:
            raise ValueError(f"{capability_id}: invalid effect policy")
        expected_enabled = item["maturity"] != "planned"
        if item.get("enabled") is not expected_enabled:
            raise ValueError(f"{capability_id}: enabled flag contradicts maturity")
        sequence = item.get("migration_sequence")
        if isinstance(sequence, bool) or not isinstance(sequence, int):
            raise ValueError(f"{capability_id}: migration sequence must be an integer")
        order.append(sequence)
        for field in ("name", "surface", "implementation_status"):
            if not isinstance(item.get(field), str) or not item[field].strip():
                raise ValueError(f"{capability_id}: missing {field}")
        evidence = item.get("evidence", [])
        if not isinstance(evidence, list) or any(not isinstance(path, str) for path in evidence):
            raise ValueError(f"{capability_id}: evidence must be a string array")
        if item["maturity"] == "planned" and item.get("implementation_status") != "not_implemented":
            raise ValueError(f"{capability_id}: planned capability must remain unavailable")

    if len(capabilities) != 96 or len(ids) != len(set(ids)):
        raise ValueError("catalogue must contain 96 unique integrated capability IDs")
    if sorted(order) != list(range(1, 97)):
        raise ValueError("migration sequence must be a complete 1..96 order")
    if counts != EXPECTED_SUITES:
        raise ValueError("suite membership does not match declared capability counts")

    summary = payload.get("summary", {})
    if not isinstance(summary, dict):
        raise ValueError("summary must be an object")

    subcapability_ids: list[str] = []
    for parent in capabilities:
        for subcapability in parent.get("subcapabilities", []):
            if not isinstance(subcapability, dict):
                raise ValueError(f"{parent['id']}: nested capability must be an object")
            sub_id = subcapability.get("id")
            if not isinstance(sub_id, str) or not re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", sub_id):
                raise ValueError(f"{parent['id']}: nested capability ID is invalid")
            subcapability_ids.append(sub_id)
            if subcapability.get("maturity") != "planned" or subcapability.get("enabled") is not False:
                raise ValueError(f"{sub_id}: supplemental capability must remain disabled until implemented")
            if subcapability.get("effect_policy") not in ALLOWED_EFFECTS:
                raise ValueError(f"{sub_id}: invalid effect policy")
            if not isinstance(subcapability.get("name"), str) or not subcapability["name"].strip():
                raise ValueError(f"{sub_id}: missing display name")
    if len(subcapability_ids) != 4 or len(subcapability_ids) != len(set(subcapability_ids)):
        raise ValueError("exactly four unique supplemental capabilities are required")
    if summary.get("additional_subcapabilities") != len(subcapability_ids):
        raise ValueError("supplemental capability count does not match nested items")

    serialized = json.dumps(payload, ensure_ascii=False)
    if any(label.casefold() in serialized.casefold() for label in FORBIDDEN_PRODUCT_LABELS):
        raise ValueError("retired product labels must not appear in the active catalogue")

    if summary.get("total_capabilities") != 96:
        raise ValueError("summary total does not match catalogue")
    actual_available = sum(item["maturity"] != "planned" for item in capabilities)
    if summary.get("implemented_or_existing") != actual_available:
        raise ValueError("summary availability count does not match capability entries")
    if summary.get("pending") != len(capabilities) - actual_available:
        raise ValueError("summary pending count does not match capability entries")

    return payload


def main() -> int:
    payload = load_catalog()
    summary = payload["summary"]
    print(
        "OK: "
        f"{summary['total_capabilities']} integrated capabilities, "
        f"{len(payload['suites'])} application surfaces, "
        f"{summary['implemented_or_existing']} available and "
        f"{summary['pending']} planned"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
