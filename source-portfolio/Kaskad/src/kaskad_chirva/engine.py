"""Deterministic structural generation and validation.

Chirva creates bounded directed structures for simulation and research workflows.
It is deliberately independent from Kaskad's canonical K3 arithmetic package.
"""
from __future__ import annotations

from collections import deque
from dataclasses import dataclass
from random import Random
from typing import Iterable


class ChirvaError(ValueError):
    """A requested structure or supplied graph violates its contract."""


@dataclass(frozen=True, slots=True)
class Node:
    id: str
    layer: int
    label: str = ""


@dataclass(frozen=True, slots=True)
class Edge:
    source: str
    target: str
    kind: str = "dependency"


@dataclass(frozen=True, slots=True)
class Structure:
    schema: str
    seed: int
    layer_sizes: tuple[int, ...]
    nodes: tuple[Node, ...]
    edges: tuple[Edge, ...]


@dataclass(frozen=True, slots=True)
class StructureProfile:
    max_nodes: int = 512
    max_edges: int = 4096
    max_in_degree: int = 64
    max_out_degree: int = 64
    require_weak_connectivity: bool = True
    require_acyclic: bool = True
    allowed_edge_kinds: tuple[str, ...] = (
        "dependency",
        "sequence",
        "support",
    )


@dataclass(frozen=True, slots=True)
class StructureMetrics:
    node_count: int
    edge_count: int
    component_count: int
    density: float
    maximum_layer: int
    longest_path_edges: int


_SCHEMA = "kaskad.chirva.structure.v1"


def _check_profile(profile: StructureProfile) -> None:
    for field_name in ("max_nodes", "max_edges", "max_in_degree", "max_out_degree"):
        value = getattr(profile, field_name)
        if isinstance(value, bool) or not isinstance(value, int) or value < 1:
            raise ChirvaError(f"profile.{field_name} must be a positive integer")
    if not profile.allowed_edge_kinds:
        raise ChirvaError("profile.allowed_edge_kinds must not be empty")
    if any(not isinstance(kind, str) or not kind.strip() for kind in profile.allowed_edge_kinds):
        raise ChirvaError("profile.allowed_edge_kinds contains an invalid value")
    if len(set(profile.allowed_edge_kinds)) != len(profile.allowed_edge_kinds):
        raise ChirvaError("profile.allowed_edge_kinds contains duplicates")


def _adjacency(nodes: Iterable[Node], edges: Iterable[Edge]):
    directed = {node.id: [] for node in nodes}
    undirected = {node_id: set() for node_id in directed}
    indegree = {node_id: 0 for node_id in directed}
    outdegree = {node_id: 0 for node_id in directed}
    for edge in edges:
        directed[edge.source].append(edge.target)
        undirected[edge.source].add(edge.target)
        undirected[edge.target].add(edge.source)
        indegree[edge.target] += 1
        outdegree[edge.source] += 1
    return directed, undirected, indegree, outdegree


def _component_count(undirected: dict[str, set[str]]) -> int:
    remaining = set(undirected)
    count = 0
    while remaining:
        count += 1
        start = min(remaining)
        queue = [start]
        remaining.remove(start)
        while queue:
            current = queue.pop()
            for neighbour in undirected[current]:
                if neighbour in remaining:
                    remaining.remove(neighbour)
                    queue.append(neighbour)
    return count


def _topological_order(directed: dict[str, list[str]], indegree: dict[str, int]):
    degree = dict(indegree)
    ready = deque(sorted(node_id for node_id, value in degree.items() if value == 0))
    order: list[str] = []
    while ready:
        current = ready.popleft()
        order.append(current)
        for target in sorted(directed[current]):
            degree[target] -= 1
            if degree[target] == 0:
                ready.append(target)
    return order if len(order) == len(degree) else None


def validate_structure(
    structure: Structure,
    profile: StructureProfile = StructureProfile(),
) -> tuple[str, ...]:
    """Return stable validation errors; an empty tuple means the graph is valid."""
    _check_profile(profile)
    errors: list[str] = []
    if not isinstance(structure, Structure):
        return ("structure must be a Chirva Structure instance",)
    if structure.schema != _SCHEMA:
        errors.append("unsupported structure schema")
    if len(structure.nodes) > profile.max_nodes:
        errors.append("node budget exceeded")
    if len(structure.edges) > profile.max_edges:
        errors.append("edge budget exceeded")
    if not structure.nodes:
        errors.append("structure must contain at least one node")

    node_ids: set[str] = set()
    for node in structure.nodes:
        if not isinstance(node.id, str) or not node.id.strip():
            errors.append("node id must be non-empty text")
            continue
        if node.id in node_ids:
            errors.append(f"duplicate node id: {node.id}")
        node_ids.add(node.id)
        if isinstance(node.layer, bool) or not isinstance(node.layer, int) or node.layer < 0:
            errors.append(f"invalid layer for node: {node.id}")
        if not isinstance(node.label, str):
            errors.append(f"invalid label for node: {node.id}")

    seen_edges: set[tuple[str, str]] = set()
    for edge in structure.edges:
        if edge.source not in node_ids or edge.target not in node_ids:
            errors.append(f"dangling edge: {edge.source}->{edge.target}")
            continue
        if edge.source == edge.target:
            errors.append(f"self edge: {edge.source}")
        pair = (edge.source, edge.target)
        if pair in seen_edges:
            errors.append(f"duplicate edge: {edge.source}->{edge.target}")
        seen_edges.add(pair)
        if edge.kind not in profile.allowed_edge_kinds:
            errors.append(f"disallowed edge kind: {edge.kind}")

    if errors:
        return tuple(errors)

    directed, undirected, indegree, outdegree = _adjacency(structure.nodes, structure.edges)
    for node_id in sorted(node_ids):
        if indegree[node_id] > profile.max_in_degree:
            errors.append(f"in-degree budget exceeded: {node_id}")
        if outdegree[node_id] > profile.max_out_degree:
            errors.append(f"out-degree budget exceeded: {node_id}")

    if profile.require_weak_connectivity and _component_count(undirected) != 1:
        errors.append("structure is not weakly connected")
    if profile.require_acyclic and _topological_order(directed, indegree) is None:
        errors.append("directed cycle detected")
    return tuple(errors)


