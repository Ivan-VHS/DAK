"""Connection FG: validate and plan typed, capability-scoped component graphs.

The planner is intentionally pure: it does not open sockets, launch services,
load plugins, import peer modules or grant privileges.
"""
from __future__ import annotations

from dataclasses import dataclass
import heapq
import re
from typing import Iterable


SCHEMA = "dak.connection-fg.plan.v1"
_SEMVER = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)$")


class ConnectionFGError(ValueError):
    """A component graph violates the Connection FG contract."""


@dataclass(frozen=True, slots=True)
class PortContract:
    id: str
    direction: str
    data_type: str
    version: str
    max_payload_bytes: int
    required_capabilities: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class Component:
    id: str
    ports: tuple[PortContract, ...]
    capabilities: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class Connection:
    source_component: str
    source_port: str
    target_component: str
    target_port: str
    max_payload_bytes: int | None = None


@dataclass(frozen=True, slots=True)
class PlannedConnection:
    source_component: str
    source_port: str
    target_component: str
    target_port: str
    data_type: str
    source_version: str
    target_version: str
    effective_max_payload_bytes: int


@dataclass(frozen=True, slots=True)
class GraphPlan:
    schema: str
    topological_order: tuple[str, ...]
    connections: tuple[PlannedConnection, ...]


def _text(value: object, field: str) -> str:
    if not isinstance(value, str) or not value.strip() or "\x00" in value:
        raise ConnectionFGError(f"{field} must be non-empty text")
    return value.strip()


def _version_major(value: str, field: str) -> int:
    match = _SEMVER.fullmatch(value)
    if not match:
        raise ConnectionFGError(f"{field} must be a strict major.minor.patch version")
    return int(match.group(1))


def _positive_bytes(value: object, field: str) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < 1:
        raise ConnectionFGError(f"{field} must be a positive integer")
    return value


def _index_components(components: Iterable[Component]):
    index: dict[str, Component] = {}
    port_index: dict[tuple[str, str], PortContract] = {}
    for component in components:
        if not isinstance(component, Component):
            raise ConnectionFGError("components must contain Component values")
        component_id = _text(component.id, "component.id")
        if component_id in index:
            raise ConnectionFGError(f"duplicate component id: {component_id}")
        index[component_id] = component
        capabilities = set(component.capabilities)
        if any(not isinstance(item, str) or not item.strip() for item in capabilities):
            raise ConnectionFGError(f"invalid capability on component: {component_id}")
        for port in component.ports:
            if not isinstance(port, PortContract):
                raise ConnectionFGError(f"component {component_id} has a non-PortContract port")
            port_id = _text(port.id, "port.id")
            key = (component_id, port_id)
            if key in port_index:
                raise ConnectionFGError(f"duplicate port id: {component_id}.{port_id}")
            if port.direction not in {"in", "out"}:
                raise ConnectionFGError(f"invalid port direction: {component_id}.{port_id}")
            _text(port.data_type, f"{component_id}.{port_id}.data_type")
            _version_major(port.version, f"{component_id}.{port_id}.version")
            _positive_bytes(port.max_payload_bytes, f"{component_id}.{port_id}.max_payload_bytes")
            required = tuple(port.required_capabilities)
            if any(not isinstance(item, str) or not item.strip() for item in required):
                raise ConnectionFGError(f"invalid required capability: {component_id}.{port_id}")
            missing = sorted(set(required) - capabilities)
            if missing:
                raise ConnectionFGError(
                    f"component {component_id} lacks required port capability: {missing[0]}"
                )
            port_index[key] = port
    if not index:
        raise ConnectionFGError("at least one component is required")
    return index, port_index


def validate_graph(
    components: Iterable[Component],
    connections: Iterable[Connection],
) -> GraphPlan:
    """Validate typed component links and return a deterministic execution order.

    Compatibility is exact on data type and major contract version. The planned
    payload bound is the smallest of the two endpoint limits and any edge limit.
    """
    component_index, port_index = _index_components(tuple(components))
    raw_connections = tuple(connections)
    planned: list[PlannedConnection] = []
    seen: set[tuple[str, str, str, str]] = set()
    adjacency: dict[str, list[str]] = {key: [] for key in component_index}
    indegree = {key: 0 for key in component_index}

    for connection in raw_connections:
        if not isinstance(connection, Connection):
            raise ConnectionFGError("connections must contain Connection values")
        source_id = _text(connection.source_component, "connection.source_component")
        target_id = _text(connection.target_component, "connection.target_component")
        source_port_id = _text(connection.source_port, "connection.source_port")
        target_port_id = _text(connection.target_port, "connection.target_port")
        if source_id not in component_index or target_id not in component_index:
            raise ConnectionFGError(f"connection references unknown component: {source_id}->{target_id}")
        if source_id == target_id:
            raise ConnectionFGError(f"self connection is not allowed: {source_id}")
        edge_key = (source_id, source_port_id, target_id, target_port_id)
        if edge_key in seen:
            raise ConnectionFGError("duplicate connection")
        seen.add(edge_key)

        source_key = (source_id, source_port_id)
        target_key = (target_id, target_port_id)
        if source_key not in port_index or target_key not in port_index:
            raise ConnectionFGError("connection references an unknown port")
        source = port_index[source_key]
        target = port_index[target_key]
        if source.direction != "out" or target.direction != "in":
            raise ConnectionFGError("connections must link an output port to an input port")
        if source.data_type != target.data_type:
            raise ConnectionFGError(
                f"data type mismatch: {source.data_type} != {target.data_type}"
            )
        if _version_major(source.version, "source.version") != _version_major(target.version, "target.version"):
            raise ConnectionFGError(
                f"incompatible major versions: {source.version} -> {target.version}"
            )

        endpoint_limit = min(source.max_payload_bytes, target.max_payload_bytes)
        requested_limit = connection.max_payload_bytes
        if requested_limit is not None:
            requested_limit = _positive_bytes(requested_limit, "connection.max_payload_bytes")
            if requested_limit > endpoint_limit:
                raise ConnectionFGError("connection payload limit exceeds an endpoint contract")
        effective_limit = endpoint_limit if requested_limit is None else requested_limit

        planned.append(PlannedConnection(
            source_component=source_id,
            source_port=source_port_id,
            target_component=target_id,
            target_port=target_port_id,
            data_type=source.data_type,
            source_version=source.version,
            target_version=target.version,
            effective_max_payload_bytes=effective_limit,
        ))
        adjacency[source_id].append(target_id)
        indegree[target_id] += 1

    ready = [component_id for component_id, degree in indegree.items() if degree == 0]
    heapq.heapify(ready)
    order: list[str] = []
    while ready:
        current = heapq.heappop(ready)
        order.append(current)
        for target_id in sorted(adjacency[current]):
            indegree[target_id] -= 1
            if indegree[target_id] == 0:
                heapq.heappush(ready, target_id)
    if len(order) != len(component_index):
        raise ConnectionFGError("component dependency cycle detected")

    planned.sort(key=lambda item: (
        item.source_component, item.source_port,
        item.target_component, item.target_port,
    ))
    return GraphPlan(
        schema=SCHEMA,
        topological_order=tuple(order),
        connections=tuple(planned),
    )
