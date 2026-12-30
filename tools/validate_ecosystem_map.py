#!/usr/bin/env python3
"""Validate the Duck ecosystem map against the pinned source-federation registry."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MAP_PATH = Path("federation/ecosystem-map.v1.json")
FEDERATION_PATH = Path("federation/repositories.v4.json")
EXPECTED_SCHEMA = "duck.ecosystem-map.v1"


def load_object(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot load {path}: {error}") from error
    if not isinstance(value, dict):
        raise ValueError(f"{path} must contain a JSON object")
    return value


def validate_data(ecosystem: dict[str, Any], federation: dict[str, Any]) -> list[str]:
    """Return all contract violations; an empty list means the map is consistent."""
    errors: list[str] = []

    if ecosystem.get("schema") != EXPECTED_SCHEMA:
        errors.append(f"schema must be {EXPECTED_SCHEMA!r}")
    if ecosystem.get("version") != 1:
        errors.append("version must be 1")

    system = ecosystem.get("system")
    if not isinstance(system, dict):
        errors.append("system must be an object")
    else:
        if system.get("product_name") != "Duck":
            errors.append("system.product_name must be 'Duck'")
        if system.get("repository") != "Ivan-VHS/DAK":
            errors.append("system.repository must be 'Ivan-VHS/DAK'")

    repos = ecosystem.get("repositories")
    if not isinstance(repos, list):
        errors.append("repositories must be an array")
        repos = []

    by_id: dict[str, dict[str, Any]] = {}
    seen_names: set[str] = set()
    for index, item in enumerate(repos):
        if not isinstance(item, dict):
            errors.append(f"repositories[{index}] must be an object")
            continue
        repo_id = item.get("id")
        full_name = item.get("repository")
        if not isinstance(repo_id, str) or not repo_id:
            errors.append(f"repositories[{index}].id must be a non-empty string")
            continue
        if repo_id in by_id:
            errors.append(f"duplicate repository id: {repo_id}")
            continue
        by_id[repo_id] = item
        if not isinstance(full_name, str) or "/" not in full_name:
            errors.append(f"{repo_id}.repository must be owner/name")
        elif full_name in seen_names:
            errors.append(f"duplicate repository name: {full_name}")
        else:
            seen_names.add(full_name)

    groups = ecosystem.get("groups")
    if not isinstance(groups, list):
        errors.append("groups must be an array")
        groups = []

    group_ids: set[str] = set()
    membership: dict[str, str] = {}
    for index, group in enumerate(groups):
        if not isinstance(group, dict):
            errors.append(f"groups[{index}] must be an object")
            continue
        group_id = group.get("id")
        if not isinstance(group_id, str) or not group_id:
            errors.append(f"groups[{index}].id must be a non-empty string")
            continue
        if group_id in group_ids:
            errors.append(f"duplicate group id: {group_id}")
        group_ids.add(group_id)
        members = group.get("members")
        if not isinstance(members, list) or not members:
            errors.append(f"group {group_id} must have a non-empty members array")
            continue
        for member in members:
            if member not in by_id:
                errors.append(f"group {group_id} references unknown repository {member!r}")
                continue
            if member in membership:
                errors.append(
                    f"repository {member} appears in both {membership[member]} and {group_id}"
                )
            membership[member] = group_id
            if by_id[member].get("group") != group_id:
                errors.append(f"repository {member} has inconsistent group assignment")

    for repo_id in by_id:
        if repo_id not in membership:
            errors.append(f"repository {repo_id} is not assigned to a group")

    edges = ecosystem.get("integration_edges")
    if not isinstance(edges, list):
        errors.append("integration_edges must be an array")
        edges = []
    for index, edge in enumerate(edges):
        if not isinstance(edge, dict):
            errors.append(f"integration_edges[{index}] must be an object")
            continue
        for endpoint in ("from", "to"):
            value = edge.get(endpoint)
            if value not in by_id:
                errors.append(f"integration_edges[{index}].{endpoint} references unknown id {value!r}")

    federation_repos = federation.get("repositories")
    if not isinstance(federation_repos, list):
        errors.append("federation registry repositories must be an array")
        federation_repos = []

    federation_by_name: dict[str, dict[str, Any]] = {}
    for item in federation_repos:
        if not isinstance(item, dict):
            errors.append("federation registry contains a non-object repository entry")
            continue
        full_name = item.get("repository")
        if not isinstance(full_name, str):
            errors.append("federation registry entry is missing repository owner/name")
            continue
        if full_name in federation_by_name:
            errors.append(f"duplicate federation repository: {full_name}")
        federation_by_name[full_name] = item

    for full_name, source in federation_by_name.items():
        map_entry = next(
            (item for item in by_id.values() if item.get("repository") == full_name),
            None,
        )
        if map_entry is None:
            errors.append(f"federated repository {full_name} is missing from ecosystem map")
            continue
        if map_entry.get("federation_member") is not True:
            errors.append(f"{full_name} must set federation_member=true")
        if map_entry.get("federation_path") != source.get("path"):
            errors.append(f"{full_name} federation_path does not match the source registry")

    for item in by_id.values():
        full_name = item.get("repository")
        is_member = full_name in federation_by_name
        if item.get("federation_member") is not is_member:
            errors.append(f"{full_name} federation_member does not match federation registry")
        if not is_member and item.get("federation_path") is not None:
            errors.append(f"{full_name} must not declare federation_path outside the source registry")

    return errors


def validate_files(root: Path = ROOT) -> list[str]:
    ecosystem = load_object(root / MAP_PATH)
    federation = load_object(root / FEDERATION_PATH)
    return validate_data(ecosystem, federation)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root")
    args = parser.parse_args()

    try:
        errors = validate_files(args.root.resolve())
    except ValueError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 2

    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        print(f"ecosystem map: {len(errors)} violation(s)", file=sys.stderr)
        return 1

    print("ecosystem map: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
