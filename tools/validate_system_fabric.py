#!/usr/bin/env python3
"""Validate the DAK-local Mora System Fabric manifest."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "control-center" / "system-fabric.v1.json"
SCHEMA = "ivhs.mora-system-fabric.v1"
STATUSES = {"primary", "host", "partial", "docs", "tool"}
ROUTES = {"home", "system", "applications"}
REPOSITORY = re.compile(r"^Ivan-VHS/[A-Za-z0-9_.-]+$")


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError("duplicate JSON key: " + key)
        result[key] = value
    return result


def required_text(value, label):
    if not isinstance(value, str) or not value.strip():
        raise ValueError(label + " must be a non-empty string")
    return value


def safe_repo_path(root: Path, value: str, label: str) -> Path:
    required_text(value, label)
    if "\\" in value or "\x00" in value or value.startswith("/"):
        raise ValueError(label + " must be a repository-relative path")
    parts = value.split("/")
    if any(part in ("", ".", "..") or ":" in part for part in parts):
        raise ValueError(label + " contains an unsafe path segment")

    repository_root = root.resolve()
    candidate = root.joinpath(*parts).resolve()
    if candidate != repository_root and repository_root not in candidate.parents:
        raise ValueError(label + " resolves outside the repository")
    if not candidate.exists():
        raise ValueError(label + " does not exist: " + value)
    return candidate


def validate_fabric(data, root: Path = ROOT):
    if not isinstance(data, dict):
        raise ValueError("manifest root must be an object")
    if data.get("schema") != SCHEMA or data.get("version") != 1:
        raise ValueError("unsupported System Fabric schema or version")
    for field in ("product", "surface", "runtime_posture", "runtime_statement"):
        required_text(data.get(field), field)
    if data["product"] != "DAK":
        raise ValueError("manifest product must be DAK")
    if data["runtime_posture"] != "host-workbench":
        raise ValueError("runtime_posture must not overstate native-session readiness")

    spine = data.get("spine")
    edges = data.get("edges")
    workbenches = data.get("workbenches")
    guardrails = data.get("guardrails")
    if not isinstance(spine, list) or len(spine) < 2:
        raise ValueError("spine must contain at least two stages")
    if not isinstance(edges, list) or len(edges) != len(spine) - 1:
        raise ValueError("edges must join every adjacent spine stage")
    if not isinstance(workbenches, list):
        raise ValueError("workbenches must be an array")
    if not isinstance(guardrails, list) or not guardrails:
        raise ValueError("guardrails must be a non-empty array")

    node_ids = []
    for index, node in enumerate(spine):
        prefix = "spine[" + str(index) + "]"
        if not isinstance(node, dict):
            raise ValueError(prefix + " must be an object")
        node_id = required_text(node.get("id"), prefix + ".id")
        if node_id in node_ids:
            raise ValueError("duplicate spine id: " + node_id)
        node_ids.append(node_id)
        for field in ("index", "name", "role"):
            required_text(node.get(field), prefix + "." + field)
        safe_repo_path(root, node.get("path"), prefix + ".path")
        if node.get("status") not in STATUSES:
            raise ValueError(prefix + ".status is not recognized")
        if node.get("route") not in ROUTES:
            raise ValueError(prefix + ".route is not recognized")

    seen_edges = set()
    for index, edge in enumerate(edges):
        prefix = "edges[" + str(index) + "]"
        if not isinstance(edge, dict):
            raise ValueError(prefix + " must be an object")
        source = required_text(edge.get("from"), prefix + ".from")
        target = required_text(edge.get("to"), prefix + ".to")
        if source not in node_ids or target not in node_ids or source == target:
            raise ValueError(prefix + " references an unknown or identical endpoint")
        if (source, target) in seen_edges:
            raise ValueError("duplicate edge: " + source + " -> " + target)
        seen_edges.add((source, target))
        if source != node_ids[index] or target != node_ids[index + 1]:
            raise ValueError("edges must preserve the declared spine order")
        required_text(edge.get("label"), prefix + ".label")
        required_text(edge.get("contract"), prefix + ".contract")

    peer_ids = set()
    for index, peer in enumerate(workbenches):
        prefix = "workbenches[" + str(index) + "]"
        if not isinstance(peer, dict):
            raise ValueError(prefix + " must be an object")
        peer_id = required_text(peer.get("id"), prefix + ".id")
        if peer_id in peer_ids:
            raise ValueError("duplicate workbench id: " + peer_id)
        peer_ids.add(peer_id)
        for field in ("name", "role", "boundary"):
            required_text(peer.get(field), prefix + "." + field)
        safe_repo_path(root, peer.get("path"), prefix + ".path")
        repository = required_text(peer.get("repository"), prefix + ".repository")
        if not REPOSITORY.fullmatch(repository):
            raise ValueError(prefix + ".repository is not an Ivan-VHS repository")
        repository_url = required_text(peer.get("repository_url"), prefix + ".repository_url")
        parsed = urlsplit(repository_url)
        expected_url = "https://github.com/" + repository
        if (
            parsed.scheme != "https"
            or parsed.netloc != "github.com"
            or parsed.path.rstrip("/") != "/" + repository
            or parsed.query
            or parsed.fragment
            or repository_url.rstrip("/") != expected_url
        ):
            raise ValueError(prefix + ".repository_url must be the exact HTTPS repository URL")

    for index, rule in enumerate(guardrails):
        required_text(rule, "guardrails[" + str(index) + "]")

    return {
        "spine_nodes": len(spine),
        "edges": len(edges),
        "workbenches": len(workbenches),
    }


def main() -> int:
    try:
        data = json.loads(
            MANIFEST.read_text(encoding="utf-8"),
            object_pairs_hook=unique_object,
        )
        result = validate_fabric(data)
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print("Mora System Fabric ERROR: " + str(error), file=sys.stderr)
        return 1

    print(
        "Mora System Fabric OK: {spine_nodes} stages · {edges} links · "
        "{workbenches} workbenches.".format(**result)
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
