#!/usr/bin/env python3
"""Validate Duck's 45-tool Pytyliki source catalogue without executing tools."""
from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

try:
    import jsonschema
except ImportError as exc:  # pragma: no cover - exercised in CI bootstrap
    raise SystemExit("missing dependency: install jsonschema==4.23.0") from exc

EXPECTED_MODULES = {
    "system_observability": 15,
    "system_storage_runtime": 15,
    "system_events_security": 15,
}
FUNCTION_RE = re.compile(r"^fn\s+([a-z][a-z0-9_]*)\s*\(", re.MULTILINE)


def fail(message: str) -> None:
    raise ValueError(message)


def validate(root: Path) -> dict:
    catalog_path = root / "catalogs/duck-native-system-tools.v1.json"
    schema_path = root / "schemas/duck-native-system-tools.v1.schema.json"
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    schema = json.loads(schema_path.read_text(encoding="utf-8"))
    jsonschema.Draft202012Validator.check_schema(schema)
    errors = sorted(
        jsonschema.Draft202012Validator(schema).iter_errors(catalog),
        key=lambda error: list(error.absolute_path),
    )
    if errors:
        fail("schema validation failed: " + "; ".join(error.message for error in errors))

    tools = catalog["tools"]
    ids = [tool["id"] for tool in tools]
    if len(ids) != len(set(ids)):
        fail("duplicate tool id")
    source_root = root / "_pytyliki_source"
    revision = subprocess.run(
        ["git", "-C", str(source_root), "rev-parse", "HEAD"],
        check=True, capture_output=True, text=True,
    ).stdout.strip()
    if revision != catalog["source"]["commit"]:
        fail("checked-out Pytyliki revision does not match catalogue source.commit")

    expected_paths = {
        f"examples/function-first/duck_syskit/{module}.ptl": count
        for module, count in EXPECTED_MODULES.items()
    }
    declared = {item["path"]: item["function_count"] for item in catalog["source"]["modules"]}
    if declared != expected_paths:
        fail("source module set or per-module function count changed")

    discovered: dict[str, set[str]] = {}
    source_contents: dict[str, str] = {}
    for relative_path, expected_count in expected_paths.items():
        source_path = root / "_pytyliki_source" / relative_path
        if not source_path.is_file():
            fail(f"missing upstream Pytyliki source file: {relative_path}")
        source = source_path.read_text(encoding="utf-8")
        source_contents[relative_path] = source
        functions = set(FUNCTION_RE.findall(source))
        if len(functions) != expected_count:
            fail(f"{relative_path}: expected {expected_count} functions, found {len(functions)}")
        discovered[relative_path] = functions

    for tool in tools:
        relative_path = tool["source_file"]
        if tool["source_function"] not in discovered[relative_path]:
            fail(f"{tool['id']}: source function not found in {relative_path}")
        function_pattern = (
            r"fn\\s+" + re.escape(tool["source_function"]) +
            r"\\s*\\([^)]*\\)\\s*->\\s*result_usize\\s*effects\\(([^)]*)\\)\\s*\\{(.*?)\\}"
        )
        match = re.search(function_pattern, source_contents[relative_path], re.DOTALL)
        if match is None:
            fail(f"{tool['id']}: source function signature could not be inspected")
        effects = {item.strip() for item in match.group(1).split(",")}
        body = match.group(2)
        if tool["declared_effect"] not in effects:
            fail(f"{tool['id']}: declared effect is missing from Pytyliki source")
        if f"return {tool['provider_intrinsic']}(" not in body:
            fail(f"{tool['id']}: provider intrinsic differs from Pytyliki source")
        if f'"{tool["id"]}"' not in body:
            fail(f"{tool['id']}: provider tool id differs from Pytyliki source")
        if tool["destructive_effects"] or tool["capabilities_are_granted_by_source"]:
            fail(f"{tool['id']}: unsafe source authority declaration")
    print("duck-syskit-catalog:PASS tools=45 modules=3 functions_per_module=15")
    return catalog


def main() -> int:
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd()
    try:
        validate(root)
    except (OSError, json.JSONDecodeError, ValueError, KeyError) as exc:
        print(f"duck-syskit-catalog:FAIL {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
