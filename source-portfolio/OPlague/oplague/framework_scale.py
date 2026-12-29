"""Three-layer framework scale support for OPlague.

The layers are strict contracts, deterministic composition and runtime evidence.
This module plans only; it never imports or executes third-party plugin code.
"""
from __future__ import annotations

from dataclasses import dataclass, field
import re
from typing import Iterable, Sequence

_ID = re.compile(r"^[a-z][a-z0-9]*(?:[._-][a-z0-9]+)*$")
_VERSION = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$")


class FrameworkScaleError(ValueError):
    """Raised when a framework contract or composition plan is invalid."""


@dataclass(frozen=True)
class FrameworkContract:
    framework_id: str
    version: str
    domain: str
    provides: tuple[str, ...] = ()
    requires: tuple[str, ...] = ()
    dependencies: tuple[str, ...] = ()


@dataclass
class FrameworkHealth:
    invocations: int = 0
    successes: int = 0
    failures: int = 0
    last_duration_ms: float = 0.0
    max_duration_ms: float = 0.0
    last_diagnostic: str = ""

    def record(self, *, success: bool, duration_ms: float,
               diagnostic: str = "") -> None:
        if duration_ms < 0:
            raise FrameworkScaleError("duration_ms cannot be negative")
        self.invocations += 1
        if success:
            self.successes += 1
            self.last_diagnostic = ""
        else:
            self.failures += 1
            self.last_diagnostic = diagnostic or "unspecified_failure"
        self.last_duration_ms = duration_ms
        self.max_duration_ms = max(self.max_duration_ms, duration_ms)

    @property
    def ready(self) -> bool:
        return self.invocations > 0 and self.successes > 0 and self.failures == 0


def _token(value: str) -> bool:
    return isinstance(value, str) and bool(_ID.fullmatch(value))


def validate_catalog(contracts: Iterable[FrameworkContract]) -> dict[str, FrameworkContract]:
    items = tuple(contracts)
    if not items:
        raise FrameworkScaleError("framework catalog must not be empty")
    if len(items) > 512:
        raise FrameworkScaleError("framework catalog exceeds the 512-entry safety limit")

    catalog: dict[str, FrameworkContract] = {}
    for item in items:
        if not isinstance(item, FrameworkContract):
            raise FrameworkScaleError("catalog entries must be FrameworkContract values")
        if not _token(item.framework_id) or not _VERSION.fullmatch(item.version):
            raise FrameworkScaleError(f"invalid identity or semantic version: {item.framework_id!r}")
        if not isinstance(item.domain, str) or not item.domain.strip():
            raise FrameworkScaleError(f"{item.framework_id}: domain is required")
        if item.framework_id in catalog:
            raise FrameworkScaleError(f"duplicate framework id: {item.framework_id}")
        for group_name, values in (
            ("provides", item.provides), ("requires", item.requires),
            ("dependencies", item.dependencies),
        ):
            if len(set(values)) != len(values) or any(not _token(value) for value in values):
                raise FrameworkScaleError(f"{item.framework_id}: invalid or duplicate {group_name}")
        catalog[item.framework_id] = item

    for item in items:
        for dependency in item.dependencies:
            if dependency not in catalog:
                raise FrameworkScaleError(
                    f"{item.framework_id}: missing dependency {dependency}"
                )
            if dependency == item.framework_id:
                raise FrameworkScaleError(f"{item.framework_id}: self-dependency is forbidden")

    # Validate cycles once at registration time, not while dispatching a plugin.
    _topological_order(catalog, tuple(catalog))
    return catalog


def _topological_order(
    catalog: dict[str, FrameworkContract], selected: Sequence[str]
) -> tuple[str, ...]:
    requested = set(selected)
    unknown = requested.difference(catalog)
    if unknown:
        raise FrameworkScaleError(f"unknown framework ids: {', '.join(sorted(unknown))}")

    closure: set[str] = set()

    def include(framework_id: str) -> None:
        if framework_id in closure:
            return
        closure.add(framework_id)
        for dependency in catalog[framework_id].dependencies:
            include(dependency)

    for framework_id in selected:
        include(framework_id)

    state: dict[str, int] = {}
    result: list[str] = []

    def visit(framework_id: str) -> None:
        current = state.get(framework_id, 0)
        if current == 1:
            raise FrameworkScaleError(f"dependency cycle at {framework_id}")
        if current == 2:
            return
        state[framework_id] = 1
        for dependency in catalog[framework_id].dependencies:
            if dependency in closure:
                visit(dependency)
        state[framework_id] = 2
        result.append(framework_id)

    for framework_id in catalog:
        if framework_id in closure:
            visit(framework_id)
    return tuple(result)


def resolve_pipeline(
    contracts: Iterable[FrameworkContract],
    selected: Sequence[str],
    *,
    initial_capabilities: Iterable[str] = (),
) -> tuple[str, ...]:
    catalog = validate_catalog(contracts)
    order = _topological_order(catalog, selected)
    available = set(initial_capabilities)
    if any(not _token(capability) for capability in available):
        raise FrameworkScaleError("initial capabilities contain an invalid token")

    for framework_id in order:
        item = catalog[framework_id]
        missing = set(item.requires).difference(available)
        if missing:
            raise FrameworkScaleError(
                f"{framework_id}: required capabilities unavailable: {', '.join(sorted(missing))}"
            )
        available.update(item.provides)
    return order


def from_plugin_specs(specs: Iterable[object]) -> tuple[FrameworkContract, ...]:
    """Adapt OPlague's existing declarative PluginSpec catalog."""
    result = []
    for spec in specs:
        plugin_id = getattr(spec, "plugin_id", "")
        version = getattr(spec, "version", "1.0.0")
        domain = getattr(spec, "domain", "plugin")
        capabilities = tuple(getattr(spec, "capabilities", ()))
        normalized_domain = re.sub(r"[^a-z0-9]+", "-", str(domain).lower()).strip("-") or "plugin"
        result.append(FrameworkContract(
            framework_id=plugin_id,
            version=version,
            domain=normalized_domain,
            provides=capabilities,
        ))
    return tuple(result)
