#!/usr/bin/env python3
"""Dependency-free audit for versioned module-boundary manifests."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path, PurePosixPath


def _strings(value, where, errors):
    if not isinstance(value, list):
        errors.append(f"{where}: expected an array")
        return []
    result = []
    seen = set()
    for index, item in enumerate(value):
        if not isinstance(item, str) or not item.strip():
            errors.append(f"{where}[{index}]: expected a non-empty string")
        elif item in seen:
            errors.append(f"{where}[{index}]: duplicate value {item!r}")
        else:
            seen.add(item)
            result.append(item)
    return result


def _safe_path(value, where, errors):
    if not isinstance(value, str) or not value.strip():
        errors.append(f"{where}: expected a non-empty relative path")
        return
    path = PurePosixPath(value.replace("\\", "/"))
    if path.is_absolute() or ".." in path.parts or "\x00" in value:
        errors.append(f"{where}: path escapes the repository: {value!r}")


def _check_graph(graph, errors, external):
    state, stack = {}, []

    def visit(node):
        state[node] = 1
        stack.append(node)
        for dependency in graph[node]:
            if dependency not in graph and dependency not in external:
                errors.append(f"{node}: dependency {dependency!r} is not declared")
            elif state.get(dependency, 0) == 0:
                visit(dependency)
            elif state.get(dependency) == 1:
                cycle_start = stack.index(dependency)
                errors.append("dependency cycle: " + " -> ".join(stack[cycle_start:] + [dependency]))
        stack.pop()
        state[node] = 2

    for node in graph:
        if state.get(node, 0) == 0:
            visit(node)


def validate_document(document, expected_repository=None):
    errors = []
    if not isinstance(document, dict):
        return ["manifest: expected a JSON object"]

    repository = document.get("repository")
    if not isinstance(repository, str) or not repository.strip():
        errors.append("repository: expected a non-empty owner/name value")
    elif expected_repository and repository != expected_repository:
        errors.append(f"repository: declares {repository!r}, expected {expected_repository!r}")

    collection = "modules" if isinstance(document.get("modules"), list) else "layers"
    entries = document.get(collection)
    if not isinstance(entries, list):
        direction = document.get("dependency_direction")
        if isinstance(direction, list):
            values = _strings(direction, "dependency_direction", errors)
            if len(values) < 2:
                errors.append("dependency_direction: expected at least two ordered layers")
            return errors
        return errors + ["manifest: expected 'modules', 'layers', or 'dependency_direction'"]

    external = set(_strings(document.get('external_dependencies', []), 'external_dependencies', errors))
    graph, seen_ids, seen_targets = {}, set(), set()
    for index, entry in enumerate(entries):
        where = f"{collection}[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{where}: expected an object")
            continue
        identity = entry.get("id")
        if not isinstance(identity, str) or not identity.strip():
            errors.append(f"{where}.id: expected a non-empty string")
            continue
        if identity in seen_ids:
            errors.append(f"{where}.id: duplicate id {identity!r}")
            continue
        seen_ids.add(identity)

        target = entry.get("target")
        if target is not None:
            if not isinstance(target, str) or not target.strip():
                errors.append(f"{where}.target: expected a non-empty string")
            elif target in seen_targets:
                errors.append(f"{where}.target: duplicate target {target!r}")
            seen_targets.add(target)

        graph[identity] = _strings(entry.get("depends_on", []), f"{where}.depends_on", errors)

        path_fields = ("sources", "tests") if collection == "modules" else ("current_paths",)
        for field in path_fields:
            for path_index, path in enumerate(_strings(entry.get(field, []), f"{where}.{field}", errors)):
                _safe_path(path, f"{where}.{field}[{path_index}]", errors)

        for field in ("source", "test"):
            value = entry.get(field)
            if value is not None:
                if field == "test" and isinstance(value, str):
                    value = value.split(" ", 1)[0]
                _safe_path(value, f"{where}.{field}", errors)

        if collection == "layers":
            owner = entry.get("owner")
            if owner is not None and (not isinstance(owner, str) or not owner.strip()):
                errors.append(f"{where}.owner: expected a non-empty string")

    for duplicate in sorted(external.intersection(graph)):
        errors.append(f'external_dependencies: {duplicate!r} is already a local module')
    _check_graph(graph, errors, external)

    forbidden = document.get("forbidden_edges")
    if forbidden is not None:
        if not isinstance(forbidden, list):
            errors.append("forbidden_edges: expected an array")
        else:
            seen_edges = set()
            for index, edge in enumerate(forbidden):
                if not isinstance(edge, list) or len(edge) != 2 or not all(
                    isinstance(item, str) and item.strip() for item in edge
                ):
                    errors.append(f"forbidden_edges[{index}]: expected two non-empty strings")
                    continue
                pair = tuple(edge)
                if pair in seen_edges:
                    errors.append(f"forbidden_edges[{index}]: duplicate edge {pair!r}")
                seen_edges.add(pair)
                if pair[0] == pair[1]:
                    errors.append(f"forbidden_edges[{index}]: self-edge is invalid")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", default=".architecture/module-boundaries.v1.json")
    parser.add_argument("--repo-root", default=".")
    parser.add_argument("--repository")
    args = parser.parse_args()

    root = Path(args.repo_root).resolve()
    manifest = (root / args.manifest).resolve()
    try:
        manifest.relative_to(root)
    except ValueError:
        print("error: manifest path escapes repository root", file=sys.stderr)
        return 2
    try:
        document = json.loads(manifest.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        print(f"error: cannot read {args.manifest}: {exc}", file=sys.stderr)
        return 2

    errors = validate_document(document, args.repository)
    for error in errors:
        print(f"::error file={args.manifest}::{error}")
    if errors:
        print(f"Module-boundary audit failed: {len(errors)} error(s).")
        return 1
    print(f"Module-boundary audit passed: {args.manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