def generate_structure(
    layer_sizes: Iterable[int],
    seed: int,
    profile: StructureProfile = StructureProfile(),
    extra_edge_ratio: float = 0.35,
) -> Structure:
    """Generate a reproducible layered DAG under explicit node/edge budgets."""
    _check_profile(profile)
    sizes = tuple(layer_sizes)
    if not sizes:
        raise ChirvaError("at least one layer is required")
    if any(isinstance(size, bool) or not isinstance(size, int) or size < 1 for size in sizes):
        raise ChirvaError("every layer size must be a positive integer")
    node_count = sum(sizes)
    if node_count > profile.max_nodes:
        raise ChirvaError("node budget exceeded")
    if isinstance(seed, bool) or not isinstance(seed, int):
        raise ChirvaError("seed must be an integer")
    if not isinstance(extra_edge_ratio, (int, float)) or not 0.0 <= extra_edge_ratio <= 1.0:
        raise ChirvaError("extra_edge_ratio must be between 0 and 1")

    nodes: list[Node] = []
    for layer, size in enumerate(sizes):
        for _ in range(size):
            index = len(nodes)
            nodes.append(Node(id=f"chirva-{index:06d}", layer=layer, label=f"Layer {layer + 1}"))

    rng = Random(seed)
    edge_map: dict[tuple[str, str], Edge] = {}

    # A forward chain provides a connected baseline without introducing cycles.
    if profile.require_weak_connectivity:
        for index in range(1, len(nodes)):
            left, right = nodes[index - 1], nodes[index]
            edge_map[(left.id, right.id)] = Edge(left.id, right.id, "sequence")

    offsets: list[int] = []
    current = 0
    for size in sizes:
        offsets.append(current)
        current += size

    for layer_index in range(1, len(sizes)):
        previous_start = offsets[layer_index - 1]
        previous_end = offsets[layer_index]
        current_start = offsets[layer_index]
        current_end = current_start + sizes[layer_index]
        for target_index in range(current_start, current_end):
            target = nodes[target_index]
            candidates = [nodes[index] for index in range(previous_start, previous_end)]
            source = candidates[rng.randrange(len(candidates))]
            edge_map.setdefault((source.id, target.id), Edge(source.id, target.id, "dependency"))

    possible_pairs = [
        (nodes[source_index], nodes[target_index])
        for target_index in range(1, len(nodes))
        for source_index in range(target_index)
        if (nodes[source_index].id, nodes[target_index].id) not in edge_map
    ]
    rng.shuffle(possible_pairs)
    desired_extra = int(round(len(possible_pairs) * float(extra_edge_ratio)))
    capacity = profile.max_edges - len(edge_map)
    if desired_extra > capacity:
        desired_extra = max(0, capacity)
    for source, target in possible_pairs[:desired_extra]:
        edge_map[(source.id, target.id)] = Edge(source.id, target.id, "support")

    edges = tuple(sorted(edge_map.values(), key=lambda edge: (edge.source, edge.target, edge.kind)))
    structure = Structure(
        schema=_SCHEMA,
        seed=seed,
        layer_sizes=sizes,
        nodes=tuple(nodes),
        edges=edges,
    )
    errors = validate_structure(structure, profile)
    if errors:
        raise ChirvaError("; ".join(errors))
    return structure


def structure_metrics(
    structure: Structure,
    profile: StructureProfile = StructureProfile(),
) -> StructureMetrics:
    errors = validate_structure(structure, profile)
    if errors:
        raise ChirvaError("; ".join(errors))
    directed, undirected, indegree, _ = _adjacency(structure.nodes, structure.edges)
    order = _topological_order(directed, indegree)
    assert order is not None
    depths = {node_id: 0 for node_id in order}
    for node_id in order:
        for target in directed[node_id]:
            depths[target] = max(depths[target], depths[node_id] + 1)
    count = len(structure.nodes)
    density = len(structure.edges) / (count * (count - 1)) if count > 1 else 0.0
    return StructureMetrics(
        node_count=count,
        edge_count=len(structure.edges),
        component_count=_component_count(undirected),
        density=density,
        maximum_layer=max(node.layer for node in structure.nodes),
        longest_path_edges=max(depths.values(), default=0),
    )
