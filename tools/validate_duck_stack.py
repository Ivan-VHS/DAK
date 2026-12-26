#!/usr/bin/env python3
"""Validate Duck target-stack coverage, dependencies and evidence paths."""
from __future__ import annotations
import argparse
import copy
import json
import sys
from collections import Counter
from pathlib import Path, PurePosixPath
from typing import Any

SCHEMA = "ivan-vhs.duck-target-stack.v1"
EXPECTED = {"system_stack": 19, "gui_stack": 25}
STATUSES = {"stage1_partial", "native_host_partial", "contract_only", "host_surface", "planned"}
REQUIRED = {
    "id", "name", "primary_languages", "additional_languages", "maturity",
    "source_evidence", "verification_evidence", "planning_evidence",
    "execution_boundary", "limitations", "next_gate", "depends_on",
}


class ProfileError(ValueError):
    pass


def evidence_file(root: Path, raw: Any) -> Path:
    if not isinstance(raw, str) or not raw.strip():
        raise ProfileError("evidence path must be a non-empty string")
    rel = PurePosixPath(raw)
    if rel.is_absolute() or ".." in rel.parts or not rel.parts:
        raise ProfileError(f"unsafe path: {raw!r}")
    base = root.resolve()
    candidate = (base / Path(*rel.parts)).resolve()
    try:
        candidate.relative_to(base)
    except ValueError as exc:
        raise ProfileError(f"path escapes repository: {raw!r}") from exc
    if not candidate.is_file():
        raise ProfileError(f"evidence file does not exist: {raw}")
    return candidate


def validate(profile: Any, root: Path) -> tuple[list[str], dict[str, Any]]:
    errors: list[str] = []
    if not isinstance(profile, dict):
        return ["profile must be an object"], {}
    if profile.get("schema") != SCHEMA or profile.get("version") != 1:
        errors.append("unsupported schema or version")
    if profile.get("project") != "Duck" or profile.get("repository") != "Ivan-VHS/DAK":
        errors.append("project/repository identity mismatch")
    scope = profile.get("target_scope")
    if not isinstance(scope, dict) or scope.get("primary_architecture") != "x86_64":
        errors.append("primary target must be x86_64")

    ids: dict[str, str] = {}
    records: list[dict[str, Any]] = []
    counts: dict[str, int] = {}
    maturity: Counter[str] = Counter()
    languages: Counter[str] = Counter()
    evidence_count = 0

    for section, wanted in EXPECTED.items():
        entries = profile.get(section)
        if not isinstance(entries, list):
            errors.append(f"{section} must be an array")
            continue
        counts[section] = len(entries)
        if len(entries) != wanted:
            errors.append(f"{section} requires {wanted} entries, found {len(entries)}")
        for index, item in enumerate(entries):
            label = f"{section}[{index}]"
            if not isinstance(item, dict):
                errors.append(f"{label} must be an object")
                continue
            absent = REQUIRED - set(item)
            if absent:
                errors.append(f"{label} missing fields: {sorted(absent)}")
                continue
            cid = item.get("id")
            if not isinstance(cid, str) or not cid.strip():
                errors.append(f"{label}.id must be non-empty")
            elif cid in ids:
                errors.append(f"duplicate component id: {cid}")
            else:
                ids[cid] = section
            records.append(item)
            if not isinstance(item.get("name"), str) or not item["name"].strip():
                errors.append(f"{label}.name must be non-empty")
            for field in ("primary_languages", "additional_languages"):
                values = item.get(field)
                if not isinstance(values, list) or not values:
                    errors.append(f"{label}.{field} must be a non-empty array")
                elif any(not isinstance(v, str) or not v.strip() for v in values):
                    errors.append(f"{label}.{field} has invalid language")
                elif len(values) != len(set(values)):
                    errors.append(f"{label}.{field} has duplicate language")
                else:
                    languages.update(values)
            state = item.get("maturity")
            if state not in STATUSES:
                errors.append(f"{label}.maturity is invalid")
            else:
                maturity[state] += 1
            for field in ("source_evidence", "verification_evidence", "planning_evidence", "limitations", "depends_on"):
                value = item.get(field)
                if not isinstance(value, list):
                    errors.append(f"{label}.{field} must be an array")
            for field in ("execution_boundary", "next_gate"):
                if not isinstance(item.get(field), str) or not item[field].strip():
                    errors.append(f"{label}.{field} must be non-empty")
            source = item.get("source_evidence", [])
            tests = item.get("verification_evidence", [])
            plans = item.get("planning_evidence", [])
            if state == "planned":
                if source or tests:
                    errors.append(f"{label}: planned component must not claim implementation/test evidence")
                if not plans:
                    errors.append(f"{label}: planned component needs planning_evidence")
            elif state in STATUSES:
                if not source:
                    errors.append(f"{label}: {state} requires source_evidence")
                if not tests:
                    errors.append(f"{label}: {state} requires verification_evidence")
            for field in ("source_evidence", "verification_evidence", "planning_evidence"):
                for raw in item.get(field, []) if isinstance(item.get(field), list) else []:
                    try:
                        evidence_file(root, raw)
                        evidence_count += 1
                    except ProfileError as exc:
                        errors.append(f"{label}.{field}: {exc}")

    for item in records:
        for dep in item.get("depends_on", []):
            if dep not in ids:
                errors.append(f"{item.get('id')}: unknown dependency {dep!r}")

    graph = {x["id"]: x.get("depends_on", []) for x in records if isinstance(x.get("id"), str)}
    visiting: set[str] = set()
    visited: set[str] = set()
    def visit(node: str) -> None:
        if node in visiting:
            errors.append(f"dependency cycle at {node}")
            return
        if node in visited or node not in graph:
            return
        visiting.add(node)
        for child in graph[node]:
            if child in graph:
                visit(child)
        visiting.remove(node)
        visited.add(node)
    for node in graph:
        visit(node)

    return errors, {
        "system": counts.get("system_stack", 0),
        "gui": counts.get("gui_stack", 0),
        "total": sum(counts.values()),
        "evidence_paths": evidence_count,
        "maturity": dict(sorted(maturity.items())),
        "languages": dict(sorted(languages.items())),
    }


