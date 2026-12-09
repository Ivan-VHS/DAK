#!/usr/bin/env python3
"""Validate DAK's eight-repository ecosystem mesh without network access."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path, PurePosixPath
from typing import Any, Mapping
from urllib.parse import urlparse

ROOT = Path(__file__).resolve().parents[1]
MESH_PATH = "federation/ivan-vhs-ecosystem-mesh.v1.json"
SCHEMA_PATH = "schemas/ivan-vhs-ecosystem-mesh.v1.schema.json"
REPOSITORY_IDS = {
    "dak": "Ivan-VHS/DAK",
    "reaper": "Ivan-VHS/Reaper",
    "pytyliki": "Ivan-VHS/Pytyliki",
    "oplague": "Ivan-VHS/OPlague",
    "ventusample": "Ivan-VHS/VentuSample",
    "kaskad": "Ivan-VHS/Kaskad",
    "ynifed": "Ivan-VHS/Ynifed",
    "memento": "Ivan-VHS/MEMENTO",
}
LOCAL_SOURCES = {
    "reaper": ("projects/reaper", "projects/reaper/docs/NEXUS_FEDERATION_PROFILE_V1.md"),
    "pytyliki": ("projects/pytyliki", "projects/pytyliki/docs/NEXUS_DIAGNOSTICS_PROFILE_V1.md"),
    "oplague": ("projects/oplague", "projects/oplague/docs/NEXUS_DEVICE_PROFILE_V1.md"),
    "ventusample": ("projects/ventusample", "projects/ventusample/docs/NEXUS_AUDIO_PROFILE_V1.md"),
}
EXTERNAL_PROFILES = {
    "kaskad": (
        "https://github.com/Ivan-VHS/Kaskad/blob/main/docs/DAK_FORMAL_CONTRACTS.md",
        "https://github.com/Ivan-VHS/Kaskad/blob/main/federation/ivan-vhs-ecosystem-mesh-peer.v1.json",
    ),
    "ynifed": (
        "https://github.com/Ivan-VHS/Ynifed/blob/main/docs/IVAN_VHS_EIGHT_REPOSITORY_MESH_V1.md",
        "https://github.com/Ivan-VHS/Ynifed/blob/main/federation/ivan-vhs-ecosystem-mesh-peer.v1.json",
    ),
    "memento": (
        "https://github.com/Ivan-VHS/MEMENTO/blob/main/docs/IVAN_VHS_EIGHT_REPOSITORY_MESH_V1.md",
        "https://github.com/Ivan-VHS/MEMENTO/blob/main/federation/ivan-vhs-ecosystem-mesh-peer.v1.json",
    ),
}
EXPECTED_LINKS = {
    "pytyliki.reaper.c-abi.v1": ("pytyliki", "reaper", "implemented_interoperability"),
    "oplague.reaper.device-snapshot.v1": ("oplague", "reaper", "implemented_interoperability"),
    "dak.reaper.hardware-inventory.v1": ("dak", "reaper", "implemented_interoperability"),
    "oplague.dak.gpu-telemetry.v1": ("oplague", "dak", "policy_adapter_only"),
    "ventusample.reaper.pack.v1": ("ventusample", "reaper", "specified_only"),
    "reaper.dak.system-contract.v1": ("reaper", "dak", "specified_only"),
    "pytyliki.dak.diagnostic-profile.v1": ("pytyliki", "dak", "planned"),
    "oplague.dak.device-evidence.v1": ("oplague", "dak", "planned"),
    "kaskad.dak.mathematical-reference.v1": ("kaskad", "dak", "documentation_reference_only"),
    "ynifed.dak.context-handoff.v1": ("ynifed", "dak", "specified_not_runtime_certified"),
    "memento.dak.rift-workspace.v1": ("memento", "dak", "specified_not_runtime_certified"),
}
LOCAL_LINK_EVIDENCE = {
    "federation/integration-graph.v1.json",
    "federation/unified-flow.v1.json",
    ".migration/profile.v1.json",
    "schemas/hardware-inventory.v1.schema.json",
    "projects/pytyliki/src/interop.h",
    "projects/reaper/reaper/native.py",
    "projects/oplague/schemas/oplage.device-snapshot.v1.schema.json",
    "projects/reaper/reaper/federation.py",
    "projects/reaper/tests/test_federation.py",
    "projects/reaper/reaper/dakos_bridge.py",
    "projects/reaper/tests/test_dakos_bridge.py",
    "projects/oplague/tools/gpu_telemetry_export.py",
    "projects/oplague/docs/GPU_TELEMETRY_BRIDGE_V1.md",
    "projects/ventusample/docs/NEXUS_AUDIO_PROFILE_V1.md",
}
GITHUB_URL = re.compile(r"^https://github\\.com/Ivan-VHS/[A-Za-z0-9_.-]+/blob/main/.+$")


def _safe_local_file(root: Path, value: Any) -> str | None:
    if not isinstance(value, str) or not value:
        return "local evidence path must be non-empty text"
    parsed = PurePosixPath(value)
    if parsed.is_absolute() or "\\\\" in value or any(part in ("", ".", "..") for part in parsed.parts):
        return f"unsafe local evidence path: {value}"
    absolute = (root / Path(*parsed.parts)).resolve()
    base = root.resolve()
    if absolute == base or base not in absolute.parents:
        return f"local evidence escapes repository: {value}"
    if not absolute.is_file():
        return f"local evidence file is missing: {value}"
    return None


def validate_mesh(data: Any, root: Path = ROOT) -> list[str]:
    """Return all mesh consistency errors. This function never contacts peers."""
    errors: list[str] = []
    if not isinstance(data, Mapping):
        return ["mesh registry must be a JSON object"]
    if data.get("schema") != "ivan-vhs.ecosystem-mesh.v1" or data.get("version") != 1:
        errors.append("unsupported ecosystem mesh schema/version")

    coordinator = data.get("coordinator")
    if not isinstance(coordinator, Mapping) or coordinator.get("id") != "dak" or coordinator.get("repository") != REPOSITORY_IDS["dak"]:
        errors.append("DAK must remain the ecosystem coordinator")

    policy = data.get("policy")
    required_policy = {
        "peer_optional": True,
        "cross_repository_runtime_dependencies": False,
        "automatic_peer_build": False,
        "automatic_peer_execution": False,
        "implicit_network_access": False,
        "implicit_privilege_grant": False,
        "kernel_loads_peer_code": False,
        "device_access_default": "read-only",
        "audio_processing_default": "offline",
    }
    if not isinstance(policy, Mapping):
        errors.append("mesh policy must be an object")
    else:
        for field, expected in required_policy.items():
            if policy.get(field) is not expected:
                errors.append(f"policy {field} must be {expected!r}")

    raw_repositories = data.get("repositories")
    if not isinstance(raw_repositories, list):
        errors.append("repositories must be an array")
        repositories: list[Mapping[str, Any]] = []
    else:
        repositories = [item for item in raw_repositories if isinstance(item, Mapping)]
        if len(repositories) != len(raw_repositories):
            errors.append("every repository entry must be an object")

    by_id: dict[str, Mapping[str, Any]] = {}
    for repo in repositories:
        identifier = repo.get("id")
        if not isinstance(identifier, str) or identifier not in REPOSITORY_IDS:
            errors.append(f"unknown repository id: {identifier!r}")
            continue
        if identifier in by_id:
            errors.append(f"duplicate repository id: {identifier}")
        by_id[identifier] = repo
        if repo.get("repository") != REPOSITORY_IDS[identifier]:
            errors.append(f"{identifier}: repository identity mismatch")
        if repo.get("automatic_peer_build") is not False or repo.get("automatic_peer_execution") is not False:
            errors.append(f"{identifier}: automatic peer build/execution must remain disabled")
        source = repo.get("source")
        if not isinstance(source, Mapping):
            errors.append(f"{identifier}: source descriptor must be an object")
            continue
        if identifier == "dak":
            if source.get("kind") != "coordinator" or source.get("path") != ".":
                errors.append("dak: invalid coordinator source descriptor")
            profile_error = _safe_local_file(root, source.get("profile"))
            if profile_error:
                errors.append(f"dak: {profile_error}")
        elif identifier in LOCAL_SOURCES:
            expected_path, expected_profile = LOCAL_SOURCES[identifier]
            if source.get("kind") != "vendored-snapshot" or source.get("path") != expected_path:
                errors.append(f"{identifier}: local snapshot path/kind mismatch")
            if source.get("profile") != expected_profile:
                errors.append(f"{identifier}: peer profile path mismatch")
            if source.get("revision_manifest") != "federation/integration-graph.v1.json":
                errors.append(f"{identifier}: source revision must come from integration-graph.v1.json")
            for field in ("path", "profile"):
                value = source.get(field)
                if not isinstance(value, str) or not value:
                    errors.append(f"{identifier}: source {field} must be non-empty text")
                    continue
                path = (root / value).resolve()
                base = root.resolve()
                if path != base and base not in path.parents:
                    errors.append(f"{identifier}: source {field} escapes repository")
                elif field == "path" and not path.is_dir():
                    errors.append(f"{identifier}: local snapshot directory is missing")
                elif field == "profile" and not path.is_file():
                    errors.append(f"{identifier}: local peer profile is missing")
            if source.get("revision_policy") != "exact-snapshot-pin-in-integration-graph":
                errors.append(f"{identifier}: snapshot revision policy mismatch")
        else:
            expected_profile, expected_peer_profile = EXTERNAL_PROFILES[identifier]
            if source.get("kind") != "external-reference":
                errors.append(f"{identifier}: external peer must remain a reference, not a vendored runtime")
            if source.get("profile_url") != expected_profile or source.get("peer_profile_url") != expected_peer_profile:
                errors.append(f"{identifier}: external peer profile URL mismatch")
            if source.get("revision_policy") != "unpinned-document-reference; not-buildable":
                errors.append(f"{identifier}: external peer must remain unpinned and non-buildable")
            for field in ("profile_url", "peer_profile_url"):
                value = source.get(field)
                if not isinstance(value, str) or not GITHUB_URL.fullmatch(value):
                    errors.append(f"{identifier}: {field} must be an Ivan-VHS GitHub main-branch document URL")

    if set(by_id) != set(REPOSITORY_IDS):
        missing = sorted(set(REPOSITORY_IDS) - set(by_id))
        extra = sorted(set(by_id) - set(REPOSITORY_IDS))
        errors.append(f"repository set mismatch; missing={missing}, extra={extra}")

    raw_links = data.get("links")
    if not isinstance(raw_links, list):
        errors.append("links must be an array")
        links: list[Mapping[str, Any]] = []
    else:
        links = [item for item in raw_links if isinstance(item, Mapping)]
        if len(links) != len(raw_links):
            errors.append("every link entry must be an object")

    by_link: dict[str, Mapping[str, Any]] = {}
    for link in links:
        identifier = link.get("id")
        if not isinstance(identifier, str) or identifier not in EXPECTED_LINKS:
            errors.append(f"unknown link id: {identifier!r}")
            continue
        if identifier in by_link:
            errors.append(f"duplicate link id: {identifier}")
        by_link[identifier] = link
        expected_from, expected_to, expected_status = EXPECTED_LINKS[identifier]
        if link.get("from") != expected_from or link.get("to") != expected_to:
            errors.append(f"{identifier}: link endpoints mismatch")
        if link.get("status") != expected_status:
            errors.append(f"{identifier}: maturity must remain {expected_status}")
        if link.get("from") not in by_id or link.get("to") not in by_id:
            errors.append(f"{identifier}: link endpoint is not registered")
        if link.get("runtime_dependency") is not False:
            errors.append(f"{identifier}: runtime dependency is forbidden")
        if not isinstance(link.get("contract"), str) or not link["contract"].strip():
            errors.append(f"{identifier}: contract identifier is required")
        if not isinstance(link.get("channel"), str) or not link["channel"].strip():
            errors.append(f"{identifier}: exchange channel is required")
        limits = link.get("limits")
        if not isinstance(limits, list) or not limits or not all(isinstance(x, str) and x.strip() for x in limits):
            errors.append(f"{identifier}: explicit limits are required")
        evidence = link.get("evidence")
        if not isinstance(evidence, list) or not evidence:
            errors.append(f"{identifier}: evidence references are required")
            continue
        for item in evidence:
            if not isinstance(item, Mapping):
                errors.append(f"{identifier}: each evidence reference must be an object")
                continue
            if item.get("kind") == "local":
                path = item.get("path")
                if path not in LOCAL_LINK_EVIDENCE and path not in (".migration/profile.v1.json", "federation/unified-flow.v1.json", "federation/integration-graph.v1.json"):
                    errors.append(f"{identifier}: unapproved local evidence path: {path!r}")
                path_error = _safe_local_file(root, path)
                if path_error:
                    errors.append(f"{identifier}: {path_error}")
            elif item.get("kind") == "remote":
                url = item.get("url")
                if not isinstance(url, str) or not GITHUB_URL.fullmatch(url):
                    errors.append(f"{identifier}: remote evidence must be an Ivan-VHS GitHub main-branch document URL")
            else:
                errors.append(f"{identifier}: evidence kind must be local or remote")

    if set(by_link) != set(EXPECTED_LINKS):
        missing = sorted(set(EXPECTED_LINKS) - set(by_link))
        extra = sorted(set(by_link) - set(EXPECTED_LINKS))
        errors.append(f"link set mismatch; missing={missing}, extra={extra}")

    # Pin provenance is maintained by the existing four-peer integration graph.
    try:
        graph = json.loads((root / "federation/integration-graph.v1.json").read_text(encoding="utf-8"))
        graph_projects = {item.get("id"): item for item in graph.get("projects", []) if isinstance(item, Mapping)}
        for identifier, (path, _) in LOCAL_SOURCES.items():
            item = graph_projects.get(identifier)
            if not isinstance(item, Mapping) or item.get("path") != path or not re.fullmatch(r"[0-9a-f]{40}", str(item.get("pinned_commit", ""))):
                errors.append(f"{identifier}: exact source snapshot pin is missing from integration graph")
    except (OSError, json.JSONDecodeError, AttributeError):
        errors.append("cannot read the source pin manifest federation/integration-graph.v1.json")

    return errors


def validate_repository(root: Path = ROOT) -> list[str]:
    try:
        mesh = json.loads((root / MESH_PATH).read_text(encoding="utf-8"))
        schema = json.loads((root / SCHEMA_PATH).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        return [f"cannot read mesh or schema: {error}"]
    errors = validate_mesh(mesh, root)
    if schema.get("$id") != "https://github.com/Ivan-VHS/DAK/blob/main/" + SCHEMA_PATH:
        errors.append("mesh JSON Schema $id does not match its canonical repository path")
    if schema.get("properties", {}).get("schema", {}).get("const") != mesh.get("schema"):
        errors.append("mesh JSON Schema identifier does not match the registry")
    if schema.get("properties", {}).get("version", {}).get("const") != mesh.get("version"):
        errors.append("mesh JSON Schema version does not match the registry")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="emit machine-readable validation output")
    args = parser.parse_args()
    errors = validate_repository()
    if args.json:
        print(json.dumps({"schema": "dak.ecosystem-mesh-validation.v1", "valid": not errors, "errors": errors}, indent=2))
    elif errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
    else:
        print("DAK eight-repository ecosystem mesh: validated")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
