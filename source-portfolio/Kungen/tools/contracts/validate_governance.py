#!/usr/bin/env python3
"""Validate Kungen's governance register against its JSON schema and Markdown metadata."""

from __future__ import annotations

import json
import sys
from pathlib import Path, PurePosixPath
from typing import Any

import yaml
from jsonschema import Draft202012Validator, FormatChecker


ROOT = Path(__file__).resolve().parents[2]
REGISTER_PATH = ROOT / "data/governance/readiness.json"
SCHEMA_PATH = ROOT / "data/schemas/readiness.schema.json"


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def read_frontmatter(path: Path) -> dict[str, Any]:
    try:
        content = path.read_text(encoding="utf-8")
    except OSError as exc:
        raise ValueError(f"Cannot read {path.relative_to(ROOT)}: {exc}") from exc

    if not content.startswith("---\n"):
        raise ValueError(f"{path.relative_to(ROOT)} is missing YAML frontmatter")

    try:
        _, frontmatter, _body = content.split("---", 2)
        metadata = yaml.safe_load(frontmatter)
    except (ValueError, yaml.YAMLError) as exc:
        raise ValueError(f"Invalid YAML frontmatter in {path.relative_to(ROOT)}: {exc}") from exc

    if not isinstance(metadata, dict):
        raise ValueError(f"Frontmatter in {path.relative_to(ROOT)} must be a mapping")
    return metadata


def validate_register(root: Path = ROOT) -> list[str]:
    """Validate schema, unique IDs/paths and every document's frontmatter."""
    register_path = root / "data/governance/readiness.json"
    schema_path = root / "data/schemas/readiness.schema.json"
    try:
        schema = read_json(schema_path)
        register = read_json(register_path)
    except ValueError as exc:
        return [str(exc)]

    errors: list[str] = []
    contract = Draft202012Validator(schema, format_checker=FormatChecker())
    for error in sorted(contract.iter_errors(register), key=lambda item: list(item.path)):
        location = ".".join(str(part) for part in error.path) or "<root>"
        errors.append(f"{location}: {error.message}")
    if errors:
        return errors

    seen_ids: set[str] = set()
    seen_paths: set[str] = set()
    for item in register["documents"]:
        doc_id = item["id"]
        relative_path = item["path"]
        if doc_id in seen_ids:
            errors.append(f"duplicate document id: {doc_id}")
            continue
        if relative_path in seen_paths:
            errors.append(f"duplicate document path: {relative_path}")
            continue
        seen_ids.add(doc_id)
        seen_paths.add(relative_path)

        path = root / relative_path
        if not path.is_file():
            errors.append(f"registered document does not exist: {relative_path}")
            continue
        try:
            metadata = read_frontmatter(path)
        except ValueError as exc:
            errors.append(str(exc))
            continue

        for field in ("id", "status"):
            if metadata.get(field) != item[field]:
                errors.append(
                    f"{relative_path}: frontmatter {field!r} "
                    "does not match readiness register"
                )
        if not metadata.get("title") or not metadata.get("version"):
            errors.append(f"{relative_path}: title and version are required")
    return errors


def main() -> int:
    errors = validate_register()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    register = read_json(REGISTER_PATH)
    print(
        f"OK: schema valid; {len(register['documents'])} registered documents "
        "exist and their IDs/statuses match frontmatter."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
