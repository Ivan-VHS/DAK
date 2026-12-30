"""Deterministic, evidence-gated composition of reusable driver components.

This module composes metadata only. It never loads, installs, extracts, or
executes driver payloads. Compatibility is deliberately stricter than a
hardware-ID candidate match.
"""
from __future__ import annotations

from collections import defaultdict, deque
from collections.abc import Mapping, Sequence
from typing import Any

SCHEMA = "oplage.modular-driver-bundle"
VERSION = 1
MAX_COMPONENTS = 4096
_REQUIRED = ("component_id", "role", "abi", "architecture", "bus", "digest")


class CompositionError(ValueError):
    """Invalid component metadata or an unsafe composition request."""


def _text(record: Mapping[str, Any], key: str, limit: int = 256) -> str:
    value = record.get(key)
    if not isinstance(value, str) or not value.strip() or len(value) > limit:
        raise CompositionError(f"{key} must be non-empty text up to {limit} characters")
    return value.strip()


def validate_component(component: Mapping[str, Any]) -> dict[str, Any]:
    if not isinstance(component, Mapping):
        raise CompositionError("component must be an object")
    result = {key: _text(component, key, 512 if key == "digest" else 256) for key in _REQUIRED}
    if result["role"] not in {"core", "bus", "device", "protocol", "feature"}:
        raise CompositionError("unsupported component role")
    digest = result["digest"].lower()
    if len(digest) != 64 or any(ch not in "0123456789abcdef" for ch in digest):
        raise CompositionError("digest must be a SHA-256 hex string")
    result["digest"] = digest
    result["requires"] = sorted(set(_string_list(component.get("requires", []), "requires")))
    result["provides"] = sorted(set(_string_list(component.get("provides", []), "provides")))
    result["replaces"] = sorted(set(_string_list(component.get("replaces", []), "replaces")))
    result["source"] = _text(component, "source", 1024) if component.get("source") else "unknown"
    result["trust"] = component.get("trust", "unknown")
    if result["trust"] not in {"verified", "unverified", "revoked", "unknown"}:
        raise CompositionError("invalid trust state")
    result["evidence"] = sorted(set(_string_list(component.get("evidence", []), "evidence")))
    return result


def _string_list(value: Any, label: str) -> list[str]:
    if not isinstance(value, (list, tuple)) or len(value) > 256:
        raise CompositionError(f"{label} must be a list with at most 256 entries")
    if any(not isinstance(item, str) or not item.strip() or len(item) > 256 for item in value):
        raise CompositionError(f"{label} contains an invalid value")
    return [item.strip() for item in value]


def _compatible(component: Mapping[str, Any], target: Mapping[str, str]) -> tuple[bool, str]:
    for field in ("abi", "architecture", "bus"):
        wanted = target.get(field)
        actual = component[field]
        if not isinstance(wanted, str) or not wanted:
            return False, f"target-{field}-unknown"
        if actual not in {wanted, "any"}:
            return False, f"{field}-mismatch"
    if component["trust"] != "verified":
        return False, f"trust-{component['trust']}"
    return True, "exact-contract-match"


def compose_bundle(
    components: Sequence[Mapping[str, Any]],
    target: Mapping[str, str],
    required_roles: Sequence[str],
    *,
    current: Sequence[str] = (),
) -> dict[str, Any]:
    """Select verified compatible components and report minimal replacement.

    Existing digest IDs are retained only when their component still passes
    every target gate. A missing role or capability remains unresolved.
    """
    if not isinstance(components, (list, tuple)) or len(components) > MAX_COMPONENTS:
        raise CompositionError(f"components must contain at most {MAX_COMPONENTS} records")
    normalized = [validate_component(item) for item in components]
    by_id: dict[str, dict[str, Any]] = {}
    for item in normalized:
        key = item["component_id"]
        if key in by_id:
            raise CompositionError(f"duplicate component_id: {key}")
        by_id[key] = item

    current_ids = set(_string_list(list(current), "current"))
    required = _string_list(list(required_roles), "required_roles")
    eligible: dict[str, list[dict[str, Any]]] = defaultdict(list)
    rejected: list[dict[str, str]] = []
    for item in normalized:
        ok, reason = _compatible(item, target)
        if ok:
            eligible[item["role"]].append(item)
        else:
            rejected.append({"component_id": item["component_id"], "reason": reason})

    selected: list[dict[str, Any]] = []
    unresolved: list[str] = []
    for role in required:
        candidates = sorted(eligible.get(role, []), key=lambda item: (item["component_id"], item["digest"]))
        if not candidates:
            unresolved.append(role)
            continue
        existing = next((item for item in candidates if item["component_id"] in current_ids), None)
        selected.append(existing or candidates[0])

    selected_ids = {item["component_id"] for item in selected}
    capabilities = {cap for item in selected for cap in item["provides"]}
    required_capabilities = {
        cap for item in selected for cap in item["requires"]
    }
    missing_capabilities = sorted(required_capabilities - capabilities)
    selected, cycle = _dependency_order(selected)
    if cycle:
        unresolved.append("dependency-cycle")
    if missing_capabilities:
        unresolved.extend(f"capability:{item}" for item in missing_capabilities)

    retained = sorted(current_ids & selected_ids)
    replaced = sorted(current_ids - selected_ids)
    added = sorted(selected_ids - current_ids)
    ready = not unresolved and all(item["trust"] == "verified" for item in selected)
    return {
        "schema": SCHEMA,
        "version": VERSION,
        "target": {key: target.get(key, "unknown") for key in ("abi", "architecture", "bus")},
        "status": "composition-ready" if ready else "review-required",
        "selected": selected,
        "retained": retained,
        "replaced": replaced,
        "added": added,
        "unresolved": sorted(set(unresolved)),
        "rejected": sorted(rejected, key=lambda row: row["component_id"]),
        "side_effects": {"payload_loaded": False, "driver_installed": False, "system_modified": False},
    }


def _dependency_order(items: list[dict[str, Any]]) -> tuple[list[dict[str, Any]], bool]:
    providers = {cap: item["component_id"] for item in items for cap in item["provides"]}
    by_id = {item["component_id"]: item for item in items}
    outgoing: dict[str, set[str]] = {key: set() for key in by_id}
    indegree = {key: 0 for key in by_id}
    for item in items:
        for capability in item["requires"]:
            provider = providers.get(capability)
            if provider and item["component_id"] not in outgoing[provider]:
                outgoing[provider].add(item["component_id"])
                indegree[item["component_id"]] += 1
    ready = deque(sorted(key for key, degree in indegree.items() if degree == 0))
    ordered: list[dict[str, Any]] = []
    while ready:
        key = ready.popleft()
        ordered.append(by_id[key])
        for child in sorted(outgoing[key]):
            indegree[child] -= 1
            if indegree[child] == 0:
                ready.append(child)
    return ordered, len(ordered) != len(items)