def load(path: Path) -> Any:
    with path.open("r", encoding="utf-8") as stream:
        return json.load(stream)


def self_test(profile: dict[str, Any], root: Path) -> None:
    errors, _ = validate(profile, root)
    if errors:
        raise AssertionError("baseline profile failed: " + "; ".join(errors[:4]))
    cases = []
    bad = copy.deepcopy(profile); bad["system_stack"].pop(); cases.append(("missing row", bad))
    bad = copy.deepcopy(profile); bad["gui_stack"][0]["id"] = bad["system_stack"][0]["id"]; cases.append(("duplicate id", bad))
    bad = copy.deepcopy(profile); bad["system_stack"][0]["maturity"] = "universal"; cases.append(("unknown status", bad))
    bad = copy.deepcopy(profile); bad["system_stack"][0]["source_evidence"] = ["../escape.c"]; cases.append(("path traversal", bad))
    bad = copy.deepcopy(profile); bad["system_stack"][0]["source_evidence"] = ["does/not/exist.c"]; cases.append(("missing file", bad))
    bad = copy.deepcopy(profile); bad["system_stack"][0]["verification_evidence"] = []; cases.append(("missing test evidence", bad))
    bad = copy.deepcopy(profile); bad["system_stack"][0]["depends_on"] = [bad["system_stack"][1]["id"]]; bad["system_stack"][1]["depends_on"] = [bad["system_stack"][0]["id"]]; cases.append(("dependency cycle", bad))
    bad = copy.deepcopy(profile); bad["gui_stack"][0]["primary_languages"] = []; cases.append(("missing language", bad))
    for name, candidate in cases:
        found, _ = validate(candidate, root)
        if not found:
            raise AssertionError(f"negative test accepted {name}")
    print(f"self-test: PASS ({len(cases)} negative cases)")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--profile", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    path = args.profile or root / ".architecture" / "duck-target-stack.v1.json"
    try:
        profile = load(path)
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot load {path}: {exc}", file=sys.stderr)
        return 2
    errors, summary = validate(profile, root)
    if errors:
        for issue in errors:
            print(f"ERROR: {issue}", file=sys.stderr)
        return 1
    if args.self_test:
        try:
            self_test(profile, root)
        except AssertionError as exc:
            print(f"ERROR: {exc}", file=sys.stderr)
            return 1
    print("DUCK TARGET STACK PASS")
    print(f"system={summary['system']} GUI={summary['gui']} total={summary['total']}")
    print(f"repository-local evidence paths checked={summary['evidence_paths']}")
    print("maturity: " + ", ".join(f"{k}={v}" for k, v in summary["maturity"].items()))
    print("languages: " + ", ".join(f"{k}={v}" for k, v in summary["languages"].items()))
    print("This validates source/evidence integrity, not a kernel boot or physical hardware.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
