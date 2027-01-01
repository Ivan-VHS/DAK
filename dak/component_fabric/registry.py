"""Load, validate and plan the DAK component catalogue.

The fabric is an architecture index. It never imports, loads, builds or executes
component code.
"""
from __future__ import annotations

import json
import re
from pathlib import Path, PurePosixPath
from typing import Any, Iterable

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_REGISTRY = ROOT / "catalogs" / "dak-component-fabric.v1.json"
COMPONENT_ID_RE = re.compile(r"^[a-z][a-z0-9-]{0,62}$")
ALLOWED_KINDS = {
    "framework",
    "subsystem",
    "service",
    "application",
    "contract-hub",
    "external-project",
    "tooling",
    "integration",
}
ALLOWED_STATUSES = {"implemented", "partial", "specified", "source-pinned"}
MAX_COMPONENTS = 128


class ComponentFabricError(ValueError):
    """Invalid component catalogue or requested composition plan."""


def load_registry(path: Path | str = DEFAULT_REGISTRY) -> dict[str, Any]:
    """Read a UTF-8 JSON registry without executing any referenced component."""
    source = Path(path)
    try:
        value = json.loads(source.read_text(encoding="utf-8"))
    except OSError as error:
        raise ComponentFabricError(f"cannot read component registry: {error}") from error
    except json.JSONDecodeError as error:
        raise ComponentFabricError(
            f"invalid JSON in component registry at line {error.lineno}, column {error.colno}"
        ) from error

    if not isinstance(value, dict):
        raise ComponentFabricError("component registry root must be an object")
    return value


def _is_string_list(value: Any) -> bool:
    return isinstance(value, list) and all(
        isinstance(item, str) and bool(item.strip()) for item in value
    )


def _safe_repository_path(value: Any) -> bool:
    if not isinstance(value, str) or not value or "\\" in value:
        return False
    path = PurePosixPath(value)
    return (
        not path.is_absolute()
        and bool(path.parts)
        and all(part not in {"", ".", ".."} for part in path.parts)
        and str(path) == value
    )


def _dependency_cycles(components: dict[str, dict[str, Any]]) -> list[str]:
    errors: list[str] = []
    state: dict[str, int] = {}
    stack: list[str] = []

    def visit(component_id: str) -> None:
        mark = state.get(component_id, 0)
        if mark == 2:
            return
        if mark == 1:
            try:
                start = stack.index(component_id)
            except ValueError:
                start = 0
            cycle = stack[start:] + [component_id]
            errors.append("dependency cycle: " + " -> ".join(cycle))
            return

        state[component_id] = 1
        stack.append(component_id)
        dependencies = components[component_id].get("depends_on", [])
        if isinstance(dependencies, list):
            for dependency in dependencies:
                if isinstance(dependency, str) and dependency in components:
                    visit(dependency)
        stack.pop()
        state[component_id] = 2

    for component_id in components:
        if state.get(component_id, 0) == 0:
            visit(component_id)
    return errors


