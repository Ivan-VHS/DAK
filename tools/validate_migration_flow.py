#!/usr/bin/env python3
"""Validate the Ivan-VHS Unified Flow graph and migration packages.

This tool validates metadata and evidence references only. It never imports,
executes, copies, builds, or loads source code from another repository.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
GRAPH_PATH = ROOT / "federation" / "unified-flow.v1.json"
PACKAGE_SCHEMA_PATH = ROOT / "schemas" / "migration-package.v1.schema.json"
PACKAGE_DIR = ROOT / "federation" / "packages"

REPOSITORIES = {
    "kaskad": "Ivan-VHS/Kaskad",
    "reaper": "Ivan-VHS/Reaper",
    "pytyliki": "Ivan-VHS/Pytyliki",
    "dak": "Ivan-VHS/DAK",
    "oplague": "Ivan-VHS/OPlague",
    "ventusample": "Ivan-VHS/VentuSample",
    "ynifed": "Ivan-VHS/Ynifed",
    "memento": "Ivan-VHS/MEMENTO",
    "sam": "Ivan-VHS/SAM",
}
ARTIFACT_KINDS = {
    "mathematical-evidence",
    "semantic-contract",
    "native-abi",
    "diagnostic-profile",
    "device-evidence",
    "offline-render-manifest",
    "ui-projection",
    "documentation-evidence",
}
IDENTIFIER = re.compile(r"^[a-z][a-z0-9-]{2,63}$")
CONTRACT = re.compile(r"^[a-z][a-z0-9.-]{2,127}$")
SEMVER = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$")
COMMIT = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")


class MigrationFlowError(ValueError):
    """Invalid unified-flow graph or migration package."""


def _object_without_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise MigrationFlowError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def read_json(path: Path) -> Any:
    try:
        if path.is_symlink():
            raise MigrationFlowError(f"symbolic links are not accepted: {path}")
        if path.stat().st_size > 2 * 1024 * 1024:
            raise MigrationFlowError(f"JSON file exceeds 2 MiB: {path}")
        return json.loads(
            path.read_text(encoding="utf-8"),
            object_pairs_hook=_object_without_duplicate_keys,
            parse_constant=lambda value: (_ for _ in ()).throw(
                MigrationFlowError(f"non-finite JSON constant: {value}")
            ),
        )
    except OSError as error:
        raise MigrationFlowError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise MigrationFlowError(f"invalid JSON in {path}: {error}") from error


def _text(value: Any, limit: int = 4096) -> bool:
    return isinstance(value, str) and bool(value.strip()) and len(value) <= limit


def _matches(pattern: re.Pattern[str], value: Any) -> bool:
    return isinstance(value, str) and pattern.fullmatch(value) is not None


def _safe_relative_path(value: Any) -> bool:
    if not _text(value, 512) or "\\" in value:
        return False
    path = PurePosixPath(value)
    return (
        not path.is_absolute()
        and value not in {".", ".."}
        and all(part not in {"", ".", ".."} for part in path.parts)
    )


def validate_graph(graph: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(graph, dict):
        return ["unified-flow graph must be a JSON object"]
    if graph.get("schema") != "ivan-vhs.unified-flow.v1" or graph.get("version") != 1:
        errors.append("unsupported unified-flow schema/version")
    if graph.get("owner") != "Ivan-VHS":
        errors.append("graph owner must be Ivan-VHS")

    coordinator = graph.get("coordinator")
    if not isinstance(coordinator, dict):
        errors.append("coordinator must be an object")
    else:
        if coordinator.get("repository") != "Ivan-VHS/DAK":
            errors.append("DAK must coordinate the unified flow")
        if coordinator.get("workflow") != ".github/workflows/unified-migration.yml":
            errors.append("coordinator workflow path is invalid")
        if coordinator.get("package_schema") != "schemas/migration-package.v1.schema.json":
            errors.append("migration package schema path is invalid")

    repositories = graph.get("repositories")
    if not isinstance(repositories, list):
        return errors + ["repositories must be an array"]
    repo_by_id: dict[str, dict[str, Any]] = {}
    seen_names: set[str] = set()
    for item in repositories:
        if not isinstance(item, dict):
            errors.append("repository entries must be objects")
            continue
        repo_id = item.get("id")
        full_name = item.get("repository")
        if not isinstance(repo_id, str) or not re.fullmatch(r"^[a-z][a-z0-9-]{0,31}$", repo_id):
            errors.append("repository id is invalid")
            continue
        if repo_id in repo_by_id:
            errors.append(f"duplicate repository id: {repo_id}")
        repo_by_id[repo_id] = item
        if not isinstance(full_name, str) or REPOSITORIES.get(repo_id) != full_name:
            errors.append(f"{repo_id}: repository identity is not canonical")
        elif full_name in seen_names:
            errors.append(f"duplicate repository name: {full_name}")
        else:
            seen_names.add(full_name)
        for field in ("role", "responsibility"):
            if not _text(item.get(field)):
                errors.append(f"{repo_id}: {field} must be non-empty text")
        if item.get("runtime_dependency") is not False:
            errors.append(f"{repo_id}: cross-repository runtime dependency is forbidden")

    if set(repo_by_id) != set(REPOSITORIES):
        errors.append("graph must contain exactly the nine canonical Ivan-VHS repositories")

    components = graph.get("components")
    component_ids: set[str] = set()
    if not isinstance(components, list):
        errors.append("components must be an array")
        components = []
    for component in components:
        if not isinstance(component, dict):
            errors.append("component entries must be objects")
            continue
        component_id = component.get("id")
        if not isinstance(component_id, str) or not re.fullmatch(r"^[a-z][a-z0-9-]{1,31}$", component_id):
            errors.append("component id is invalid")
            continue
        if component_id in component_ids:
            errors.append(f"duplicate component id: {component_id}")
        component_ids.add(component_id)
        if component.get("owner") != "Ivan-VHS/DAK":
            errors.append(f"{component_id}: Mora and Portal components must be DAK-owned")
        if not _safe_relative_path(component.get("path")):
            errors.append(f"{component_id}: component path is not a safe relative path")
        for field in ("kind", "role"):
            if not _text(component.get(field)):
                errors.append(f"{component_id}: {field} must be non-empty text")
    if component_ids != {"mora", "portal"}:
        errors.append("graph must model Mora and Portal as DAK-owned components")

    valid_nodes = set(repo_by_id) | component_ids
    edges = graph.get("edges")
    edge_index: dict[tuple[str, str, str], dict[str, Any]] = {}
    dependency_graph = {repo_id: set() for repo_id in repo_by_id}
    if not isinstance(edges, list) or not edges:
        errors.append("edges must be a non-empty array")
        edges = []
    for edge in edges:
        if not isinstance(edge, dict):
            errors.append("edge entries must be objects")
            continue
        source = edge.get("from")
        target = edge.get("to")
        contract = edge.get("contract")
        if not isinstance(source, str) or not isinstance(target, str) or not isinstance(contract, str):
            errors.append("edge endpoints and contract must be strings")
            continue
        key = (source, target, contract)
        if key in edge_index:
            errors.append(f"duplicate migration edge: {key}")
        edge_index[key] = edge
        if source not in valid_nodes or target not in valid_nodes or source == target:
            errors.append(f"invalid edge endpoints: {source!r} -> {target!r}")
        if not CONTRACT.fullmatch(contract) if isinstance(contract, str) else True:
            errors.append(f"invalid edge contract: {contract!r}")
        for field in ("artifact_kind", "maturity", "transfer"):
            if not _text(edge.get(field)):
                errors.append(f"{source}->{target}: {field} must be non-empty text")
        if edge.get("runtime_dependency") is not False:
            errors.append(f"{source}->{target}: runtime dependency is forbidden")
        if source in dependency_graph and target in dependency_graph:
            dependency_graph[source].add(target)

    # Repository-to-repository migration dependencies must be acyclic.
    marks: dict[str, int] = {}

    def visit(node: str) -> None:
        mark = marks.get(node, 0)
        if mark == 1:
            errors.append(f"repository migration cycle detected at {node}")
            return
        if mark == 2:
            return
        marks[node] = 1
        for child in sorted(dependency_graph.get(node, ())):
            visit(child)
        marks[node] = 2

    for repo_id in sorted(dependency_graph):
        visit(repo_id)

    stages = graph.get("release_stages")
    if not isinstance(stages, list) or not stages:
        errors.append("release_stages must be a non-empty array")
        stages = []
    seen_stage_orders: list[int] = []
    stage_by_node: dict[str, int] = {}
    for stage in stages:
        if not isinstance(stage, dict):
            errors.append("release stage entries must be objects")
            continue
        order = stage.get("order")
        if not isinstance(order, int) or isinstance(order, bool) or order < 1:
            errors.append(f"invalid release stage order: {order!r}")
            continue
        seen_stage_orders.append(order)
        members = stage.get("members")
        if not isinstance(members, list) or not members:
            errors.append(f"release stage {stage.get('id')!r} has no members")
            continue
        for member in members:
            if not isinstance(member, str) or member not in valid_nodes:
                errors.append(f"unknown release-stage member: {member!r}")
                continue
            if member in stage_by_node:
                errors.append(f"duplicate release-stage membership: {member}")
            stage_by_node[member] = order
    if sorted(seen_stage_orders) != list(range(1, len(stages) + 1)):
        errors.append("release stage orders must be contiguous and unique")
    if set(stage_by_node) != valid_nodes:
        errors.append("release stages must place every repository and component exactly once")
    for edge in edges:
        source, target = edge.get("from"), edge.get("to")
        if source in stage_by_node and target in stage_by_node:
            if stage_by_node[source] > stage_by_node[target]:
                errors.append(f"release stages reverse dependency order: {source}->{target}")

    gates = graph.get("release_gates")
    if not isinstance(gates, list) or len(gates) < 5 or not all(_text(x, 256) for x in gates):
        errors.append("release_gates must contain at least five named gates")

    consistency = graph.get("consistency_model")
    if not isinstance(consistency, dict):
        errors.append("consistency_model must be an object")
    else:
        if consistency.get("distributed_atomic_merge") is not False:
            errors.append("GitHub cross-repository atomic merge must not be claimed")
        if consistency.get("prepare_before_merge") is not True:
            errors.append("release train must prepare all target PRs before merge")
        if consistency.get("publish_only_after_all_required_targets_pass") is not True:
            errors.append("release publication requires all target gates to pass")
        if not _text(consistency.get("failure_policy")):
            errors.append("release failure policy is missing")

    automation = graph.get("automation_policy")
    if not isinstance(automation, dict):
        errors.append("automation_policy must be an object")
    else:
        required_safe_values = {
            "trigger_marker": "[MIGRATE]",
            "package_directory": ".migration/packages/",
            "receipt_directory": ".migration/inbox/",
            "receipt_pr_draft": True,
            "source_code_copy": False,
            "source_execution": False,
            "direct_default_branch_write": False,
            "critical_contracts_require_architect_review": True,
        }
        for field, expected in required_safe_values.items():
            if automation.get(field) != expected:
                errors.append(f"automation_policy.{field} must be {expected!r}")
        permissions = automation.get("credential_permissions")
        if permissions != ["contents:write", "pull_requests:write"]:
            errors.append("migration token permissions must be minimal contents/pull_requests write")

    return errors


def validate_package(
    package: Any,
    graph: dict[str, Any],
    target_repository: str | None = None,
) -> list[str]:
    errors: list[str] = []
    if not isinstance(package, dict):
        return ["migration package must be a JSON object"]
    if package.get("schema") != "ivan-vhs.migration-package.v1":
        errors.append("unsupported migration package schema")
    if package.get("trigger") != "[MIGRATE]":
        errors.append("migration package trigger must be [MIGRATE]")
    if not _matches(IDENTIFIER, package.get("package_id")):
        errors.append("package_id must be a lowercase stable identifier")
    if not _matches(SEMVER, package.get("version")):
        errors.append("package version must be semantic version X.Y.Z")

    repo_to_id = {item["repository"]: item["id"] for item in graph.get("repositories", [])}
    source = package.get("source")
    source_repo_id = None
    if not isinstance(source, dict):
        errors.append("source must be an object")
        source = {}
    source_repository = source.get("repository")
    source_repo_id = repo_to_id.get(source_repository) if isinstance(source_repository, str) else None
    if source_repo_id is None:
        errors.append("source.repository must name one of the six canonical repositories")
    if not isinstance(source.get("commit"), str) or not COMMIT.fullmatch(source["commit"]):
        errors.append("source.commit must be an exact 40-character Git commit SHA")
    paths = source.get("paths")
    if not isinstance(paths, list) or not paths or not all(_safe_relative_path(x) for x in paths):
        errors.append("source.paths must contain safe, repository-relative paths")
    elif len(paths) != len(set(paths)):
        errors.append("source.paths must not contain duplicates")

    artifact = package.get("artifact")
    if not isinstance(artifact, dict):
        errors.append("artifact must be an object")
        artifact = {}
    if not _matches(IDENTIFIER, artifact.get("id")):
        errors.append("artifact.id must be a stable lowercase identifier")
    if artifact.get("kind") not in ARTIFACT_KINDS:
        errors.append("artifact.kind is not supported")
    contract = artifact.get("contract")
    if not isinstance(contract, str) or not CONTRACT.fullmatch(contract):
        errors.append("artifact.contract is invalid")
    if not _matches(SEMVER, artifact.get("contract_version")):
        errors.append("artifact.contract_version must be semantic version X.Y.Z")
    if not _text(artifact.get("summary"), 4000):
        errors.append("artifact.summary must be non-empty text")

    targets = package.get("targets")
    if not isinstance(targets, list) or not targets:
        errors.append("targets must be a non-empty array")
        targets = []
    target_names: set[str] = set()
    edge_index = {
        (edge.get("from"), edge.get("to"), edge.get("contract")): edge
        for edge in graph.get("edges", [])
    }
    for target in targets:
        if not isinstance(target, dict):
            errors.append("target entries must be objects")
            continue
        target_repo = target.get("repository")
        target_id = repo_to_id.get(target_repo) if isinstance(target_repo, str) else None
        if target_id is None:
            errors.append(f"target repository is not registered: {target_repo!r}")
            continue
        if target_repo in target_names:
            errors.append(f"duplicate package target: {target_repo}")
        target_names.add(target_repo)
        if target_repo == source_repository:
            errors.append("a migration package cannot target its source repository")
        interface = target.get("interface")
        if interface != contract:
            errors.append(f"{target_repo}: target interface must match artifact.contract")
        if not _matches(SEMVER, target.get("version")):
            errors.append(f"{target_repo}: target version must be semantic version X.Y.Z")
        acceptance = target.get("acceptance")
        if not isinstance(acceptance, list) or not acceptance or not all(_text(x, 1000) for x in acceptance):
            errors.append(f"{target_repo}: acceptance must be a non-empty text array")
        edge = edge_index.get((source_repo_id, target_id, contract))
        if edge is None:
            errors.append(f"{source_repo_id}->{target_id}: no graph edge declares contract {contract!r}")
        else:
            if edge.get("artifact_kind") != artifact.get("kind"):
                errors.append(f"{source_repo_id}->{target_id}: artifact kind conflicts with migration graph")
            if edge.get("runtime_dependency") is not False:
                errors.append(f"{source_repo_id}->{target_id}: runtime dependency is forbidden")

    if target_repository is not None and target_repository not in target_names:
        errors.append(f"package does not target this repository: {target_repository}")

    evidence = package.get("evidence")
    if not isinstance(evidence, dict):
        errors.append("evidence must be an object")
        evidence = {}
    for field in ("claims", "proof_references", "reference_vectors", "invariants", "boundaries"):
        values = evidence.get(field)
        if not isinstance(values, list) or not values or not all(_text(x, 2048) for x in values):
            errors.append(f"evidence.{field} must be a non-empty text array")

    compatibility = package.get("compatibility")
    if not isinstance(compatibility, dict):
        errors.append("compatibility must be an object")
    else:
        for field in ("breaking_change", "requires_runtime_dependency"):
            if not isinstance(compatibility.get(field), bool):
                errors.append(f"compatibility.{field} must be boolean")
            elif field == "requires_runtime_dependency" and compatibility[field] is not False:
                errors.append("migration packages must not introduce runtime dependencies")

    policy = package.get("policy")
    required_policy = {
        "source_code_transfer": False,
        "source_execution": False,
        "direct_main_write": False,
        "draft_pr_only": True,
        "preserve_license_notices": True,
    }
    if not isinstance(policy, dict):
        errors.append("policy must be an object")
    else:
        for field, expected in required_policy.items():
            if policy.get(field) is not expected:
                errors.append(f"policy.{field} must be {expected!r}")

    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate graph and all bundled package examples")
    parser.add_argument("--package", type=Path, help="validate one migration package JSON file")
    parser.add_argument("--target-repository", help="require a package to target this exact GitHub repository")
    args = parser.parse_args(argv)

    try:
        graph = read_json(GRAPH_PATH)
        graph_errors = validate_graph(graph)
        if graph_errors:
            raise MigrationFlowError("\n".join(graph_errors))
        packages = [args.package] if args.package else (
            sorted(PACKAGE_DIR.glob("*.json")) if args.check else []
        )
        if not packages:
            raise MigrationFlowError("specify --check or --package")
        failures: list[str] = []
        for path in packages:
            package = read_json(path)
            errors = validate_package(package, graph, args.target_repository)
            if errors:
                failures.extend(f"{path}: {error}" for error in errors)
        if failures:
            raise MigrationFlowError("\n".join(failures))
        print(f"Unified Flow validated: {len(packages)} migration package(s)")
        return 0
    except MigrationFlowError as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
