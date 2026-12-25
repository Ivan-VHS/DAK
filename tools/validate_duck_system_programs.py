#!/usr/bin/env python3
"""Validate Duck's canonical 563-entry DKSYS policy catalogue."""

from __future__ import annotations

import argparse
import copy
import json
import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "duck-system-programs-563.v1.json"
SCHEMA = ROOT / "schemas" / "duck-system-programs-563.v1.schema.json"
ID_PATTERN = re.compile(r"^DKSYS-[0-9]{4}$")
NAME_PATTERN = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)+$")
CAPABILITY_PATTERN = re.compile(r"^system\.[a-z]+\.(read|write|admin)$")
PROVIDER_PATTERN = re.compile(r"^native\.[a-z]+$")
EXPECTED_PROVIDERS = {
    "DKSYS-0063": ("scheduler-cpu-topology-inspect", "scheduler", "system.scheduler.read", "read", "native.scheduler"),
    "DKSYS-0065": ("scheduler-cpu-topology-profile", "scheduler", "system.scheduler.read", "read", "native.scheduler"),
    "DKSYS-0389": ("diagnostics-benchmark-result-inspect", "diagnostics", "system.diagnostics.read", "read", "native.diagnostics"),
}


def validate_catalog(data: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["catalogue root must be an object"]

    fixed = {
        "schema_id": "duck.system-programs.563.v1",
        "system": "Duck",
        "source_language": "Reaper",
        "version": 1,
        "count": 563,
        "execution_contract": "capability-checked request admission only",
        "maturity": "policy-catalogued",
    }
    for key, expected in fixed.items():
        if data.get(key) != expected:
            errors.append(f"{key} must be {expected!r}")

    boundary = data.get("implementation_boundary")
    if not isinstance(boundary, str) or len(boundary.strip()) < 40:
        errors.append("implementation_boundary must state that admission is not execution")

    limits = data.get("limits")
    expected_limits = {
        "max_argument_bytes": 65536,
        "max_request_id": 4294967295,
        "max_sequence": 4294967295,
    }
    if not isinstance(limits, dict):
        errors.append("limits must be an object")
    else:
        for key, expected in expected_limits.items():
            if limits.get(key) != expected:
                errors.append(f"limits.{key} must be {expected}")

    domains = data.get("domains")
    if not isinstance(domains, list) or len(domains) != 23:
        errors.append("domains must contain exactly 23 entries")
        domains = domains if isinstance(domains, list) else []

    domain_counts: dict[str, int] = {}
    for domain in domains:
        if not isinstance(domain, dict):
            errors.append("each domain must be an object")
            continue
        domain_id = domain.get("id")
        name = domain.get("name")
        count = domain.get("count")
        if not isinstance(domain_id, str) or not re.fullmatch(r"[a-z][a-z0-9-]*", domain_id):
            errors.append(f"invalid domain id: {domain_id!r}")
            continue
        if domain_id in domain_counts:
            errors.append(f"duplicate domain id: {domain_id}")
        if not isinstance(name, str) or not name.strip():
            errors.append(f"{domain_id}: missing domain name")
        if type(count) is not int or count < 1:
            errors.append(f"{domain_id}: domain count must be positive")
        else:
            domain_counts[domain_id] = count
    if sum(domain_counts.values()) != 563:
        errors.append("domain counts must sum to exactly 563")

    programs = data.get("programs")
    if not isinstance(programs, list) or len(programs) != 563:
        errors.append("programs must contain exactly 563 entries")
        programs = programs if isinstance(programs, list) else []

    ids: set[str] = set()
    names: set[str] = set()
    observed_counts = {key: 0 for key in domain_counts}
    for index, program in enumerate(programs, start=1):
        if not isinstance(program, dict):
            errors.append(f"program {index} must be an object")
            continue

        expected_id = f"DKSYS-{index:04d}"
        program_id = program.get("id")
        if not isinstance(program_id, str) or not ID_PATTERN.fullmatch(program_id):
            errors.append(f"program {index}: invalid DKSYS id")
        elif program_id != expected_id:
            errors.append(f"program {index}: expected stable id {expected_id}, got {program_id}")

        if program_id in ids:
            errors.append(f"duplicate program id: {program_id}")
        if isinstance(program_id, str):
            ids.add(program_id)

        name = program.get("name")
        if not isinstance(name, str) or not NAME_PATTERN.fullmatch(name):
            errors.append(f"{expected_id}: invalid program name")
        elif name in names:
            errors.append(f"duplicate program name: {name}")
        else:
            names.add(name)

        domain = program.get("domain")
        if domain not in domain_counts:
            errors.append(f"{expected_id}: unknown domain {domain!r}")
        else:
            observed_counts[domain] += 1

        if not isinstance(program.get("object"), str) or not program["object"].strip():
            errors.append(f"{expected_id}: object must be non-empty")
        if not isinstance(program.get("action"), str) or not program["action"].strip():
            errors.append(f"{expected_id}: action must be non-empty")

        capability = program.get("capability")
        if not isinstance(capability, str) or not CAPABILITY_PATTERN.fullmatch(capability):
            errors.append(f"{expected_id}: invalid system capability")
        if not isinstance(program.get("provider"), str) or not PROVIDER_PATTERN.fullmatch(program["provider"]):
            errors.append(f"{expected_id}: invalid native provider")

        effect = program.get("effect")
        if effect not in {"read", "write", "privileged"}:
            errors.append(f"{expected_id}: unsupported effect {effect!r}")
        elif isinstance(capability, str):
            suffix = {"read": ".read", "write": ".write", "privileged": ".admin"}[effect]
            if not capability.endswith(suffix):
                errors.append(f"{expected_id}: effect and capability suffix disagree")

        if program.get("maturity") != "policy-catalogued":
            errors.append(f"{expected_id}: catalogue entry cannot claim executable maturity")
        if program.get("execution") != "native-adapter-required":
            errors.append(f"{expected_id}: native provider adapter must remain explicit")

        summary = program.get("summary")
        if not isinstance(summary, str) or len(summary.strip()) < 30:
            errors.append(f"{expected_id}: summary is too short")

        required = EXPECTED_PROVIDERS.get(expected_id)
        if required is not None:
            expected_name, expected_domain, expected_cap, expected_effect, expected_provider = required
            actual = (name, domain, capability, effect, program.get("provider"))
            if actual != required:
                errors.append(f"{expected_id}: Pytyliki host-provider mapping does not match canonical DAK metadata")

    for domain_id, expected_count in domain_counts.items():
        actual_count = observed_counts.get(domain_id, 0)
        if actual_count != expected_count:
            errors.append(f"{domain_id}: expected {expected_count} programs, found {actual_count}")

    if len(ids) != 563 or len(names) != 563:
        errors.append("all 563 program IDs and names must be unique")

    return errors


def run_self_tests(data: Any) -> None:
    if validate_catalog(data):
        raise AssertionError("canonical catalogue must pass before negative tests")

    broken = copy.deepcopy(data)
    broken["programs"].pop()
    if not validate_catalog(broken):
        raise AssertionError("catalogue size mismatch was not rejected")

    broken = copy.deepcopy(data)
    broken["programs"][0]["maturity"] = "implemented"
    if not validate_catalog(broken):
        raise AssertionError("false implementation maturity was not rejected")

    broken = copy.deepcopy(data)
    broken["programs"][62]["id"] = "DKSYS-0001"
    if not validate_catalog(broken):
        raise AssertionError("duplicate / reordered ID was not rejected")

    broken = copy.deepcopy(data)
    broken["programs"][64]["capability"] = "system.device.admin"
    if not validate_catalog(broken):
        raise AssertionError("provider capability change was not rejected")

    broken = copy.deepcopy(data)
    broken["programs"][100]["execution"] = "launchable"
    if not validate_catalog(broken):
        raise AssertionError("unqualified executable claim was not rejected")

    broken = copy.deepcopy(data)
    broken["domains"][0]["count"] += 1
    if not validate_catalog(broken):
        raise AssertionError("domain count mismatch was not rejected")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="run negative-case tests")
    parser.add_argument("catalogue", nargs="?", type=Path, default=CATALOG)
    args = parser.parse_args()

    try:
        data = json.loads(args.catalogue.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"Cannot load {args.catalogue}: {error}", file=sys.stderr)
        return 2

    errors = validate_catalog(data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    print("Duck canonical system-program catalogue: 563 DKSYS entries across 23 domains.")
    print("Maturity: policy-catalogued; native adapters required; catalogue admission is not execution.")
    if args.self_test:
        try:
            run_self_tests(data)
        except AssertionError as error:
            print(f"SELF-TEST FAILED: {error}", file=sys.stderr)
            return 1
        print("Duck system-program catalogue self-tests: passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
