#!/usr/bin/env python3
"""Validate Duck's language ownership matrix without implying runtime support."""
from __future__ import annotations

import json
import sys
from pathlib import Path

VALID_STATES = {
    "not_assessed", "specified", "implemented", "tested", "integrated", "release_verified"
}


def validate(path: Path) -> list[str]:
    errors: list[str] = []
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"cannot read JSON: {exc}"]

    if data.get("schema") != "ivan-vhs.duck-language-matrix.v1":
        errors.append("unexpected schema identifier")
    components = data.get("components")
    if not isinstance(components, list):
        return errors + ["components must be an array"]
    if data.get("component_count") != len(components):
        errors.append("component_count does not match components length")
    if len(components) != 44:
        errors.append(f"expected 44 rows from the approved language map, found {len(components)}")

    ids: set[str] = set()
    names: set[tuple[str, str]] = set()
    for index, component in enumerate(components):
        prefix = f"components[{index}]"
        if not isinstance(component, dict):
            errors.append(f"{prefix} must be an object")
            continue
        component_id = component.get("id")
        if not isinstance(component_id, str) or not component_id:
            errors.append(f"{prefix}.id is required")
        elif component_id in ids:
            errors.append(f"duplicate component id: {component_id}")
        else:
            ids.add(component_id)

        name, group = component.get("component"), component.get("group")
        if not isinstance(name, str) or not name:
            errors.append(f"{prefix}.component is required")
        elif isinstance(group, str):
            key = (group, name)
            if key in names:
                errors.append(f"duplicate component name: {group}/{name}")
            names.add(key)

        if not isinstance(component.get("primary_language"), str) or not component["primary_language"]:
            errors.append(f"{prefix}.primary_language is required")
        additional = component.get("additional_languages")
        if not isinstance(additional, list) or any(not isinstance(item, str) or not item for item in additional):
            errors.append(f"{prefix}.additional_languages must be a string array")
        elif component.get("primary_language") in additional:
            errors.append(f"{prefix} repeats its primary language in additional_languages")

        state = component.get("implementation_state")
        if state not in VALID_STATES:
            errors.append(f"{prefix}.implementation_state is unknown: {state!r}")
        targets = component.get("verified_targets")
        if not isinstance(targets, list) or any(not isinstance(item, str) for item in targets):
            errors.append(f"{prefix}.verified_targets must be a string array")
        if state in {"tested", "integrated", "release_verified"} and not targets:
            errors.append(f"{prefix} cannot be {state} without verified_targets")

    if data.get("product") != "Duck":
        errors.append("product identity must be Duck")
    return errors


def main() -> int:
    default_path = Path(__file__).resolve().parents[1] / "duck-language-matrix.v1.json"
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else default_path
    errors = validate(path)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Duck language matrix: 44 components, schema valid; no runtime-support claim made.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
