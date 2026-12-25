#!/usr/bin/env python3
"""Fail-closed readiness gate for Duck's 563 system utility contracts.

This validator deliberately does not execute utilities or perform privileged host
operations. It prevents policy catalogue entries from being mistaken for native
binaries until implementation, tests, build target and CI evidence are recorded.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "catalogs" / "duck-system-programs-563.v1.json"
READINESS = ROOT / "catalogs" / "duck-native-utility-readiness.v1.json"
EXPECTED_COUNT = 563
EFFECTS = {"read", "write", "privileged"}


def _read_json(path: Path) -> Any:
    with path.open("r", encoding="utf-8") as stream:
        return json.load(stream)


def _safe_repo_file(root: Path, relative: str) -> Path | None:
    if not isinstance(relative, str) or not relative.strip():
        return None
    candidate = Path(relative)
    if candidate.is_absolute() or ".." in candidate.parts:
        return None
    resolved = (root / candidate).resolve()
    if resolved == root.resolve() or root.resolve() not in resolved.parents:
        return None
    return resolved if resolved.is_file() else None


def validate(catalog: Any, readiness: Any, root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    if not isinstance(catalog, dict):
        return ["source catalogue must be a JSON object"]
    if not isinstance(readiness, dict):
        return ["readiness record must be a JSON object"]

    if catalog.get("schema_id") != "duck.system-programs.563.v1":
        errors.append("unsupported system program catalogue schema")
    if catalog.get("count") != EXPECTED_COUNT:
        errors.append(f"catalogue count must be {EXPECTED_COUNT}")

    programs = catalog.get("programs")
    if not isinstance(programs, list) or len(programs) != EXPECTED_COUNT:
        errors.append(f"catalogue must contain exactly {EXPECTED_COUNT} program records")
        programs = []

    by_id: dict[str, dict[str, Any]] = {}
    provider_names: set[str] = set()
    for index, program in enumerate(programs):
        prefix = f"programs[{index}]"
        if not isinstance(program, dict):
            errors.append(f"{prefix} must be an object")
            continue
        program_id = program.get("id")
        if not isinstance(program_id, str) or re.fullmatch(r"DKSYS-[0-9]{4}", program_id) is None:
            errors.append(f"{prefix}.id must use DKSYS-NNNN format")
            continue
        if program_id in by_id:
            errors.append(f"duplicate program ID: {program_id}")
        by_id[program_id] = program

        effect = program.get("effect")
        if effect not in EFFECTS:
            errors.append(f"{prefix}.effect is unsupported")
        provider = program.get("provider")
        if not isinstance(provider, str) or not provider.startswith("native."):
            errors.append(f"{prefix}.provider must identify an owning native provider")
        elif effect != "read":
            provider_names.add(provider)

    if len(by_id) != EXPECTED_COUNT:
        errors.append("catalogue must contain 563 unique, well-formed program IDs")

    if readiness.get("schema_id") != "duck.native-utility-readiness.v1":
        errors.append("unsupported native utility readiness schema")
    if readiness.get("version") != 1:
        errors.append("readiness schema version must be 1")
    if readiness.get("source_catalog") != "catalogs/duck-system-programs-563.v1.json":
        errors.append("readiness source_catalog must point to the canonical 563-program catalogue")
    if not isinstance(readiness.get("execution_rule"), str) or len(readiness["execution_rule"]) < 40:
        errors.append("execution_rule must explicitly distinguish admission from execution")

    families = readiness.get("backend_families")
    if not isinstance(families, list) or not families:
        errors.append("backend_families must be a non-empty array")
        families = []

    provider_owners: dict[str, str] = {}
    family_by_id: dict[str, dict[str, Any]] = {}
    for index, family in enumerate(families):
        prefix = f"backend_families[{index}]"
        if not isinstance(family, dict):
            errors.append(f"{prefix} must be an object")
            continue
        family_id = family.get("id")
        if not isinstance(family_id, str) or not family_id:
            errors.append(f"{prefix}.id must be non-empty")
            continue
        if family_id in family_by_id:
            errors.append(f"duplicate backend family: {family_id}")
        family_by_id[family_id] = family
        status = family.get("status")
        if status not in {
            "blocked", "native-implementation-in-progress", "native-implemented",
            "tested", "integrated", "release-verified"
        }:
            errors.append(f"{prefix}.status is unsupported")
        providers = family.get("providers")
        if not isinstance(providers, list) or not providers:
            errors.append(f"{prefix}.providers must be a non-empty array")
            continue
        for provider in providers:
            if not isinstance(provider, str) or not provider.startswith("native."):
                errors.append(f"{prefix}.providers contains an invalid provider")
                continue
            if provider in provider_owners:
                errors.append(f"provider {provider} is assigned to more than one backend family")
            provider_owners[provider] = family_id
        for field in ("missing_gates", "required_test_layers"):
            values = family.get(field)
            if not isinstance(values, list) or any(not isinstance(item, str) or not item.strip() for item in values):
                errors.append(f"{prefix}.{field} must be an array of non-empty strings")
        if status == "blocked":
            if family.get("entrypoint") is not None or family.get("binary_target") is not None:
                errors.append(f"{prefix} cannot advertise an entrypoint or binary target while blocked")
            if not family.get("missing_gates"):
                errors.append(f"{prefix} must explain why it is blocked")
        if status in {"native-implemented", "tested", "integrated", "release-verified"}:
            if not isinstance(family.get("entrypoint"), str) or not family["entrypoint"].strip():
                errors.append(f"{prefix} must identify a native entrypoint")
            if not isinstance(family.get("binary_target"), str) or not family["binary_target"].strip():
                errors.append(f"{prefix} must identify a compiled binary target")
            if status != "release-verified" and not family.get("missing_gates"):
                errors.append(f"{prefix} must list remaining release gates")

    unmapped = provider_names - set(provider_owners)
    unused = set(provider_owners) - provider_names
    if unmapped:
        errors.append(f"effectful catalogue providers without a backend owner: {sorted(unmapped)}")
    if unused:
        errors.append(f"backend providers without effectful catalogue entries: {sorted(unused)}")

    ready_ids = readiness.get("ready_program_ids")
    if not isinstance(ready_ids, list) or len(ready_ids) != len(set(ready_ids)):
        errors.append("ready_program_ids must be a unique array")
        ready_ids = []
    for program_id in ready_ids:
        if program_id not in by_id:
            errors.append(f"ready_program_ids references unknown program: {program_id}")
        elif by_id[program_id].get("effect") == "read":
            errors.append(f"read-only program {program_id} cannot be included in the privileged/effectful ready gate")

    evidence_records = readiness.get("native_evidence")
    if not isinstance(evidence_records, list):
        errors.append("native_evidence must be an array")
        evidence_records = []
    evidence_by_id: dict[str, dict[str, Any]] = {}
    for index, evidence in enumerate(evidence_records):
        prefix = f"native_evidence[{index}]"
        if not isinstance(evidence, dict):
            errors.append(f"{prefix} must be an object")
            continue
        program_id = evidence.get("program_id")
        if not isinstance(program_id, str) or program_id in evidence_by_id:
            errors.append(f"{prefix}.program_id must be unique text")
            continue
        evidence_by_id[program_id] = evidence
        if program_id not in by_id:
            errors.append(f"{prefix} references unknown program {program_id}")
            continue
        if by_id[program_id].get("effect") == "read":
            errors.append(f"{prefix} cannot claim privileged/effectful readiness for a read-only entry")
        if evidence.get("status") != "release-verified":
            errors.append(f"{prefix}.status must be release-verified before a utility is ready")
        for field in ("source_files", "test_files"):
            values = evidence.get(field)
            if not isinstance(values, list) or not values:
                errors.append(f"{prefix}.{field} must identify real files")
                continue
            for value in values:
                if _safe_repo_file(root, value) is None:
                    errors.append(f"{prefix}.{field} references a missing or unsafe repository file: {value}")
        for field in ("build_file", "workflow_file"):
            value = evidence.get(field)
            if _safe_repo_file(root, value) is None:
                errors.append(f"{prefix}.{field} references a missing or unsafe repository file: {value}")
        target = evidence.get("binary_target")
        build_file = _safe_repo_file(root, evidence.get("build_file", ""))
        if isinstance(target, str) and target and build_file is not None:
            try:
                build_text = build_file.read_text(encoding="utf-8")
                if target not in build_text:
                    errors.append(f"{prefix}.binary_target is not declared in {evidence['build_file']}")
            except OSError:
                errors.append(f"{prefix}.build_file cannot be read")
        elif not isinstance(target, str) or not target.strip():
            errors.append(f"{prefix}.binary_target must be non-empty")

    for program_id in ready_ids:
        if program_id not in evidence_by_id:
            errors.append(f"ready program {program_id} has no native evidence record")
    for program_id in evidence_by_id:
        if program_id not in ready_ids:
            errors.append(f"evidence record {program_id} is not present in ready_program_ids")

    for family_id, family in family_by_id.items():
        if family.get("status") == "release-verified":
            family_program_ids = {
                program["id"] for program in programs
                if program.get("provider") in family.get("providers", [])
                and program.get("effect") != "read"
            }
            family_ready_ids = set(ready_ids) & family_program_ids
            missing = sorted(program_id for program_id in family_ready_ids if program_id not in evidence_by_id)
            if missing:
                errors.append(f"backend family {family_id} lacks per-utility evidence: {missing}")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="also validate fail-closed regression cases")
    args = parser.parse_args()

    try:
        catalog = _read_json(CATALOG)
        readiness = _read_json(READINESS)
    except (OSError, json.JSONDecodeError) as error:
        print(f"privileged utility readiness: cannot load input: {error}", file=sys.stderr)
        return 2

    errors = validate(catalog, readiness)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    programs = catalog["programs"]
    effectful = sum(program["effect"] != "read" for program in programs)
    ready = len(readiness["ready_program_ids"])
    print(
        f"Duck native utility readiness: {len(programs)} catalogue entries; "
        f"{effectful} effectful operations; {ready} release-verified binaries."
    )
    if args.self_test:
        import copy

        invalid_catalog = copy.deepcopy(catalog)
        invalid_catalog["programs"][1]["id"] = invalid_catalog["programs"][0]["id"]
        duplicate_errors = validate(invalid_catalog, readiness)
        if not any("duplicate program ID" in error for error in duplicate_errors):
            print("SELF-TEST FAILED: duplicate IDs were not rejected", file=sys.stderr)
            return 1

        invalid_readiness = copy.deepcopy(readiness)
        invalid_readiness["ready_program_ids"] = ["DKSYS-0028"]
        readiness_errors = validate(catalog, invalid_readiness)
        if not any("no native evidence record" in error for error in readiness_errors):
            print("SELF-TEST FAILED: a binary without native evidence was accepted", file=sys.stderr)
            return 1

        invalid_readiness = copy.deepcopy(readiness)
        invalid_readiness["backend_families"][0]["status"] = "release-verified"
        invalid_readiness["backend_families"][0]["entrypoint"] = "kernel/imaginary_entry"
        invalid_readiness["backend_families"][0]["binary_target"] = "imaginary-tool"
        invalid_readiness["ready_program_ids"] = ["DKSYS-0028"]
        readiness_errors = validate(catalog, invalid_readiness)
        if not any("no native evidence record" in error for error in readiness_errors):
            print("SELF-TEST FAILED: backend declaration bypassed per-utility evidence", file=sys.stderr)
            return 1

        print("Duck native utility readiness self-tests: passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
