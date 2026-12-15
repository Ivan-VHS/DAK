#!/usr/bin/env python3
"""Validate the owner-preserving repository mesh and compute its A^4 view.

The tool reads one local JSON registry and invokes one explicitly supplied
local C matrix operator. It does not contact GitHub, scan peer repositories,
load peer code, or grant a path any runtime authority.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from collections import Counter
from pathlib import Path
from typing import Any, Sequence

ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "federation" / "ivan-vhs-ecosystem-mesh.v1.json"
SCHEMA_ID = "ivan-vhs.repository-mesh.v1"
EXPECTED_REPOSITORIES = {
    "dak": "Ivan-VHS/DAK",
    "reaper": "Ivan-VHS/Reaper",
    "pytyliki": "Ivan-VHS/Pytyliki",
    "oplague": "Ivan-VHS/OPlague",
    "ventusample": "Ivan-VHS/VentuSample",
    "kaskad": "Ivan-VHS/Kaskad",
    "ynifed": "Ivan-VHS/Ynifed",
    "memento": "Ivan-VHS/MEMENTO",
}
VALID_MATURITIES = {
    "implemented-interop",
    "partial",
    "policy-adapter-only",
    "specified-only",
    "specified-not-runtime-certified",
    "planned",
}


class MeshValidationError(ValueError):
    """Raised when the mesh registry violates its versioned contract."""


def load_registry(path: Path = REGISTRY_PATH) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise MeshValidationError(f"cannot read mesh registry: {exc}") from exc
    if not isinstance(data, dict):
        raise MeshValidationError("mesh registry root must be an object")
    return data


def validate_registry(data: dict[str, Any]) -> list[str]:
    errors: list[str] = []

    if data.get("schema") != SCHEMA_ID:
        errors.append("unsupported mesh registry schema")
    if data.get("version") != "1.0.0":
        errors.append("unsupported mesh registry version")
    if data.get("authority") != "Ivan-VHS/DAK":
        errors.append("DAK must remain the canonical system-level registry owner")
    if data.get("topology") != "sparse-directed-mesh":
        errors.append("topology must remain sparse and directed")

    nodes = data.get("nodes")
    if not isinstance(nodes, list):
        errors.append("nodes must be an array")
        nodes = []

    node_map: dict[str, dict[str, Any]] = {}
    for node in nodes:
        if not isinstance(node, dict):
            errors.append("node entries must be objects")
            continue
        node_id = node.get("id")
        if not isinstance(node_id, str) or not node_id:
            errors.append("every node needs a non-empty id")
            continue
        if node_id in node_map:
            errors.append(f"duplicate node id: {node_id}")
        node_map[node_id] = node

    actual_repositories = {
        key: value.get("repository")
        for key, value in node_map.items()
    }
    if actual_repositories != EXPECTED_REPOSITORIES:
        errors.append("the eight canonical repository identities changed")

    for node_id, node in node_map.items():
        local_mesh = node.get("local_mesh")
        if not isinstance(local_mesh, dict):
            errors.append(f"{node_id}: local_mesh must be an object")
            continue
        domains = local_mesh.get("domains")
        if not isinstance(domains, list) or not domains or not all(
            isinstance(item, str) and item.strip() for item in domains
        ):
            errors.append(f"{node_id}: local_mesh.domains must be non-empty text entries")
        if local_mesh.get("horizontal_exchange") != "required-through-owner-defined-contracts":
            errors.append(f"{node_id}: horizontal exchange must remain owner-defined")
        if not isinstance(local_mesh.get("topology_evidence"), str):
            errors.append(f"{node_id}: topology evidence must be explicit")

    links = data.get("links")
    if not isinstance(links, list):
        errors.append("links must be an array")
        links = []

    link_ids: set[str] = set()
    declared_pairs: set[tuple[str, str]] = set()
    for link in links:
        if not isinstance(link, dict):
            errors.append("link entries must be objects")
            continue

        link_id = link.get("id")
        if not isinstance(link_id, str) or not link_id:
            errors.append("each link needs an id")
        elif link_id in link_ids:
            errors.append(f"duplicate link id: {link_id}")
        else:
            link_ids.add(link_id)

        source = link.get("from")
        target = link.get("to")
        if not isinstance(source, str) or not isinstance(target, str) or source not in node_map or target not in node_map:
            errors.append(f"{link_id}: link endpoint is not a canonical repository")
        elif source == target:
            errors.append(f"{link_id}: inter-repository links cannot be self-edges")
        else:
            declared_pairs.add((source, target))

        if not isinstance(link.get("contract"), str) or not link["contract"].strip():
            errors.append(f"{link_id}: explicit contract id is required")
        if not isinstance(link.get("transport"), str) or not link["transport"].strip():
            errors.append(f"{link_id}: explicit transport is required")
        maturity = link.get("maturity")
        if not isinstance(maturity, str) or maturity not in VALID_MATURITIES:
            errors.append(f"{link_id}: unsupported maturity")
        axis = link.get("axis")
        if not isinstance(axis, str) or axis not in {"horizontal", "vertical", "diagonal", "mesh-to-mesh"}:
            errors.append(f"{link_id}: unsupported exchange axis")
        if not isinstance(link.get("source_ref"), str) or not link["source_ref"].strip():
            errors.append(f"{link_id}: source provenance is required")
        effects = link.get("effects")
        if not isinstance(effects, list) or not effects or not all(
            isinstance(item, str) and item.strip() for item in effects
        ):
            errors.append(f"{link_id}: effects must be explicitly declared")

    excluded = data.get("excluded_links")
    if not isinstance(excluded, list):
        errors.append("excluded_links must be an array")
        excluded = []
    for item in excluded:
        if not isinstance(item, dict):
            errors.append("excluded link entries must be objects")
            continue
        source, target = item.get("from"), item.get("to")
        if not isinstance(source, str) or not isinstance(target, str) or source not in node_map or target not in node_map or source == target:
            errors.append("excluded link has invalid endpoints")
        elif (source, target) in declared_pairs:
            errors.append(f"excluded pair is also admitted: {source} -> {target}")
        if not isinstance(item.get("reason"), str) or not item["reason"].strip():
            errors.append("every excluded link needs a policy reason")

    recursion = data.get("recursion")
    if not isinstance(recursion, dict):
        errors.append("recursion must be an object")
    else:
        if recursion.get("operator") != "directed-adjacency-matrix-power":
            errors.append("recursion operator must be directed adjacency matrix power")
        if recursion.get("power") != 4 or recursion.get("notation") != "A^4":
            errors.append("the mesh must apply exactly four self-compositions")
        if recursion.get("path_semantics") != "exactly-four-directed-edges":
            errors.append("A^4 must count exactly-four-edge directed walks")
        if recursion.get("apply_same_operator_at_each_scope") is not True:
            errors.append("the same operator must apply recursively at each scope")

        levels = recursion.get("levels")
        required_levels = ["component", "subsystem", "repository", "federation-mesh"]
        if not isinstance(levels, list) or [
            item.get("scope") for item in levels if isinstance(item, dict)
        ] != required_levels:
            errors.append("recursion must declare component, subsystem, repository and federation-mesh levels")
        elif [item.get("depth") for item in levels] != [1, 2, 3, 4]:
            errors.append("recursion depths must be ordered 1 through 4")

        rules = recursion.get("matrix_rules")
        if not isinstance(rules, dict):
            errors.append("matrix_rules must be an object")
        else:
            if rules.get("authority_escalation") is not False:
                errors.append("composed paths cannot escalate authority")
            if rules.get("runtime_execution_from_path") is not False:
                errors.append("graph paths cannot trigger runtime execution")
            if rules.get("side_effects") != "none":
                errors.append("matrix composition must be side-effect free")
            if rules.get("overflow") != "saturate-at-u64-max-and-report":
                errors.append("matrix arithmetic must use reported saturation")
            precedence = rules.get("maturity_precedence")
            if (
                not isinstance(precedence, list)
                or not all(isinstance(value, str) for value in precedence)
                or set(precedence) != VALID_MATURITIES
                or len(precedence) != len(VALID_MATURITIES)
            ):
                errors.append("maturity_precedence must order every supported maturity exactly once")

    execution = data.get("execution_policy")
    if not isinstance(execution, dict):
        errors.append("execution_policy must be an object")
    else:
        for flag in (
            "automatic_discovery",
            "automatic_source_mutation",
            "automatic_build",
            "automatic_execution",
            "automatic_merge",
            "runtime_gateway",
            "kernel_authority_from_mesh",
        ):
            if execution.get(flag) is not False:
                errors.append(f"execution_policy.{flag} must remain false")

    governance = data.get("governance")
    if not isinstance(governance, dict):
        errors.append("governance must be an object")
    else:
        for flag in (
            "preserve_single_owner_per_module",
            "preserve_language_and_domain_ownership",
            "require_versioned_contracts",
            "require_exact_revision_and_provenance",
            "no_mechanical_source_copy",
            "no_implicit_runtime_dependency",
        ):
            if governance.get(flag) is not True:
                errors.append(f"governance.{flag} must remain true")

    return errors


def build_adjacency(data: dict[str, Any]) -> list[list[int]]:
    nodes = [item["id"] for item in data["nodes"]]
    indexes = {node_id: index for index, node_id in enumerate(nodes)}
    included = set(data["recursion"]["matrix_rules"]["include_maturities"])
    matrix = [[0 for _ in nodes] for _ in nodes]

    for link in data["links"]:
        if link["maturity"] in included:
            matrix[indexes[link["from"]]][indexes[link["to"]]] += 1
    return matrix


def collect_four_hop_routes(
    data: dict[str, Any],
    max_routes: int = 50_000,
    example_limit: int = 20,
) -> dict[str, Any]:
    """Enumerate a bounded evidence ledger for exactly-four-edge paths."""
    maturity_rank = {
        value: index
        for index, value in enumerate(data["recursion"]["matrix_rules"]["maturity_precedence"])
    }
    outgoing: dict[str, list[dict[str, Any]]] = {
        item["id"]: [] for item in data["nodes"]
    }
    for edge in data["links"]:
        if edge["maturity"] in data["recursion"]["matrix_rules"]["include_maturities"]:
            outgoing[edge["from"]].append(edge)

    count = 0
    truncated = False
    examples: list[dict[str, Any]] = []
    maturity_counts: Counter[str] = Counter()

    def visit(
        start: str,
        current: str,
        node_path: list[str],
        edge_path: list[dict[str, Any]],
    ) -> None:
        nonlocal count, truncated

        if len(edge_path) == 4:
            if count >= max_routes:
                truncated = True
                return

            count += 1
            weakest = min(
                (edge["maturity"] for edge in edge_path),
                key=lambda value: maturity_rank[value],
            )
            maturity_counts[weakest] += 1
            common_effects = set(edge_path[0]["effects"])
            for edge in edge_path[1:]:
                common_effects.intersection_update(edge["effects"])

            if len(examples) < example_limit:
                examples.append({
                    "from": start,
                    "to": current,
                    "nodes": node_path,
                    "link_ids": [edge["id"] for edge in edge_path],
                    "maturity": weakest,
                    "effects": sorted(common_effects),
                    "provenance": [
                        {
                            "contract": edge["contract"],
                            "source_ref": edge["source_ref"],
                        }
                        for edge in edge_path
                    ],
                    "runtime_authorized": False,
                })
            return

        for edge in outgoing.get(current, []):
            if truncated:
                return
            visit(
                start,
                edge["to"],
                node_path + [edge["to"]],
                edge_path + [edge],
            )

    for node in data["nodes"]:
        visit(node["id"], node["id"], [node["id"]], [])
        if truncated:
            break

    return {
        "count": count,
        "count_is_exact": not truncated,
        "truncated": truncated,
        "maturity_counts": dict(sorted(maturity_counts.items())),
        "examples": examples,
    }


def matrix_input(matrix: Sequence[Sequence[int]]) -> str:
    size = len(matrix)
    rows = [str(size)]
    rows.extend(" ".join(str(value) for value in row) for row in matrix)
    return "\n".join(rows) + "\n"


def compute_with_native_operator(
    matrix: Sequence[Sequence[int]],
    binary: Path,
) -> tuple[list[list[int]], bool]:
    executable = binary.resolve()
    if not executable.is_file():
        raise MeshValidationError(f"native A^4 executable not found: {executable}")

    try:
        completed = subprocess.run(
            [str(executable)],
            input=matrix_input(matrix),
            text=True,
            capture_output=True,
            check=False,
            timeout=5,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise MeshValidationError(f"native A^4 operator failed: {exc}") from exc

    if completed.returncode != 0:
        raise MeshValidationError(
            f"native A^4 operator returned {completed.returncode}: {completed.stderr.strip()}"
        )

    lines = completed.stdout.splitlines()
    if not lines or lines[0] not in {"EXACT", "SATURATED"}:
        raise MeshValidationError("native A^4 operator returned an invalid report header")

    size = len(matrix)
    if len(lines) != size + 1:
        raise MeshValidationError("native A^4 operator returned the wrong matrix height")

    result: list[list[int]] = []
    try:
        for line in lines[1:]:
            row = [int(item) for item in line.split()]
            if len(row) != size or any(value < 0 for value in row):
                raise ValueError("invalid result row")
            result.append(row)
    except ValueError as exc:
        raise MeshValidationError(f"native A^4 operator returned invalid matrix data: {exc}") from exc

    return result, lines[0] == "SATURATED"


def validate_and_compute(
    registry_path: Path = REGISTRY_PATH,
    binary: Path | None = None,
) -> dict[str, Any]:
    data = load_registry(registry_path)
    errors = validate_registry(data)
    if errors:
        raise MeshValidationError("; ".join(errors))

    matrix = build_adjacency(data)
    route_evidence = collect_four_hop_routes(data)
    result: dict[str, Any] = {
        "schema": SCHEMA_ID,
        "registry": str(registry_path),
        "nodes": [item["id"] for item in data["nodes"]],
        "declared_links": len(data["links"]),
        "maturity_counts": dict(sorted(Counter(
            link["maturity"] for link in data["links"]
        ).items())),
        "composition": "A^4",
        "path_semantics": "exactly-four-directed-edges",
        "adjacency": matrix,
        "execution_mode": "read-only architecture analysis",
        "runtime_authorized": False,
        "four_hop_routes": route_evidence,
    }

    if binary is not None:
        powered, saturated = compute_with_native_operator(matrix, binary)
        result["four_hop_walk_counts"] = powered
        result["saturated"] = saturated
        result["nonzero_source_target_pairs"] = sum(
            1 for row in powered for value in row if value > 0
        )
        native_walk_count = sum(value for row in powered for value in row)
        result["native_four_hop_walk_count"] = native_walk_count
        if not saturated and route_evidence["count_is_exact"] and native_walk_count != route_evidence["count"]:
            raise MeshValidationError(
                "native A^4 walk count does not match the contract-provenance route ledger"
            )

    return result


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registry", type=Path, default=REGISTRY_PATH)
    parser.add_argument("--binary", type=Path, default=None,
                        help="path to the locally built dak_mesh4_cli executable")
    parser.add_argument("--json", action="store_true", help="emit compact JSON")
    args = parser.parse_args(argv)

    try:
        report = validate_and_compute(args.registry, args.binary)
    except MeshValidationError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

    print(json.dumps(report, ensure_ascii=False, indent=None if args.json else 2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
