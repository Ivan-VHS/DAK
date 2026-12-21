#!/usr/bin/env python3
"""Validate the Duck ecosystem ownership map and its cross-repository references."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"{path}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path}: top-level JSON value must be an object")
    return value


def validate_map(data: dict[str, Any], schema: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    validator = Draft202012Validator(schema)
    for error in sorted(validator.iter_errors(data), key=lambda item: list(map(str, item.path))):
        path = ".".join(str(part) for part in error.path) or "$"
        errors.append(f"{path}: {error.message}")

    repositories = data.get("repositories", [])
    if isinstance(repositories, list):
        ids = [item.get("id") for item in repositories if isinstance(item, dict)]
        names = [item.get("repository") for item in repositories if isinstance(item, dict)]
        if len(ids) != len(set(ids)):
            errors.append("repositories: duplicate repository ids")
        if len(names) != len(set(names)):
            errors.append("repositories: duplicate repository names")
        known_ids = set(ids)
        for index, item in enumerate(repositories):
            if not isinstance(item, dict):
                continue
            for peer in item.get("integrates_with", []):
                if peer not in known_ids:
                    errors.append(f"repositories[{index}].integrates_with: unknown peer {peer!r}")

        if len(repositories) != data.get("github", {}).get("repositories_count"):
            errors.append("github.repositories_count does not match repositories array length")

    known_ids = {
        item.get("id")
        for item in repositories
        if isinstance(item, dict)
    } if isinstance(repositories, list) else set()
    edges = data.get("integration_edges", [])
    if isinstance(edges, list):
        for index, edge in enumerate(edges):
            if not isinstance(edge, dict):
                continue
            if edge.get("from") not in known_ids:
                errors.append(f"integration_edges[{index}].from references an unknown repository")
            if edge.get("to") not in known_ids:
                errors.append(f"integration_edges[{index}].to references an unknown repository")

    if data.get("product", {}).get("name") != "Duck":
        errors.append("product.name must remain Duck")
    if data.get("product", {}).get("source_repository") != "Ivan-VHS/DAK":
        errors.append("product source repository must remain Ivan-VHS/DAK")

    return errors


def validate_repository(root: Path) -> list[str]:
    try:
        data = read_json(root / ".architecture" / "duck-ecosystem.v1.json")
        schema = read_json(root / ".architecture" / "duck-ecosystem.v1.schema.json")
    except ValueError as exc:
        return [str(exc)]

    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        return ["schema must use JSON Schema draft 2020-12"]
    return validate_map(data, schema)


def main() -> int:
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd()
    errors = validate_repository(root)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Duck ecosystem map: valid")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
