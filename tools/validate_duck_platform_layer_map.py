#!/usr/bin/env python3
"""Validate Duck's 44-layer implementation/evidence inventory.

This checks metadata, dependency integrity and repository provenance paths.
It does not compile, execute, qualify or certify any component or hardware.
"""
from __future__ import annotations
import argparse
import json
import sys
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA_ID = "dak.platform-layer-map.v1"
EXPECTED_LAYERS = 44
MATURITY = {"source-present-unqualified", "partial", "contract-only", "planned"}
OWNERS = {"dak_os_integration", "reaper_policy_contract", "pytyliki_native_mechanism",
          "native_bootstrap_compatibility", "not_assigned_yet"}
PATH_FIELDS = ("source_paths", "test_paths", "contract_paths")


def _text(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _safe_path(value: Any) -> bool:
    if not _text(value):
        return False
    path = PurePosixPath(value)
    return not path.is_absolute() and ".." not in path.parts and "\\" not in value


def validate_manifest(root: Path, data: dict[str, Any], *, check_paths: bool = True) -> list[str]:
    errors: list[str] = []
    if data.get("schema") != SCHEMA_ID:
        errors.append(f"schema must be {SCHEMA_ID}")
    if data.get("version") != 1 or data.get("product") != "Duck":
        errors.append("version/product identity mismatch")
    if data.get("repository") != "Ivan-VHS/DAK":
        errors.append("repository must be Ivan-VHS/DAK")
    if data.get("expected_layer_count") != EXPECTED_LAYERS:
        errors.append(f"expected_layer_count must be {EXPECTED_LAYERS}")

    claim = data.get("claim_policy")
    if not isinstance(claim, dict):
        errors.append("claim_policy must be an object")
    else:
        if claim.get("universal_hardware_support") is not False:
            errors.append("universal_hardware_support must remain false")
        for key in ("target_specific", "dependency_graph_must_be_qualified",
                    "host_or_emulator_evidence_is_not_hardware_evidence",
                    "ui_prototype_is_not_kernel_or_driver_evidence",
                    "empty_or_placeholder_handlers_are_not_implementation_evidence"):
            if claim.get(key) is not True:
                errors.append(f"claim_policy.{key} must be true")
        required = claim.get("support_claim_requires")
        if not isinstance(required, list) or len(set(required)) < 8:
            errors.append("support_claim_requires must enumerate all eight evidence fields")

    ownership = data.get("repository_language_ownership")
    expected_ownership = {"control_language": "Reaper", "bounded_native_mechanisms": "Pytyliki",
                          "required_native_implementation_anchor": "C",
                          "operating_system_and_integration_owner": "DAK"}
    if not isinstance(ownership, dict):
        errors.append("repository_language_ownership must be an object")
    else:
        for key, expected in expected_ownership.items():
            if ownership.get(key) != expected:
                errors.append(f"repository language ownership mismatch: {key}")

    profiles = data.get("target_profiles")
    if not isinstance(profiles, list) or not profiles:
        errors.append("target_profiles must be a non-empty list")
    else:
        seen_profiles: set[str] = set()
        for profile in profiles:
            if not isinstance(profile, dict) or not _text(profile.get("id")):
                errors.append("each target profile needs a non-empty id")
                continue
            profile_id = profile["id"]
            if profile_id in seen_profiles:
                errors.append(f"duplicate target profile id {profile_id}")
            seen_profiles.add(profile_id)
            if profile.get("kind") not in {"host", "emulator", "hardware"}:
                errors.append(f"target profile {profile_id} has an invalid kind")
            if profile.get("qualification_status") not in {"not_verified", "blocked", "qualified"}:
                errors.append(f"target profile {profile_id} has an invalid qualification_status")
            if profile.get("qualification_status") == "qualified" and not profile.get("evidence"):
                errors.append(f"qualified target profile {profile_id} has no evidence")

    layers = data.get("layers")
    if not isinstance(layers, list):
        errors.append("layers must be an array")
        return errors
    if len(layers) != EXPECTED_LAYERS:
        errors.append(f"layers must contain exactly {EXPECTED_LAYERS} entries")

    by_id: dict[int, dict[str, Any]] = {}
    for index, layer in enumerate(layers):
        label = f"layers[{index}]"
        if not isinstance(layer, dict):
            errors.append(f"{label} must be an object")
            continue
        layer_id = layer.get("id")
        if not isinstance(layer_id, int) or isinstance(layer_id, bool) or not 1 <= layer_id <= 64:
            errors.append(f"{label}.id must be an integer in [1, 64]")
            continue
        if layer_id in by_id:
            errors.append(f"duplicate layer id {layer_id}")
        by_id[layer_id] = layer
        if not _text(layer.get("name")) or layer.get("domain") not in {"core", "graphics"}:
            errors.append(f"{label} has invalid name/domain")
        requested = layer.get("requested_language_profile")
        if not isinstance(requested, dict) or not isinstance(requested.get("primary"), list) or not requested["primary"]:
            errors.append(f"{label}.requested_language_profile.primary must be a non-empty list")
        elif not all(_text(item) for item in requested["primary"]):
            errors.append(f"{label}.requested_language_profile.primary has an empty language")
        if not isinstance(requested, dict) or not isinstance(requested.get("supporting"), list) or not all(
            _text(item) for item in requested.get("supporting", [])
        ):
            errors.append(f"{label}.requested_language_profile.supporting must be a language list")

        observed = layer.get("observed_implementation")
        if not isinstance(observed, dict):
            errors.append(f"{label}.observed_implementation must be an object")
            continue
        if observed.get("state") not in MATURITY:
            errors.append(f"{label} has an unknown or overstated maturity state")
        if observed.get("ownership") not in OWNERS:
            errors.append(f"{label} has an unknown ownership boundary")
        if not isinstance(observed.get("languages"), list) or not all(
            _text(lang) for lang in observed.get("languages", [])
        ):
            errors.append(f"{label}.observed_implementation.languages must be a language array")
        for field in PATH_FIELDS:
            values = observed.get(field)
            if not isinstance(values, list):
                errors.append(f"{label}.observed_implementation.{field} must be an array")
                continue
            for value in values:
                if not _safe_path(value):
                    errors.append(f"{label}.{field} contains an unsafe or empty repository path: {value!r}")
                elif check_paths and not (root / value).is_file():
                    errors.append(f"{label}.{field} path does not exist in the repository: {value}")
        if layer.get("hardware_qualification") != "not_verified":
            errors.append(f"{label} must remain hardware_qualification='not_verified' until target evidence is attached")
        if not _text(layer.get("current_evidence_note")):
            errors.append(f"{label}.current_evidence_note must explain observed state")
        gates = layer.get("remaining_gates")
        if not isinstance(gates, list) or not gates or not all(_text(gate) for gate in gates):
            errors.append(f"{label}.remaining_gates must list concrete outstanding work")
        dependencies = layer.get("depends_on")
        if not isinstance(dependencies, list) or any(
            not isinstance(dep, int) or isinstance(dep, bool) or not 1 <= dep <= 64
            for dep in dependencies
        ):
            errors.append(f"{label}.depends_on must be an array of valid layer IDs")
        elif len(dependencies) != len(set(dependencies)):
            errors.append(f"{label}.depends_on contains duplicate IDs")
        elif layer_id in dependencies:
            errors.append(f"layer {layer_id} cannot depend on itself")

    if set(by_id) != set(range(1, EXPECTED_LAYERS + 1)):
        errors.append("layer IDs must be contiguous from 1 through 44")

    graph: dict[int, list[int]] = {}
    for layer_id, layer in by_id.items():
        deps = layer.get("depends_on", [])
        if isinstance(deps, list):
            graph[layer_id] = [dep for dep in deps if isinstance(dep, int) and not isinstance(dep, bool)]
            for dep in graph[layer_id]:
                if dep not in by_id:
                    errors.append(f"layer {layer_id} depends on missing layer {dep}")

    visit: dict[int, int] = {}
    def walk(node: int) -> None:
        state = visit.get(node, 0)
        if state == 1:
            errors.append(f"dependency cycle detected at layer {node}")
            return
        if state == 2:
            return
        visit[node] = 1
        for dep in graph.get(node, []):
            if dep in graph:
                walk(dep)
        visit[node] = 2

    for node in graph:
        if visit.get(node, 0) == 0:
            walk(node)
    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="DAK repository root")
    parser.add_argument("--manifest", type=Path,
                        default=Path("manifests/duck-platform-layer-map.v1.json"),
                        help="manifest path relative to --root")
    args = parser.parse_args(argv)
    try:
        data = json.loads((args.root / args.manifest).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"platform layer map: cannot read manifest: {exc}", file=sys.stderr)
        return 2
    errors = validate_manifest(args.root, data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        print(f"platform layer map: FAILED ({len(errors)} error(s))", file=sys.stderr)
        return 1
    states: dict[str, int] = {}
    for layer in data["layers"]:
        state = layer["observed_implementation"]["state"]
        states[state] = states.get(state, 0) + 1
    print(f"platform layer map: OK ({len(data['layers'])} layers; {', '.join(f'{k}={v}' for k, v in sorted(states.items()))})")
    print("hardware qualification: NOT VERIFIED for every target")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
