#!/usr/bin/env python3
"""Validate structural integrity of the K3 claim dependency graph.

This checks identifiers and dependency edges only. It does not check proofs,
mathematical truth, independence, or whether a cited source establishes a claim.
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import deque
from pathlib import Path
from typing import Any


def validate_claim_graph(document: Any) -> tuple[list[str], int, int]:
    errors: list[str] = []
    if not isinstance(document, dict):
        return ["registry root must be an object"], 0, 0
    claims = document.get("claims")
    if not isinstance(claims, list):
        return ["claims must be an array"], 0, 0

    by_id: dict[str, dict[str, Any]] = {}
    for index, claim in enumerate(claims):
        if not isinstance(claim, dict):
            errors.append(f"claims[{index}] must be an object")
            continue
        claim_id = claim.get("id")
        if not isinstance(claim_id, str) or not claim_id:
            errors.append(f"claims[{index}].id must be a non-empty string")
            continue
        if claim_id in by_id:
            errors.append(f"duplicate claim id: {claim_id}")
            continue
        by_id[claim_id] = claim

    edge_count = 0
    indegree = {claim_id: 0 for claim_id in by_id}
    dependants: dict[str, list[str]] = {claim_id: [] for claim_id in by_id}

    for claim_id, claim in by_id.items():
        dependencies = claim.get("dependencies")
        if not isinstance(dependencies, list):
            errors.append(f"{claim_id}.dependencies must be an array")
            continue
        seen: set[str] = set()
        for dependency in dependencies:
            if not isinstance(dependency, str) or not dependency:
                errors.append(f"{claim_id} has a non-string or empty dependency id")
                continue
            if dependency in seen:
                errors.append(f"{claim_id} repeats dependency {dependency}")
                continue
            seen.add(dependency)
            if dependency == claim_id:
                errors.append(f"{claim_id} depends on itself")
                continue
            if dependency not in by_id:
                errors.append(f"{claim_id} references unknown claim {dependency}")
                continue
            edge_count += 1
            indegree[claim_id] += 1
            dependants[dependency].append(claim_id)

    ready = deque(claim_id for claim_id, degree in indegree.items() if degree == 0)
    visited = 0
    while ready:
        dependency = ready.popleft()
        visited += 1
        for dependant in dependants[dependency]:
            indegree[dependant] -= 1
            if indegree[dependant] == 0:
                ready.append(dependant)

    if visited != len(by_id):
        cyclic = sorted(claim_id for claim_id, degree in indegree.items() if degree > 0)
        errors.append("dependency cycle detected among: " + ", ".join(cyclic))

    return errors, len(by_id), edge_count


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--registry",
        type=Path,
        default=Path("docs/K3_CLAIM_REGISTRY.json"),
        help="path to the K3 claim registry JSON",
    )
    args = parser.parse_args()
    try:
        document = json.loads(args.registry.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        print(f"claim graph: cannot read registry: {error}", file=sys.stderr)
        return 2

    errors, claim_count, edge_count = validate_claim_graph(document)
    if errors:
        for error in errors:
            print(f"claim graph: {error}", file=sys.stderr)
        return 2
    print(
        f"K3 claim graph: {claim_count} claims, {edge_count} dependency edges; "
        "no dangling references, self-dependencies or cycles"
    )
    print("Note: graph integrity is not mathematical proof verification.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