def validate_registry(
    registry: dict[str, Any],
    *,
    root: Path | str = ROOT,
    check_paths: bool = False,
) -> list[str]:
    """Return all detectable contract errors; do not raise for malformed input."""
    errors: list[str] = []
    if not isinstance(registry, dict):
        return ["registry root must be an object"]
    if registry.get("schema") != "dak.component-fabric.v1":
        errors.append("unsupported registry schema")
    if registry.get("version") != 1:
        errors.append("unsupported registry version")

    system = registry.get("system")
    if not isinstance(system, dict) or system.get("id") != "dak":
        errors.append("system.id must be dak")
    elif system.get("repository") != "Ivan-VHS/DAK":
        errors.append("system.repository must be Ivan-VHS/DAK")

    policy = registry.get("policy")
    if not isinstance(policy, dict):
        errors.append("policy must be an object")
    else:
        for key in ("runtime_loading", "automatic_build", "automatic_execution"):
            if policy.get(key) is not False:
                errors.append(f"policy.{key} must be false")

    layers = registry.get("layers")
    if not isinstance(layers, list) or not layers:
        errors.append("layers must be a non-empty array")
        layers = []

    layer_ids: set[str] = set()
    for layer in layers:
        if not isinstance(layer, dict):
            errors.append("layer entries must be objects")
            continue
        layer_id = layer.get("id")
        if not isinstance(layer_id, str) or not COMPONENT_ID_RE.fullmatch(layer_id):
            errors.append("layer id is invalid")
            continue
        if layer_id in layer_ids:
            errors.append(f"duplicate layer id: {layer_id}")
        layer_ids.add(layer_id)
        if not isinstance(layer.get("name"), str) or not layer["name"].strip():
            errors.append(f"{layer_id}: layer name is missing")
        order = layer.get("order")
        if isinstance(order, bool) or not isinstance(order, int) or order < 0:
            errors.append(f"{layer_id}: layer order must be a non-negative integer")

    raw_components = registry.get("components")
    if not isinstance(raw_components, list) or not raw_components:
        errors.append("components must be a non-empty array")
        raw_components = []
    if len(raw_components) > MAX_COMPONENTS:
        errors.append(f"components exceed the {MAX_COMPONENTS}-entry safety limit")

    components: dict[str, dict[str, Any]] = {}
    ordered_ids: list[str] = []
    repository_root = Path(root)

    for component in raw_components:
        if not isinstance(component, dict):
            errors.append("component entries must be objects")
            continue

        component_id = component.get("id")
        if not isinstance(component_id, str) or not COMPONENT_ID_RE.fullmatch(component_id):
            errors.append("component id is invalid")
            continue
        if component_id in components:
            errors.append(f"duplicate component id: {component_id}")
            continue

        components[component_id] = component
        ordered_ids.append(component_id)

        if not isinstance(component.get("name"), str) or not component["name"].strip():
            errors.append(f"{component_id}: name is missing")
        if component.get("kind") not in ALLOWED_KINDS:
            errors.append(f"{component_id}: unsupported component kind")
        if component.get("status") not in ALLOWED_STATUSES:
            errors.append(f"{component_id}: unsupported maturity status")
        if component.get("layer") not in layer_ids:
            errors.append(f"{component_id}: unknown layer {component.get('layer')!r}")
        if not isinstance(component.get("description"), str) or not component["description"].strip():
            errors.append(f"{component_id}: description is missing")

        paths = component.get("paths")
        if not _is_string_list(paths) or not paths:
            errors.append(f"{component_id}: paths must be a non-empty string array")
            paths = []
        for path_value in paths:
            if not _safe_repository_path(path_value):
                errors.append(f"{component_id}: unsafe repository path {path_value!r}")
                continue
            if (
                check_paths
                and component.get("kind") != "external-project"
                and not (repository_root / path_value).exists()
            ):
                errors.append(f"{component_id}: repository path does not exist: {path_value}")

        dependencies = component.get("depends_on")
        if not _is_string_list(dependencies):
            errors.append(f"{component_id}: depends_on must be a string array")
            dependencies = []
        if len(dependencies) != len(set(dependencies)):
            errors.append(f"{component_id}: dependency IDs must be unique")

        for field in ("contracts", "provides"):
            values = component.get(field)
            if not _is_string_list(values):
                errors.append(f"{component_id}: {field} must be a string array")
            elif len(values) != len(set(values)):
                errors.append(f"{component_id}: {field} entries must be unique")

        if component.get("auto_build") is not False:
            errors.append(f"{component_id}: auto_build must be false")
        if component.get("auto_execute") is not False:
            errors.append(f"{component_id}: auto_execute must be false")

    for component_id in ordered_ids:
        dependencies = components[component_id].get("depends_on", [])
        if not _is_string_list(dependencies):
            continue
        for dependency in dependencies:
            if dependency not in components:
                errors.append(f"{component_id}: unknown dependency {dependency!r}")
            elif dependency == component_id:
                errors.append(f"{component_id}: self dependency is forbidden")

    errors.extend(_dependency_cycles(components))
    return errors


class ComponentFabric:
    """Read-only view and deterministic dependency planner for DAK components."""

    def __init__(self, registry: dict[str, Any], *, root: Path | str = ROOT) -> None:
        self.registry = registry
        self.root = Path(root)
        errors = validate_registry(registry, root=self.root)
        if errors:
            raise ComponentFabricError("; ".join(errors))
        self._components = {item["id"]: item for item in registry["components"]}

    @classmethod
    def load(
        cls,
        path: Path | str = DEFAULT_REGISTRY,
        *,
        root: Path | str = ROOT,
    ) -> "ComponentFabric":
        return cls(load_registry(path), root=root)

    def list_components(
        self,
        *,
        kind: str | None = None,
        layer: str | None = None,
        status: str | None = None,
    ) -> list[dict[str, Any]]:
        """Return catalogue entries in their canonical registry order."""
        return [
            item
            for item in self.registry["components"]
            if (kind is None or item["kind"] == kind)
            and (layer is None or item["layer"] == layer)
            and (status is None or item["status"] == status)
        ]

    def plan(self, targets: Iterable[str] | None = None) -> list[dict[str, Any]]:
        """Return dependencies before consumers; this is a plan, never an executor."""
        selected = list(self._components) if targets is None else list(targets)
        if len(selected) != len(set(selected)):
            raise ComponentFabricError("target component IDs must be unique")

        unknown = [component_id for component_id in selected if component_id not in self._components]
        if unknown:
            raise ComponentFabricError("unknown component IDs: " + ", ".join(unknown))

        visited: set[str] = set()
        ordered: list[dict[str, Any]] = []

        def visit(component_id: str) -> None:
            if component_id in visited:
                return
            visited.add(component_id)
            component = self._components[component_id]
            for dependency in component["depends_on"]:
                visit(dependency)
            ordered.append(component)

        for component_id in selected:
            visit(component_id)
        return ordered
