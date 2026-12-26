#!/usr/bin/env python3
"""Validate Duck language ownership against the Polyglot ABI and Reaper policy."""
from __future__ import annotations
import argparse
import json
import sys
from pathlib import Path
from typing import Any

SCHEMA = "vhs.duck-language-surfaces.v2"
TABLE_LANGUAGES = {
    "c11", "cpp17", "rust", "reaper", "pytyliki", "x86_64-asm",
    "python", "csharp", "typescript", "qml", "lua", "zig", "odin",
    "dart", "glsl",
}
EXPERIMENTAL_ABI_IDS = {"ada", "spark"}
EXPECTED_GROUP_COUNTS = {"os_platform": 19, "mora_graphics_desktop": 25}

def audit(root: Path) -> tuple[list[str], dict[str, int]]:
    errors: list[str] = []
    matrix = json.loads((root / "language-surfaces.v2.json").read_text(encoding="utf-8"))
    profile = json.loads((root / "profile.v1.json").read_text(encoding="utf-8"))
    c_source = (root / "src" / "vhs_polyglot_v2.c").read_text(encoding="utf-8")
    c_header = (root / "include" / "vhs_polyglot_v2.h").read_text(encoding="utf-8")
    policy = (root.parent / "policy" / "specs" / "runtime" / "language_stack_v2.rpr").read_text(encoding="utf-8")

    if matrix.get("schema") != SCHEMA:
        errors.append(f"schema must be {SCHEMA}")
    language_items = matrix.get("languages", [])
    language_ids = [x.get("id") for x in language_items if isinstance(x, dict)]
    if len(language_ids) != len(set(language_ids)) or set(language_ids) != TABLE_LANGUAGES:
        errors.append("the matrix must declare the 15 requested table language IDs exactly once")
    extras = matrix.get("experimental_identifiers", [])
    extra_ids = {x.get("id") for x in extras if isinstance(x, dict)}
    if extra_ids != EXPERIMENTAL_ABI_IDS:
        errors.append("experimental identifiers must preserve Ada and SPARK separately from the 44 table rows")

    groups = matrix.get("groups", [])
    group_ids = [x.get("id") for x in groups if isinstance(x, dict)]
    if len(group_ids) != len(set(group_ids)) or set(group_ids) != set(EXPECTED_GROUP_COUNTS):
        errors.append("the two matrix groups must be os_platform and mora_graphics_desktop exactly once")
    surfaces: set[str] = set()
    counts: dict[str, int] = {}
    for group in groups:
        if not isinstance(group, dict):
            errors.append("each matrix group must be an object")
            continue
        group_id = group.get("id")
        rows = group.get("surfaces", [])
        if not isinstance(rows, list):
            errors.append(f"{group_id}: surfaces must be an array")
            continue
        counts[str(group_id)] = len(rows)
        if group.get("surface_count") != len(rows) or len(rows) != EXPECTED_GROUP_COUNTS.get(group_id):
            errors.append(f"{group_id}: declared/actual row count mismatch")
        for row in rows:
            if not isinstance(row, dict):
                errors.append(f"{group_id}: every surface must be an object")
                continue
            sid = row.get("id")
            if not isinstance(sid, str) or not sid or sid in surfaces:
                errors.append(f"{group_id}: surface ID missing or duplicated: {sid!r}")
            else:
                surfaces.add(sid)
            primary, additional = row.get("primary_languages"), row.get("additional_languages")
            if not isinstance(primary, list) or not primary:
                errors.append(f"{sid}: primary_languages must be non-empty")
                primary = []
            if not isinstance(additional, list):
                errors.append(f"{sid}: additional_languages must be an array")
                additional = []
            if len(primary) != len(set(primary)) or len(additional) != len(set(additional)):
                errors.append(f"{sid}: duplicate language in language list")
            if set(primary) & set(additional):
                errors.append(f"{sid}: primary and additional languages overlap")
            for lang in primary + additional:
                if lang not in TABLE_LANGUAGES:
                    errors.append(f"{sid}: unknown table language {lang!r}")
            for field in ("name", "execution_boundary", "qualification_gate"):
                if not isinstance(row.get(field), str) or not row[field]:
                    errors.append(f"{sid}: {field} is required")

    expected_abi_ids = TABLE_LANGUAGES | EXPERIMENTAL_ABI_IDS
    v2 = profile.get("abi_versions", {}).get("v2", {})
    if set(v2.get("supported_languages", [])) != expected_abi_ids:
        errors.append("profile ABI language IDs must match the 15 table IDs plus Ada/SPARK")
    if not expected_abi_ids.issubset(set(profile.get("language_ownership", {}))):
        errors.append("profile language ownership is incomplete")
    if profile.get("authority", {}).get("language_identity_grants_privilege") is not False:
        errors.append("language identity must never grant privilege")
    for language in expected_abi_ids:
        if f'"{language}"' not in c_source:
            errors.append(f"C ABI identifier registry is missing {language}")
        if f'language == "{language}"' not in policy:
            errors.append(f"Reaper language routing is missing {language}")
    if "vhs_polyglot_v2_language_supported" not in c_source or "vhs_polyglot_v2_language_supported" not in c_header:
        errors.append("public C language membership probe is missing")
    if len(surfaces) != 44:
        errors.append("the matrix must contain 44 unique subsystem rows")
    if "never grants kernel privilege" not in matrix.get("semantics", {}).get("privilege", ""):
        errors.append("matrix must explicitly forbid language-derived kernel privilege")
    counts.update({"languages":len(language_ids),"abi_ids":len(expected_abi_ids),"surfaces":len(surfaces)})
    return errors, counts

def self_test() -> None:
    assert len(TABLE_LANGUAGES) == 15
    assert len(EXPERIMENTAL_ABI_IDS) == 2
    assert sum(EXPECTED_GROUP_COUNTS.values()) == 44
    assert "glsl" in TABLE_LANGUAGES and "spark" in EXPERIMENTAL_ABI_IDS
    print("self-test: PASS (15 table languages, 2 experimental ABI IDs, 44 subsystem rows)")

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    try:
        errors, counts = audit(Path(__file__).resolve().parent)
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot read matrix inputs: {exc}", file=sys.stderr)
        return 1
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("DUCK_LANGUAGE_SURFACES_V2: PASS | "
          f"{counts['surfaces']} surfaces | {counts['languages']} table languages | "
          f"{counts['abi_ids']} ABI identifiers | os_platform={counts['os_platform']} | "
          f"mora_graphics_desktop={counts['mora_graphics_desktop']}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
