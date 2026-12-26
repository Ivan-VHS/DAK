"""Command-line interface for the DAK Component Fabric."""
from __future__ import annotations

import argparse
import json
import sys
from typing import Any

from .registry import ComponentFabric, ComponentFabricError, DEFAULT_REGISTRY, load_registry, validate_registry


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dak-component-fabric",
        description="Inspect and validate DAK's declarative component catalogue.",
    )
    parser.add_argument(
        "--registry",
        default=str(DEFAULT_REGISTRY),
        help="path to a dak.component-fabric.v1 JSON registry",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    validate = commands.add_parser("validate", help="check schema-level invariants and dependency graph")
    validate.add_argument("--check-paths", action="store_true", help="also verify local source paths")
    validate.add_argument("--json", action="store_true", help="print a JSON result")

    listing = commands.add_parser("list", help="list registered frameworks and subsystems")
    listing.add_argument("--kind")
    listing.add_argument("--layer")
    listing.add_argument("--status")
    listing.add_argument("--json", action="store_true", help="print a JSON result")

    plan = commands.add_parser("plan", help="print a deterministic dependency order")
    plan.add_argument("component_ids", nargs="*", help="target component IDs; omit to plan the entire catalogue")
    plan.add_argument("--json", action="store_true", help="print a JSON result")
    return parser


def _component_view(component: dict[str, Any]) -> dict[str, Any]:
    return {
        "id": component["id"],
        "name": component["name"],
        "kind": component["kind"],
        "layer": component["layer"],
        "status": component["status"],
        "depends_on": component["depends_on"],
    }


def main(argv: list[str] | None = None) -> int:
    parser = _parser()
    args = parser.parse_args(argv)

    try:
        registry = load_registry(args.registry)
        if args.command == "validate":
            errors = validate_registry(registry, check_paths=args.check_paths)
            result = {"valid": not errors, "errors": errors, "component_count": len(registry.get("components", []))}
            if args.json:
                print(json.dumps(result, ensure_ascii=False, indent=2, sort_keys=True))
            elif errors:
                for error in errors:
                    print(f"ERROR: {error}", file=sys.stderr)
            else:
                print(f"DAK Component Fabric: valid ({result['component_count']} components)")
            return 1 if errors else 0

        fabric = ComponentFabric(registry)
        if args.command == "list":
            components = fabric.list_components(kind=args.kind, layer=args.layer, status=args.status)
            result = [_component_view(item) for item in components]
            if args.json:
                print(json.dumps(result, ensure_ascii=False, indent=2))
            else:
                for item in result:
                    print(
                        f"{item['id']:<26} {item['kind']:<16} "
                        f"{item['status']:<14} {item['name']}"
                    )
            return 0

        if args.command == "plan":
            components = fabric.plan(args.component_ids or None)
            result = [
                {"order": index + 1, **_component_view(item)}
                for index, item in enumerate(components)
            ]
            if args.json:
                print(json.dumps(result, ensure_ascii=False, indent=2))
            else:
                for item in result:
                    print(f"{item['order']:>2}. {item['id']} — {item['name']}")
            return 0

    except ComponentFabricError as error:
        parser.exit(2, f"{parser.prog}: {error}\n")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
