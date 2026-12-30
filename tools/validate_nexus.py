#!/usr/bin/env python3
"""Validate the Mora Nexus federation manifest without third-party dependencies."""
from __future__ import annotations
import json
import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "ecosystem" / "nexus.v1.json"
SCHEMA = "ivhs.mora-nexus.v1"
MATURITY = {"core", "active", "standalone"}
STATES = {"integrated_adapter", "optional", "read_only", "documented", "host_adapter"}
IDENTIFIER = re.compile(r"^[a-z][a-z0-9-]{0,47}$")
REPOSITORY = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")


def unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def load_manifest(path: Path = MANIFEST) -> dict[str, Any]:
    if not path.is_file():
        raise FileNotFoundError(f"manifest not found: {path}")
    if path.stat().st_size > 256 * 1024:
        raise ValueError("manifest exceeds 256 KiB")
    data = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_object)
    if not isinstance(data, dict):
        raise ValueError("manifest root must be an object")
    return data


def validate(data: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    if data.get("schema") != SCHEMA:
        errors.append(f"schema must be {SCHEMA!r}")
    version = data.get("version")
    if not isinstance(version, str) or not re.fullmatch(r"\d+\.\d+\.\d+", version):
        errors.append("version must use MAJOR.MINOR.PATCH")

    system = data.get("system")
    if not isinstance(system, dict):
        errors.append("system must be an object")
        system = {}
    if system.get("name") != "DAK":
        errors.append("system.name must be DAK")
    if not isinstance(system.get("repository"), str) or not REPOSITORY.fullmatch(system["repository"]):
        errors.append("system.repository must use owner/name")
    for key in ("desktop", "purpose"):
        if not isinstance(system.get(key), str) or not system[key].strip():
            errors.append(f"system.{key} must be non-empty")

    projects = data.get("projects")
    if not isinstance(projects, list) or not projects:
        errors.append("projects must be a non-empty array")
        projects = []
    ids: set[str] = set()
    repositories: set[str] = set()
    cells: set[tuple[int, int]] = set()
    for index, project in enumerate(projects):
        prefix = f"projects[{index}]"
        if not isinstance(project, dict):
            errors.append(f"{prefix} must be an object")
            continue
        pid = project.get("id")
        if not isinstance(pid, str) or not IDENTIFIER.fullmatch(pid):
            errors.append(f"{prefix}.id is invalid")
        elif pid in ids:
            errors.append(f"duplicate project id: {pid}")
        else:
            ids.add(pid)
        for key in ("name", "role", "summary"):
            if not isinstance(project.get(key), str) or not project[key].strip():
                errors.append(f"{prefix}.{key} must be non-empty")
        repo = project.get("repository")
        if not isinstance(repo, str) or not REPOSITORY.fullmatch(repo):
            errors.append(f"{prefix}.repository must use owner/name")
        elif repo in repositories:
            errors.append(f"duplicate repository entry: {repo}")
        else:
            repositories.add(repo)
        maturity = project.get("maturity")
        if not isinstance(maturity, str) or maturity not in MATURITY:
            errors.append(f"{prefix}.maturity is unsupported")
        domains = project.get("domains")
        if not isinstance(domains, list) or not domains or any(
            not isinstance(value, str) or not value.strip() for value in domains
        ):
            errors.append(f"{prefix}.domains must be a non-empty string array")
        layout = project.get("layout")
        if not isinstance(layout, dict):
            errors.append(f"{prefix}.layout must be an object")
            continue
        x, y = layout.get("x"), layout.get("y")
        if type(x) is not int or type(y) is not int or not (0 <= x <= 3 and 0 <= y <= 2):
            errors.append(f"{prefix}.layout coordinates are outside x=0..3, y=0..2")
        elif (x, y) in cells:
            errors.append(f"duplicate graph layout cell: {(x, y)}")
        else:
            cells.add((x, y))

    dak = [item for item in projects if isinstance(item, dict) and item.get("id") == "dak"]
    if len(dak) != 1:
        errors.append("exactly one DAK project node is required")
    elif dak[0].get("repository") != system.get("repository"):
        errors.append("system.repository must match DAK project repository")

    connections = data.get("connections")
    if not isinstance(connections, list):
        errors.append("connections must be an array")
        connections = []
    link_ids: set[str] = set()
    for index, link in enumerate(connections):
        prefix = f"connections[{index}]"
        if not isinstance(link, dict):
            errors.append(f"{prefix} must be an object")
            continue
        lid = link.get("id")
        if not isinstance(lid, str) or not IDENTIFIER.fullmatch(lid):
            errors.append(f"{prefix}.id is invalid")
        elif lid in link_ids:
            errors.append(f"duplicate connection id: {lid}")
        else:
            link_ids.add(lid)
        source, target = link.get("from"), link.get("to")
        if not isinstance(source, str) or source not in ids:
            errors.append(f"{prefix}.from references unknown project: {source!r}")
        if not isinstance(target, str) or target not in ids:
            errors.append(f"{prefix}.to references unknown project: {target!r}")
        if source == target:
            errors.append(f"{prefix} cannot connect a project to itself")
        for key in ("label", "contract", "summary"):
            if not isinstance(link.get(key), str) or not link[key].strip():
                errors.append(f"{prefix}.{key} must be non-empty")
        state = link.get("state")
        if not isinstance(state, str) or state not in STATES:
            errors.append(f"{prefix}.state is unsupported")

    policies = data.get("policies")
    if not isinstance(policies, list) or not policies or any(
        not isinstance(value, str) or not value.strip() for value in policies
    ):
        errors.append("policies must be a non-empty string array")
    return errors


def main() -> int:
    try:
        data = load_manifest()
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"NEXUS manifest error: {error}", file=sys.stderr)
        return 2
    errors = validate(data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print(
        f"Mora Nexus OK: {len(data['projects'])} projects · "
        f"{len(data['connections'])} declared connections · "
        f"{len(data['policies'])} guardrails."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
