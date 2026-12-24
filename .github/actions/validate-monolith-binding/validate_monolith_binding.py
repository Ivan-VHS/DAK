#!/usr/bin/env python3
"""Validate the portfolio binding and local module map without third-party packages."""

from __future__ import annotations

import json
import os
import re
import sys
from pathlib import Path
from typing import Any


EXPECTED_SCHEMA = "ivhs.monolith-binding.v1"
EXPECTED_SCHEMA_URL = (
    "https://raw.githubusercontent.com/Ivan-VHS/DAK/main/"
    ".architecture/monolith-binding.v1.schema.json"
)
EXPECTED_STATUS = "governance-binding-added; implementation-inventory-required"
EXPECTED_DEPENDENCY_RULE = (
    "acyclic; dependencies point inward; adapters and hosts depend on domain contracts"
)
EXPECTED_STANDARD = {
    "repository": "Ivan-VHS/DAK",
    "path": "docs/IVHS_MONOLITHIC_PLATFORM_STANDARD_V1.md",
    "version": "1.0.0",
}


class ContractError(ValueError):
    """Raised when a repository binding violates the shared contract."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ContractError(message)


def check_object(
    value: Any,
    *,
    label: str,
    required: set[str],
    optional: set[str] | None = None,
) -> dict[str, Any]:
    require(isinstance(value, dict), f"{label} must be an object")
    allowed = required | (optional or set())
    missing = required - set(value)
    extra = set(value) - allowed
    require(not missing, f"{label} is missing keys: {', '.join(sorted(missing))}")
    require(not extra, f"{label} has unsupported keys: {', '.join(sorted(extra))}")
    return value


def check_string(value: Any, *, label: str, min_length: int = 1) -> str:
    require(isinstance(value, str), f"{label} must be a string")
    require(len(value.strip()) >= min_length, f"{label} must contain at least {min_length} characters")
    return value


def check_unique_strings(value: Any, *, label: str, min_items: int = 0, min_length: int = 1) -> list[str]:
    require(isinstance(value, list), f"{label} must be an array")
    require(len(value) >= min_items, f"{label} must contain at least {min_items} items")
    items = [check_string(item, label=f"{label}[{index}]", min_length=min_length) for index, item in enumerate(value)]
    require(len(items) == len(set(items)), f"{label} must not contain duplicates")
    return items


def validate_module_map(module_map: dict[str, Any], repository: str) -> str:
    require(module_map.get("repository") == repository,
            "module-boundaries repository must match the monolith binding")
    check_string(module_map.get("schema"), label="module-boundaries.schema")
    modules = module_map.get("modules")
    layers = module_map.get("layers")

    if isinstance(modules, list):
        ids: set[str] = set()
        for index, module in enumerate(modules):
            require(isinstance(module, dict), f"modules[{index}] must be an object")
            module_id = check_string(module.get("id"), label=f"modules[{index}].id")
            require(module_id not in ids, f"duplicate module id: {module_id}")
            ids.add(module_id)

        edges: dict[str, list[str]] = {}
        for module in modules:
            module_id = module["id"]
            dependencies = module.get("depends_on", [])
            require(isinstance(dependencies, list), f"{module_id}.depends_on must be an array")
            edges[module_id] = [
                check_string(item, label=f"{module_id}.depends_on item")
                for item in dependencies
                if item in ids
            ]

        visiting: set[str] = set()
        visited: set[str] = set()

        def visit(module_id: str) -> None:
            require(module_id not in visiting, f"cyclic module dependency detected at {module_id}")
            if module_id in visited:
                return
            visiting.add(module_id)
            for dependency in edges[module_id]:
                visit(dependency)
            visiting.remove(module_id)
            visited.add(module_id)

        for module_id in ids:
            visit(module_id)
        return f"{len(modules)} declared modules; internal dependency graph acyclic"

    if isinstance(layers, list):
        ids = set()
        for index, layer in enumerate(layers):
            require(isinstance(layer, dict), f"layers[{index}] must be an object")
            layer_id = check_string(layer.get("id"), label=f"layers[{index}].id")
            require(layer_id not in ids, f"duplicate layer id: {layer_id}")
            ids.add(layer_id)
        return f"{len(layers)} declared layers; boundary constraints retained"

    raise ContractError("module-boundaries must declare either a modules array or a layers array")


def validate(binding: dict[str, Any], schema: dict[str, Any], module_map: dict[str, Any]) -> str:
    require(schema.get("$schema") == "https://json-schema.org/draft/2020-12/schema",
            "canonical schema must use JSON Schema 2020-12")
    require(schema.get("$id") == EXPECTED_SCHEMA_URL, "canonical schema ID is unexpected")

    top_required = {
        "schema", "version", "repository", "standard", "architecture_style",
        "portfolio_role", "canonical_capabilities", "forbidden_duplicate_capabilities",
        "module_model", "runtime_boundaries", "integration_contracts", "migration_gates", "status",
    }
    check_object(binding, label="binding", required=top_required, optional={"$schema"})

    if "$schema" in binding:
        require(binding["$schema"] == EXPECTED_SCHEMA_URL, "binding $schema must reference the canonical DAK schema")
    require(binding["schema"] == EXPECTED_SCHEMA, f"schema must equal {EXPECTED_SCHEMA}")
    require(binding["version"] == "1.0.0", "binding version must equal 1.0.0")

    repository = check_string(binding["repository"], label="repository")
    require(re.fullmatch(r"Ivan-VHS/[A-Za-z0-9_.-]+", repository) is not None,
            "repository must use the Ivan-VHS/owner/name form")
    require(binding["architecture_style"] == "modular-monolith",
            "architecture_style must be modular-monolith")
    check_string(binding["portfolio_role"], label="portfolio_role", min_length=8)

    standard = check_object(
        binding["standard"], label="standard",
        required={"repository", "path", "version"},
    )
    require(standard == EXPECTED_STANDARD, "standard must point to the canonical DAK portfolio standard")

    check_unique_strings(binding["canonical_capabilities"], label="canonical_capabilities",
                         min_items=1, min_length=2)
    check_unique_strings(binding["forbidden_duplicate_capabilities"],
                         label="forbidden_duplicate_capabilities", min_length=2)

    model = check_object(
        binding["module_model"], label="module_model",
        required={"composition_root", "layers", "dependency_rule"},
    )
    check_string(model["composition_root"], label="module_model.composition_root", min_length=2)
    check_unique_strings(model["layers"], label="module_model.layers", min_items=3)
    require(model["dependency_rule"] == EXPECTED_DEPENDENCY_RULE,
            "module_model.dependency_rule must match the shared acyclic dependency rule")

    boundaries = binding["runtime_boundaries"]
    require(isinstance(boundaries, list), "runtime_boundaries must be an array")
    for index, boundary in enumerate(boundaries):
        check_string(boundary, label=f"runtime_boundaries[{index}]", min_length=5)

    contracts = binding["integration_contracts"]
    require(isinstance(contracts, list), "integration_contracts must be an array")
    for index, contract in enumerate(contracts):
        item = check_object(
            contract, label=f"integration_contracts[{index}]",
            required={"peer", "purpose", "boundary"},
        )
        peer = check_string(item["peer"], label=f"integration_contracts[{index}].peer")
        require(re.fullmatch(r"Ivan-VHS/[A-Za-z0-9_.-]+", peer) is not None,
                f"integration_contracts[{index}].peer must use Ivan-VHS/owner/name form")
        check_string(item["purpose"], label=f"integration_contracts[{index}].purpose", min_length=5)
        check_string(item["boundary"], label=f"integration_contracts[{index}].boundary", min_length=5)

    check_unique_strings(binding["migration_gates"], label="migration_gates", min_items=5)
    require(binding["status"] == EXPECTED_STATUS,
            "status must not claim implementation completion without inventory and migration evidence")

    return validate_module_map(module_map, repository)


def main() -> int:
    binding_path = Path(os.environ.get("BINDING_PATH", ".architecture/monolith-binding.v1.json"))
    schema_path = Path(os.environ.get("SCHEMA_PATH", ""))
    module_map_path = binding_path.parent / "module-boundaries.v1.json"
    try:
        require(binding_path.is_file(), f"binding file not found: {binding_path}")
        require(schema_path.is_file(), f"canonical schema not found: {schema_path}")
        require(module_map_path.is_file(), f"module map not found: {module_map_path}")
        binding = json.loads(binding_path.read_text(encoding="utf-8"))
        schema = json.loads(schema_path.read_text(encoding="utf-8"))
        module_map = json.loads(module_map_path.read_text(encoding="utf-8"))
        result = validate(binding, schema, module_map)
    except (OSError, json.JSONDecodeError, ContractError) as exc:
        print(f"modular-monolith contract: FAIL: {exc}", file=sys.stderr)
        return 1

    print(f"modular-monolith contract: PASS ({binding['repository']}, v{binding['version']})")
    print(f"module-boundaries: PASS ({result})")
    print("implementation status remains explicitly evidence-gated")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
