#!/usr/bin/env python3
"""Validate the DAK Neuro Hardware Functions v1 catalogue without extra deps."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "catalogs" / "neuro-hardware-functions.v1.json"

EXPECTED_FUNCTIONS = {
    "reverse_trace_step",
    "cold_difference",
    "cloud_power_plan",
    "copper_thermal_estimate",
    "pcb_load_assessment",
    "peripheral_power_sum",
    "boost_headroom",
    "hardware_equivalence",
    "system_equivalence",
    "system_debugger",
    "function_summator",
    "monopoly_summator",
    "neural_model_score",
}


def validate_catalog(catalog: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    if catalog.get("schema") != "dak.neuro-hardware-functions.v1":
        errors.append("unsupported schema")
    if catalog.get("version") != 1:
        errors.append("version must be 1")
    if catalog.get("owner") != "Ivan-VHS/DAK":
        errors.append("unexpected owner")
    if catalog.get("canonical_language") != "Reaper":
        errors.append("Reaper must remain the canonical policy language")

    functions = catalog.get("functions")
    if not isinstance(functions, list) or len(functions) != 13:
        errors.append("catalogue must contain exactly 13 functions")
        functions = []

    identifiers = [item.get("id") for item in functions if isinstance(item, dict)]
    if len(identifiers) != len(functions):
        errors.append("every function entry must be an object")
    if len(set(identifiers)) != len(identifiers):
        errors.append("function identifiers must be unique")
    if set(identifiers) != EXPECTED_FUNCTIONS:
        errors.append("function identifiers do not match the v1 register")

    for item in functions:
        if not isinstance(item, dict):
            continue
        for field in ("id", "reaper", "status", "domain", "effect", "boundary"):
            if not isinstance(item.get(field), str) or not item[field]:
                errors.append(f"{item.get('id', '<unknown>')}: {field} must be non-empty text")
        if item.get("status") not in {
            "reference_and_host_native",
            "reaper_reference_only",
        }:
            errors.append(f"{item.get('id', '<unknown>')}: invalid maturity status")
        if item.get("status") == "reference_and_host_native" and not item.get("native"):
            errors.append(f"{item.get('id', '<unknown>')}: native binding is required")

    limits = catalog.get("limits", {})
    expected_limits = {
        "scalar_magnitude": 1_000_000,
        "features_reaper": 128,
        "features_native_bitmask": 64,
        "trace_frames": 256,
        "power_devices_per_rail": 32,
        "function_terms": 128,
        "integer_exponent": 64,
        "market_share_total_min": 0.999,
        "market_share_total_max": 1.001,
    }
    for key, expected in expected_limits.items():
        if limits.get(key) != expected:
            errors.append(f"limit {key} must equal {expected}")

    policy = catalog.get("effect_policy", {})
    required_false = (
        "remote_transfer_performed",
        "mmio",
        "dma",
        "irq",
        "firmware_write",
        "clock_write",
        "voltage_write",
        "fan_control",
        "driver_install",
        "cross_rail_power_transfer",
    )
    if policy.get("default_data_scope") != "local_only":
        errors.append("default data scope must be local_only")
    for key in required_false:
        if policy.get(key) is not False:
            errors.append(f"effect {key} must remain disabled")

    return errors


def main() -> int:
    catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
    errors = validate_catalog(catalog)
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1
    print("DAK_NEURO_HARDWARE_CATALOG:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
