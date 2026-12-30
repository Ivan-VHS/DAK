#!/usr/bin/env python3
"""Build the deterministic System Atlas snapshot from canonical architecture registries."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = Path("control-center/system-atlas.v1.json")
SOURCES = {
    "layers": Path(".architecture/module-boundaries.v1.json"),
    "systems": Path(".architecture/repository-systems.v1.json"),
    "portfolio": Path(".architecture/monolith-registry.v1.json"),
    "integrations": Path(".architecture/monolith-binding.v1.json"),
}
EXPECTED_REPOSITORY = "Ivan-VHS/DAK"
LAYER_NAMES = {
    "boot": "Boot & Platform",
    "native-kernel": "Native Kernel",
    "system-policy": "System Policy",
    "desktop-applications": "Desktop & Applications",
    "compatibility": "Compatibility Fabric",
    "contract-evidence": "Contracts & Evidence",
}


def unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate JSON key: " + key)
        result[key] = value
    return result


def load_json(root: Path, relative_path: Path) -> dict[str, Any]:
    path = root / relative_path
    try:
        value = json.loads(
            path.read_text(encoding="utf-8"),
            object_pairs_hook=unique_object,
        )
    except (OSError, UnicodeError, json.JSONDecodeError, ValueError) as error:
        raise ValueError(f"cannot read {relative_path}: {error}") from error
    if not isinstance(value, dict):
        raise ValueError(f"{relative_path}: root must be an object")
    return value


def require_list(source: dict[str, Any], key: str, label: str) -> list[Any]:
    value = source.get(key)
    if not isinstance(value, list):
        raise ValueError(f"{label}.{key} must be an array")
    return value


def require_text(source: dict[str, Any], key: str, label: str) -> str:
    value = source.get(key)
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"{label}.{key} must be a non-empty string")
    return value


def validate_unique(records: list[Any], key: str, label: str) -> None:
    seen: set[str] = set()
    for index, record in enumerate(records):
        if not isinstance(record, dict):
            raise ValueError(f"{label}[{index}] must be an object")
        value = require_text(record, key, f"{label}[{index}]")
        if value in seen:
            raise ValueError(f"{label} contains duplicate {key}: {value}")
        seen.add(value)


def build_atlas(root: Path = ROOT) -> dict[str, Any]:
    layers_source = load_json(root, SOURCES["layers"])
    systems_source = load_json(root, SOURCES["systems"])
    portfolio_source = load_json(root, SOURCES["portfolio"])
    integrations_source = load_json(root, SOURCES["integrations"])

    expected_schemas = (
        (layers_source, "dak.module-boundaries.v1", SOURCES["layers"]),
        (systems_source, "ivhs.repository-systems.v1", SOURCES["systems"]),
        (portfolio_source, "ivhs.monolith-registry.v1", SOURCES["portfolio"]),
        (integrations_source, "ivhs.monolith-binding.v1", SOURCES["integrations"]),
    )
    for source, expected, label in expected_schemas:
        if source.get("schema") != expected:
            raise ValueError(f"{label}: expected schema {expected}")
        if source.get("repository") != EXPECTED_REPOSITORY:
            raise ValueError(f"{label}: repository must be {EXPECTED_REPOSITORY}")

    layers_input = require_list(layers_source, "layers", "module-boundaries")
    systems_input = require_list(systems_source, "systems", "repository-systems")
    portfolio_input = require_list(portfolio_source, "repositories", "monolith-registry")
    integrations_input = require_list(
        integrations_source, "integration_contracts", "monolith-binding"
    )
    validate_unique(layers_input, "id", "layers")
    validate_unique(systems_input, "id", "systems")
    validate_unique(portfolio_input, "repository", "portfolio")
    validate_unique(integrations_input, "peer", "integration_contracts")

    layers = []
    for index, layer in enumerate(layers_input):
        label = f"layers[{index}]"
        identifier = require_text(layer, "id", label)
        layers.append({
            "id": identifier,
            "name": LAYER_NAMES.get(identifier, identifier.replace("-", " ").title()),
            "owner": require_text(layer, "owner", label),
            "responsibility": require_text(layer, "responsibility", label),
            "status": require_text(layer, "status", label),
            "current_paths": require_list(layer, "current_paths", label),
            "allowed_dependencies": layer.get("may_depend_on", []),
            "forbidden_dependencies": layer.get("must_not_depend_on", []),
        })

    systems = []
    for index, system in enumerate(systems_input):
        label = f"systems[{index}]"
        systems.append({
            "id": require_text(system, "id", label),
            "name": require_text(system, "name", label),
            "responsibility": require_text(system, "responsibility", label),
            "maturity": require_text(system, "maturity", label),
            "evidence_paths": require_list(system, "evidence_paths", label),
            "acceptance_gate": require_text(system, "acceptance_gate", label),
        })

    portfolio = []
    for index, repository in enumerate(portfolio_input):
        label = f"portfolio[{index}]"
        portfolio.append({
            "repository": require_text(repository, "repository", label),
            "domain": require_text(repository, "domain", label),
            "owns": require_list(repository, "owns", label),
            "does_not_own": require_list(repository, "does_not_own", label),
        })

    integrations = []
    for index, contract in enumerate(integrations_input):
        label = f"integration_contracts[{index}]"
        integrations.append({
            "peer": require_text(contract, "peer", label),
            "purpose": require_text(contract, "purpose", label),
            "boundary": require_text(contract, "boundary", label),
        })

    maturity_legend = systems_source.get("maturity_legend")
    if not isinstance(maturity_legend, dict) or not maturity_legend:
        raise ValueError("repository-systems.maturity_legend must be a non-empty object")

    invariants = require_list(portfolio_source, "portfolio_invariants", "monolith-registry")
    forbidden_edges = require_list(layers_source, "forbidden_edges", "module-boundaries")
    migration_gates = require_list(layers_source, "migration_gates", "module-boundaries")

    return {
        "schema": "dak.system-atlas.v1",
        "version": 1,
        "repository": EXPECTED_REPOSITORY,
        "generation": {
            "mode": "deterministic-source-derived-snapshot",
            "timestamp": None,
            "runtime_graph_verified": False,
            "live_ci_status_included": False,
        },
        "sources": {key: path.as_posix() for key, path in SOURCES.items()},
        "counts": {
            "layers": len(layers),
            "systems": len(systems),
            "repositories": len(portfolio),
            "integration_contracts": len(integrations),
        },
        "maturity_legend": maturity_legend,
        "layers": layers,
        "systems": systems,
        "portfolio": portfolio,
        "integration_contracts": integrations,
        "invariants": invariants,
        "forbidden_edges": forbidden_edges,
        "migration_gates": migration_gates,
        "interpretation": [
            "This file is a generated view of architecture registries, not a live process or kernel telemetry feed.",
            "Declared layer boundaries and allowed dependencies are design contracts, not measured compile, link, IPC or runtime edges.",
            "Maturity is copied from the owning registry and is never upgraded by file presence or generation.",
            "A repository ownership declaration does not imply that its peer source is linked into DAK.",
        ],
    }


def render_atlas(atlas: dict[str, Any]) -> str:
    return json.dumps(atlas, ensure_ascii=False, indent=2) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root")
    parser.add_argument(
        "--check",
        action="store_true",
        help="fail when the committed snapshot differs from canonical registries",
    )
    arguments = parser.parse_args()
    root = arguments.root.resolve()
    output_path = root / OUTPUT

    try:
        atlas = build_atlas(root)
        expected = render_atlas(atlas)
    except (OSError, ValueError, TypeError) as error:
        print(f"System Atlas generation failed: {error}", file=sys.stderr)
        return 2

    if arguments.check:
        try:
            actual = output_path.read_text(encoding="utf-8")
        except OSError as error:
            print(f"System Atlas snapshot missing: {error}", file=sys.stderr)
            return 1
        if actual != expected:
            print(
                "System Atlas is stale. Run: python tools/build_system_atlas.py",
                file=sys.stderr,
            )
            return 1
        print("System Atlas OK: deterministic snapshot matches canonical registries.")
        return 0

    output_path.parent.mkdir(parents=True, exist_ok=True)
    temporary = output_path.with_suffix(output_path.suffix + ".tmp")
    temporary.write_text(expected, encoding="utf-8", newline="\n")
    temporary.replace(output_path)
    print(
        "System Atlas generated: "
        f"{len(atlas['layers'])} layers, {len(atlas['systems'])} systems, "
        f"{len(atlas['portfolio'])} projects and "
        f"{len(atlas['integration_contracts'])} integration contracts."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
