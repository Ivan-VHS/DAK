#!/usr/bin/env python3
"""Evidence-first Ivan-VHS ecosystem catalog, dependency graph and release gate.

This is repository tooling only. It does not build, execute, install, publish or
modify peer repositories. GitHub API data is captured at exact commit SHAs.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import re
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping, Sequence

API = "https://api.github.com"
OWNER = "Ivan-VHS"
HEX40 = re.compile(r"^[0-9a-f]{40}$")
SEMVER = re.compile(r"^v?(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-([0-9A-Za-z.-]+))?(?:\+[0-9A-Za-z.-]+)?$")
RELEASE_ID = re.compile(r"^IVHS-(20[0-9]{2})\.(0[1-9]|1[0-2])\.(0|[1-9][0-9]*)$")
DEFAULT_ROOT = Path(__file__).resolve().parents[1]
POLICY_PATH = Path("federation/ivhs-release-policy.v1.json")
MIGRATION_PATH = Path("federation/ivhs-migration-registry.v1.json")


class ReleaseError(RuntimeError):
    """Invalid release input or incomplete authoritative evidence."""


class GitHubAPI:
    """Small bounded GitHub REST client with pagination and injectable transport."""

    def __init__(self, token: str | None = None, timeout: int = 20, retries: int = 2):
        self.token = token or os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
        self.timeout = timeout
        self.retries = retries

    def get(self, url: str) -> tuple[Any, Mapping[str, str]]:
        if not url.startswith(API + "/"):
            raise ReleaseError("only api.github.com repository endpoints are permitted")
        headers = {
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2022-11-28",
            "User-Agent": "ivhs-ecosystem-release-orchestrator/1.0",
        }
        if self.token:
            headers["Authorization"] = "Bearer " + self.token
        request = urllib.request.Request(url, headers=headers, method="GET")
        last_error: Exception | None = None
        for attempt in range(self.retries + 1):
            try:
                with urllib.request.urlopen(request, timeout=self.timeout) as response:
                    payload = response.read(20 * 1024 * 1024 + 1)
                    if len(payload) > 20 * 1024 * 1024:
                        raise ReleaseError("GitHub API response exceeds the 20 MiB safety limit")
                    return json.loads(payload.decode("utf-8")), dict(response.headers.items())
            except urllib.error.HTTPError as error:
                if error.code == 404:
                    return None, dict(error.headers.items())
                if error.code in (403, 429) and attempt < self.retries:
                    retry_after = error.headers.get("Retry-After")
                    delay = min(10, int(retry_after)) if retry_after and retry_after.isdigit() else 2 ** attempt
                    time.sleep(delay)
                    last_error = error
                    continue
                detail = error.read(4000).decode("utf-8", "replace")
                raise ReleaseError(f"GitHub API HTTP {error.code} for {url}: {detail}") from error
            except (urllib.error.URLError, TimeoutError, UnicodeDecodeError, json.JSONDecodeError) as error:
                last_error = error
                if attempt < self.retries:
                    time.sleep(2 ** attempt)
                    continue
                break
        raise ReleaseError(f"GitHub API request failed for {url}: {last_error}")

    def paginate(self, url: str, max_pages: int = 20) -> list[Any]:
        values: list[Any] = []
        current: str | None = url
        pages = 0
        while current:
            pages += 1
            if pages > max_pages:
                raise ReleaseError(f"pagination exceeded configured maximum ({max_pages})")
            payload, headers = self.get(current)
            if payload is None:
                break
            if not isinstance(payload, list):
                raise ReleaseError(f"expected a JSON array from {current}")
            values.extend(payload)
            if len(values) > 5000:
                raise ReleaseError("repository inventory exceeded the 5000-item safety limit")
            current = _next_link(headers.get("Link", ""))
        return values


def _paginate_check_runs(client: GitHubAPI, url: str, max_pages: int = 20) -> list[Any]:
    result: list[Any] = []
    current: str | None = url
    pages = 0
    while current:
        pages += 1
        if pages > max_pages:
            raise ReleaseError("check-run pagination exceeded configured maximum")
        payload, headers = client.get(current)
        if payload is None:
            break
        if not isinstance(payload, dict) or not isinstance(payload.get("check_runs"), list):
            raise ReleaseError("GitHub check-runs endpoint returned an invalid response")
        result.extend(payload["check_runs"])
        if len(result) > 5000:
            raise ReleaseError("check-run inventory exceeded the safety limit")
        current = _next_link(headers.get("Link", ""))
    return result


def _next_link(header: str) -> str | None:
    for part in header.split(","):
        match = re.search(r"<([^>]+)>\s*;\s*rel=\"next\"", part)
        if match:
            return match.group(1)
    return None


def _utc_now() -> str:
    return datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


def _canonical_sha256(value: Any) -> str:
    payload = json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(payload).hexdigest()


def _safe_repo_path(path: Any) -> bool:
    if not isinstance(path, str) or not path or path.startswith("/") or "\\" in path:
        return False
    parts = path.split("/")
    return all(part not in ("", ".", "..") for part in parts)


def _decode_content(payload: Any) -> str | None:
    if not isinstance(payload, dict):
        return None
    if payload.get("encoding") != "base64" or not isinstance(payload.get("content"), str):
        return None
    try:
        compact = "".join(payload["content"].split())
        return base64.b64decode(compact, validate=True).decode("utf-8")
    except (ValueError, UnicodeDecodeError):
        return None


def _project_id(contract: Mapping[str, Any] | None, full_name: str, override: Mapping[str, Any]) -> str:
    project = (contract or {}).get("project")
    value = project.get("id") if isinstance(project, dict) else None
    value = value or override.get("project_id") or full_name.split("/", 1)[-1].lower()
    normalized = re.sub(r"[^a-z0-9-]+", "-", str(value).lower()).strip("-")
    return normalized or full_name.split("/", 1)[-1].lower()


def _version_parts(value: Any) -> tuple[int, int, int, str] | None:
    if not isinstance(value, str):
        return None
    match = SEMVER.fullmatch(value.strip())
    if not match:
        return None
    return int(match.group(1)), int(match.group(2)), int(match.group(3)), match.group(4) or ""


def _select_version(
    tags: Sequence[Any],
    contract: Mapping[str, Any] | None,
    override: Mapping[str, Any],
    policy: Mapping[str, Any],
    head_commit: str,
) -> dict[str, Any]:
    candidates: list[tuple[tuple[int, int, int, str], str, str, str]] = []
    project = (contract or {}).get("project", {})
    declared = project.get("version") if isinstance(project, dict) else None
    if isinstance(declared, str) and _version_parts(declared):
        candidates.append((_version_parts(declared), declared, "project-contract", head_commit))
    source_path = override.get("version_source")
    if isinstance(source_path, str):
        version_value = override.get("resolved_version")
        if isinstance(version_value, str) and _version_parts(version_value):
            candidates.append((_version_parts(version_value), version_value, source_path, head_commit))
    semver_tags_seen = False
    for item in tags:
        name = item.get("name") if isinstance(item, dict) else None
        parts = _version_parts(name)
        if not parts:
            continue
        semver_tags_seen = True
        tag_commit = ((item.get("commit") or {}).get("sha") if isinstance(item, dict) else None)
        # A tag is usable only when it identifies the exact commit being released.
        # This prevents combining a stale tag's version with a newer default-branch tree.
        if isinstance(tag_commit, str) and tag_commit == head_commit:
            candidates.append((parts, name, "git-tag", tag_commit))
    if not candidates:
        return {"value": None, "source": None, "status": "stale-tags-only" if semver_tags_seen else "missing", "commit_sha": None}
    allow_prerelease = bool(policy.get("allow_prerelease_component_versions", False))
    eligible = [item for item in candidates if allow_prerelease or not item[0][3]]
    if not eligible:
        return {"value": None, "source": None, "status": "prerelease-only", "commit_sha": None}
    selected = max(eligible, key=lambda item: (item[0][0], item[0][1], item[0][2], bool(item[0][3]), item[0][3]))
    return {"value": selected[1].lstrip("v"), "source": selected[2], "status": "confirmed", "commit_sha": selected[3]}


def _check_summary(check_runs: Sequence[Any], policy: Mapping[str, Any], expected_commit: str | None = None) -> dict[str, Any]:
    allowed = set(policy.get("allowed_check_conclusions", ["success", "neutral", "skipped"]))
    # GitHub exposes previous rerun attempts for the same check name. Only the
    # newest attempt is authoritative; independent matrix jobs retain distinct names.
    latest: dict[str, Mapping[str, Any]] = {}
    for run in check_runs:
        if not isinstance(run, dict):
            continue
        name = str(run.get("name") or "unnamed-check")
        stamp = str(run.get("started_at") or run.get("created_at") or run.get("id") or "")
        previous = latest.get(name)
        previous_stamp = str((previous or {}).get("started_at") or (previous or {}).get("created_at") or (previous or {}).get("id") or "")
        if previous is None or stamp >= previous_stamp:
            latest[name] = run
    pending = []
    failures = []
    successes = []
    names: list[str] = []
    evidence_runs = []
    mismatched = []
    for name, run in sorted(latest.items()):
        names.append(name)
        status = run.get("status")
        conclusion = run.get("conclusion")
        head_sha = run.get("head_sha")
        if expected_commit and head_sha != expected_commit:
            mismatched.append({"name": name, "head_sha": head_sha})
        evidence_runs.append({
            "id": run.get("id"), "name": name, "status": status,
            "conclusion": conclusion, "head_sha": head_sha,
            "started_at": run.get("started_at"), "completed_at": run.get("completed_at"),
            "html_url": run.get("html_url"),
        })
        if status != "completed":
            pending.append({"name": name, "status": status})
        elif conclusion not in allowed:
            failures.append({"name": name, "conclusion": conclusion})
        elif conclusion == "success":
            successes.append(name)
    minimum = int(policy.get("minimum_successful_check_runs", 1))
    if mismatched:
        state = "mismatched-sha"
    elif pending:
        state = "pending"
    elif failures:
        state = "failed"
    elif len(successes) < minimum:
        state = "unknown"
    else:
        state = "passed"
    return {
        "status": state,
        "total": len(check_runs),
        "successful": len(successes),
        "pending": pending,
        "failures": failures,
        "successful_names": sorted(set(successes)),
        "observed_names": sorted(set(names)),
        "mismatched_sha": mismatched,
        "runs": evidence_runs,
    }


def _collect_evidence_paths(contract: Mapping[str, Any] | None) -> list[str]:
    if not isinstance(contract, Mapping):
        return []
    found: set[str] = set()
    for collection_name in ("capabilities", "interfaces", "integrations"):
        collection = contract.get(collection_name, [])
        if not isinstance(collection, list):
            continue
        for item in collection:
            if not isinstance(item, dict):
                continue
            evidence = item.get("evidence", [])
            if isinstance(evidence, list):
                for path in evidence:
                    if isinstance(path, str) and _safe_repo_path(path):
                        found.add(path)
    return sorted(found)


def _fetch_file_json(client: GitHubAPI, full_name: str, path: str, ref: str) -> tuple[Any | None, str | None]:
    encoded = urllib.parse.quote(path, safe="/")
    url = f"{API}/repos/{full_name}/contents/{encoded}?ref={urllib.parse.quote(ref, safe='')}"
    payload, _ = client.get(url)
    if payload is None:
        return None, None
    raw = _decode_content(payload)
    if raw is None:
        raise ReleaseError(f"cannot decode {full_name}:{path} at {ref}")
    try:
        return json.loads(raw), payload.get("sha")
    except json.JSONDecodeError as error:
        raise ReleaseError(f"invalid JSON in {full_name}:{path} at {ref}: {error}") from error


def discover_catalog(client: GitHubAPI, policy: Mapping[str, Any]) -> dict[str, Any]:
    owner = str(policy.get("owner") or OWNER)
    max_pages = int(policy.get("max_repository_pages", 20))
    repositories = client.paginate(f"{API}/users/{urllib.parse.quote(owner)}/repos?per_page=100&type=owner&sort=full_name", max_pages=max_pages)
    overrides = policy.get("repository_overrides", {})
    if not isinstance(overrides, dict):
        raise ReleaseError("repository_overrides must be an object")
    normalized: list[dict[str, Any]] = []
    for metadata in sorted(repositories, key=lambda row: str(row.get("full_name", "")).casefold()):
        if not isinstance(metadata, dict):
            continue
        repo_owner = (metadata.get("owner") or {}).get("login")
        if str(repo_owner).casefold() != owner.casefold():
            continue
        full_name = metadata.get("full_name")
        branch = metadata.get("default_branch")
        if not isinstance(full_name, str) or not isinstance(branch, str) or not branch:
            continue
        if full_name in set(policy.get("excluded_repositories", [])):
            continue
        override = overrides.get(full_name, {})
        if not isinstance(override, dict):
            override = {}
        repo_api = f"{API}/repos/{full_name}"
        commit_payload, _ = client.get(f"{repo_api}/commits/{urllib.parse.quote(branch, safe='')}")
        commit_sha = commit_payload.get("sha") if isinstance(commit_payload, dict) else None
        if not isinstance(commit_sha, str) or not HEX40.fullmatch(commit_sha):
            normalized.append({
                "id": _project_id(None, full_name, override), "full_name": full_name,
                "default_branch": branch, "commit_sha": None, "catalog_status": "commit-unavailable",
                "archived": bool(metadata.get("archived")), "private": bool(metadata.get("private")),
                "visibility": metadata.get("visibility"), "html_url": metadata.get("html_url"),
            })
            continue
        tree_payload, _ = client.get(f"{repo_api}/git/trees/{commit_sha}?recursive=1")
        tree_rows = tree_payload.get("tree", []) if isinstance(tree_payload, dict) else []
        tree_paths = {row.get("path") for row in tree_rows if isinstance(row, dict) and isinstance(row.get("path"), str)}
        tree_truncated = bool(tree_payload.get("truncated")) if isinstance(tree_payload, dict) else True
        contract_source = str(override.get("contract_source") or "project-contract.json")
        contract, contract_sha = _fetch_file_json(client, full_name, contract_source, commit_sha)
        contract_status = "missing" if contract is None else "present"
        if contract is not None and not isinstance(contract, dict):
            contract_status = "invalid"
        if override.get("contract_mode") == "policy-only":
            contract_status = "policy-only"
        elif isinstance(contract, dict) and contract.get("schema") == "unified.project-contract.v1":
            contract_status = "standard-v1"
        elif isinstance(contract, dict) and contract.get("schema_version"):
            contract_status = "custom"
        elif isinstance(contract, dict) and contract_status == "present":
            contract_status = "unrecognized"
        evidence_paths = _collect_evidence_paths(contract if isinstance(contract, dict) else None)
        missing_evidence = [] if tree_truncated else [path for path in evidence_paths if path not in tree_paths]
        tags = client.paginate(f"{repo_api}/tags?per_page=100", max_pages=max_pages)
        resolved_override = dict(override)
        version_source = override.get("version_source")
        if isinstance(version_source, str):
            version_doc, _ = _fetch_file_json(client, full_name, version_source, commit_sha)
            if isinstance(version_doc, dict):
                version_value: Any = version_doc
                pointer = override.get("version_pointer", "version")
                if isinstance(pointer, str):
                    for part in pointer.split("."):
                        version_value = version_value.get(part) if isinstance(version_value, dict) else None
                resolved_override["resolved_version"] = version_value
        version = _select_version(tags, contract if isinstance(contract, dict) else None, resolved_override, policy, commit_sha)
        check_runs = _paginate_check_runs(client, f"{repo_api}/commits/{commit_sha}/check-runs?per_page=100&page=1")
        checks = _check_summary(check_runs, policy, commit_sha)
        contract_project = contract.get("project", {}) if isinstance(contract, dict) else {}
        project_name = contract_project.get("name") if isinstance(contract_project, dict) else None
        scope_boundary = contract.get("scope_boundary", []) if isinstance(contract, dict) else []
        dependency_scope = override.get("dependency_scope")
        if not dependency_scope and isinstance(scope_boundary, list) and "cross_repository_relationships_are_mathematical_only" in scope_boundary:
            dependency_scope = "mathematical-only"
        if not dependency_scope:
            dependency_scope = "runtime-and-contracts"
        normalized.append({
            "id": _project_id(contract if isinstance(contract, dict) else None, full_name, override),
            "full_name": full_name,
            "name": metadata.get("name"),
            "display_name": project_name or metadata.get("name"),
            "html_url": metadata.get("html_url"),
            "default_branch": branch,
            "commit_sha": commit_sha,
            "tree_sha": (tree_payload or {}).get("sha") if isinstance(tree_payload, dict) else None,
            "tree_complete": not tree_truncated,
            "tree_path_count": len(tree_paths),
            "tree_paths": sorted(tree_paths) if not tree_truncated else [],
            "catalog_status": "complete" if not tree_truncated else "tree-truncated",
            "archived": bool(metadata.get("archived")),
            "private": bool(metadata.get("private")),
            "visibility": metadata.get("visibility"),
            "pushed_at": metadata.get("pushed_at"),
            "contract": {
                "status": contract_status,
                "source": contract_source if contract is not None else None,
                "sha": contract_sha,
                "schema": (contract or {}).get("schema") if isinstance(contract, dict) else None,
                "project_id": (contract_project.get("id") if isinstance(contract_project, dict) else None) or override.get("project_id"),
                "summary": (contract_project.get("summary") if isinstance(contract_project, dict) else None) or (contract_project.get("mission") if isinstance(contract_project, dict) else None),
                "interfaces": (contract.get("interfaces", []) if isinstance(contract, dict) and isinstance(contract.get("interfaces", []), list) else []),
                "integrations": (contract.get("integrations", []) if isinstance(contract, dict) and isinstance(contract.get("integrations", []), list) else []),
                "evidence_paths": evidence_paths,
                "missing_evidence_paths": missing_evidence,
                "scope_boundary": scope_boundary if isinstance(scope_boundary, list) else [],
            },
            "version": {**version, "kind": override.get("version_kind", "repository")},
            "checks": checks,
            "release_role": override.get("role", "independent-component"),
            "dependency_scope": dependency_scope,
            "release_participant": override.get("release_participant", True),
        })
    ids = [row["id"] for row in normalized]
    duplicates = sorted({value for value in ids if ids.count(value) > 1})
    return {
        "schema": "ivhs.repository-catalog.v1",
        "owner": owner,
        "generated_at": _utc_now(),
        "discovery_source": "GitHub REST API /users/{owner}/repos",
        "inventory_scope": "repositories visible to the authenticated GitHub API identity; private-repository completeness is not asserted",
        "repository_count": len(normalized),
        "duplicate_ids": duplicates,
        "repositories": normalized,
    }


def _repo_lookup(catalog: Mapping[str, Any]) -> dict[str, Mapping[str, Any]]:
    return {row["id"]: row for row in catalog.get("repositories", []) if isinstance(row, dict) and isinstance(row.get("id"), str)}


def _target_id(value: Any, lookup: Mapping[str, Mapping[str, Any]]) -> str | None:
    if not isinstance(value, str) or not value.strip():
        return None
    text = value.strip()
    if text in lookup:
        return text
    low = text.casefold()
    for project_id, row in lookup.items():
        if str(row.get("full_name", "")).casefold() == low or str(row.get("name", "")).casefold() == low:
            return project_id
        if project_id.casefold() == low:
            return project_id
    return re.sub(r"[^a-z0-9-]+", "-", text.lower()).strip("-")


def _interface_direction(repo: Mapping[str, Any], interface_id: str) -> str | None:
    contract = repo.get("contract", {})
    for interface in contract.get("interfaces", []) if isinstance(contract, dict) else []:
        if isinstance(interface, dict) and interface.get("id") == interface_id:
            return interface.get("direction")
    return None


def _interface_evidence(repo: Mapping[str, Any], interface_id: str) -> list[str]:
    contract = repo.get("contract", {})
    found: set[str] = set()
    for key in ("interfaces", "capabilities"):
        for item in contract.get(key, []) if isinstance(contract, dict) else []:
            if isinstance(item, dict) and item.get("id") == interface_id:
                evidence = item.get("evidence", [])
                if isinstance(evidence, list):
                    found.update(path for path in evidence if isinstance(path, str) and _safe_repo_path(path))
    return sorted(found)


def build_dependency_graph(catalog: Mapping[str, Any], host_graph: Mapping[str, Any] | None = None) -> dict[str, Any]:
    lookup = _repo_lookup(catalog)
    edges: dict[tuple[str, str, str], dict[str, Any]] = {}
    for repo_id, repo in lookup.items():
        if repo.get("dependency_scope") == "mathematical-only":
            continue
        contract = repo.get("contract", {})
        integrations = contract.get("integrations", []) if isinstance(contract, dict) else []
        if not isinstance(integrations, list):
            continue
        for index, item in enumerate(integrations):
            if not isinstance(item, dict):
                continue
            interface_id = item.get("interface")
            if not isinstance(interface_id, str) or not interface_id:
                continue
            target_value = item.get("project") or item.get("peer") or item.get("repository")
            target_id = _target_id(target_value, lookup)
            if not target_id or target_id not in lookup or target_id == repo_id:
                continue
            mode = str(item.get("mode") or item.get("transport") or "unspecified")
            status = str(item.get("status") or "unspecified")
            local_direction = _interface_direction(repo, interface_id)
            target_direction = _interface_direction(lookup[target_id], interface_id)
            shared = "shared-contract" in mode or local_direction == "both" and target_direction == "both"
            if shared:
                source, target, direction, kind = sorted((repo_id, target_id))[0], sorted((repo_id, target_id))[1], "undirected", "shared-contract"
            elif local_direction == "provides" or local_direction == "both":
                source, target, direction, kind = repo_id, target_id, "directed", "integration"
            elif local_direction == "consumes":
                source, target, direction, kind = target_id, repo_id, "directed", "integration"
            elif target_direction == "provides":
                source, target, direction, kind = target_id, repo_id, "directed", "integration"
            elif target_direction == "consumes":
                source, target, direction, kind = repo_id, target_id, "directed", "integration"
            else:
                source, target, direction, kind = repo_id, target_id, "undetermined", "unresolved"
            key = (str(source), str(target or ""), interface_id)
            edge = edges.setdefault(key, {
                "id": f"{source}->{target or repo_id}:{interface_id}",
                "provider": source if direction == "directed" else None,
                "consumer": target if direction == "directed" else None,
                "members": [source, target] if direction == "undirected" else None,
                "direction": direction,
                "kind": kind,
                "interface": interface_id,
                "status": status,
                "declarations": [],
                "opt_in": bool(item.get("opt_in", False)),
                "required": bool(item.get("required", False) or item.get("dependency") == "required"),
                "evidence": [],
                "contract_version": _contract_version(interface_id),
                "source_pin_status": "not-applicable",
            })
            edge["declarations"].append({"repository": repo_id, "path": "project-contract.json#/integrations/" + str(index), "mode": mode, "status": status})
            edge["evidence"] = sorted(set(edge["evidence"]) | set(_interface_evidence(repo, interface_id)))
            edge["required"] = edge.get("required", False) or bool(item.get("required", False) or item.get("dependency") == "required")
            edge["opt_in"] = edge.get("opt_in", False) or bool(item.get("opt_in", False))
            if status in ("not_applicable", "planned", "partial"):
                edge["status"] = status
            elif edge["status"] in ("implemented", "optional") and status in ("implemented", "optional"):
                edge["status"] = "declared"
    # The DAK host graph records the exact peer commits used by the OS integration build.
    if isinstance(host_graph, dict) and isinstance(host_graph.get("interfaces"), list):
        project_pins = {row.get("id"): row.get("pinned_commit") for row in host_graph.get("projects", []) if isinstance(row, dict)}
        for item in host_graph["interfaces"]:
            if not isinstance(item, dict):
                continue
            producer = item.get("producer")
            consumer = item.get("consumer")
            interface_id = item.get("contract") or item.get("id")
            if not isinstance(producer, str) or not isinstance(consumer, str) or not isinstance(interface_id, str):
                continue
            host_id = (host_graph.get("host") or {}).get("id", "duckos")
            if producer == host_id:
                producer = "dak"
            if consumer == host_id:
                consumer = "dak"
            if producer not in lookup or consumer not in lookup:
                continue
            source, target = producer, consumer
            key = (source, target, interface_id)
            original_producer = item.get("producer")
            original_consumer = item.get("consumer")
            host_id = (host_graph.get("host") or {}).get("id", "duckos")
            producer_pin = None if original_producer == host_id else project_pins.get(original_producer)
            consumer_pin = None if original_consumer == host_id else project_pins.get(original_consumer)
            pin_status = "matches"
            for endpoint, original_endpoint, pin in ((producer, original_producer, producer_pin), (consumer, original_consumer, consumer_pin)):
                if endpoint != "dak":
                    if not isinstance(pin, str) or not HEX40.fullmatch(pin):
                        pin_status = "missing"
                    elif pin != lookup[endpoint].get("commit_sha"):
                        pin_status = "stale"
            status = item.get("status", "unspecified")
            row = edges.get(key)
            if row is None:
                row = {
                    "id": f"{source}->{target}:{interface_id}", "provider": source,
                    "consumer": target, "members": None, "direction": "directed",
                    "kind": "host-integration", "interface": interface_id,
                    "status": status, "declarations": [], "opt_in": False,
                    "evidence": list(item.get("artifacts", [])),
                    "contract_version": item.get("version") or _contract_version(interface_id),
                    "source_pin_status": pin_status,
                    "pinned_commits": {producer: producer_pin, consumer: consumer_pin},
                    "host_graph_evidence": list(item.get("artifacts", [])),
                    "boundary": item.get("boundary"),
                }
                edges[key] = row
            else:
                row["source_pin_status"] = pin_status
                row["host_graph_status"] = status
                row["host_graph_id"] = item.get("id")
                row["pinned_commits"] = {producer: producer_pin, consumer: consumer_pin}
                row["host_graph_evidence"] = sorted(set(row.get("host_graph_evidence", [])) | set(item.get("artifacts", [])))
    nodes = [{
        "id": repo_id, "repository": row.get("full_name"),
        "commit_sha": row.get("commit_sha"), "dependency_scope": row.get("dependency_scope"),
        "release_role": row.get("release_role"),
    } for repo_id, row in sorted(lookup.items())]
    return {
        "schema": "ivhs.dependency-graph.v1",
        "generated_at": catalog.get("generated_at"),
        "nodes": nodes,
        "edges": sorted(edges.values(), key=lambda item: item["id"]),
        "edge_count": len(edges),
        "hard_dependency_count": sum(1 for edge in edges.values() if edge.get("required") is True),
        "host_graph_source": (host_graph or {}).get("_orchestrator_source", {"status": "not-required"}) if isinstance(host_graph, dict) else {"status": "not-required"},
        "policy": "Only declared interfaces create edges; shared meshes are undirected governance links, not runtime dependencies.",
    }


def _contract_version(interface_id: str) -> str | None:
    match = re.search(r"\.v([0-9]+)(?:$|\.)", interface_id)
    return match.group(1) if match else None


def build_compatibility_matrix(catalog: Mapping[str, Any], graph: Mapping[str, Any]) -> dict[str, Any]:
    nodes = sorted((row.get("id") for row in catalog.get("repositories", []) if isinstance(row, dict) and row.get("id")))
    edges_by_pair: dict[tuple[str, str], list[Mapping[str, Any]]] = {}
    for edge in graph.get("edges", []):
        if not isinstance(edge, dict):
            continue
        if edge.get("direction") == "undirected":
            members = edge.get("members") or []
            if len(members) == 2:
                pair = tuple(sorted(members))
                edges_by_pair.setdefault(pair, []).append(edge)
        else:
            pair = (edge.get("provider"), edge.get("consumer"))
            if all(isinstance(part, str) for part in pair):
                edges_by_pair.setdefault(pair, []).append(edge)
    cells = []
    for provider in nodes:
        for consumer in nodes:
            if provider == consumer:
                continue
            edges = edges_by_pair.get((provider, consumer), [])
            reverse_shared = edges_by_pair.get((consumer, provider), [])
            combined = edges + [edge for edge in reverse_shared if edge.get("direction") == "undirected"]
            if not combined:
                state = "independent"
            elif any(edge.get("source_pin_status") == "stale" for edge in combined):
                state = "stale-source-pin"
            elif any(edge.get("source_pin_status") == "missing" for edge in combined):
                state = "unverified"
            elif any(edge.get("status") in ("declared", "implemented_interop") for edge in combined):
                state = "declared-contract"
            elif any(edge.get("status") == "partial" or edge.get("status") == "policy_adapter_only" for edge in combined):
                state = "partial"
            elif any(edge.get("status") == "planned" or edge.get("status") == "specified_only" for edge in combined):
                state = "planned"
            elif any(edge.get("status") == "not_applicable" for edge in combined):
                state = "not-applicable"
            else:
                state = "unverified"
            cells.append({
                "provider": provider,
                "consumer": consumer,
                "status": state,
                "contracts": sorted({str(edge.get("interface")) for edge in combined}),
                "edge_ids": sorted({str(edge.get("id")) for edge in combined}),
            })
    return {
        "schema": "ivhs.compatibility-matrix.v1",
        "generated_at": catalog.get("generated_at"),
        "repositories": nodes,
        "cells": cells,
        "semantics": {
            "independent": "No directed runtime or data contract is declared.",
            "declared-contract": "Both the integration relation and contract identity are recorded; this is not a substitute for a cross-repository runtime test.",
            "partial": "The integration is explicitly partial or policy-adapter-only.",
            "planned": "A future/specification-only relation; not an active dependency.",
            "stale-source-pin": "The DAK host integration graph pins a different peer commit than the current catalog head.",
            "unverified": "A relation is declared but its endpoints or contract declarations cannot be reconciled.",
        },
    }


def compatibility_markdown(matrix: Mapping[str, Any]) -> str:
    repos = matrix.get("repositories", [])
    cells = {(row.get("provider"), row.get("consumer")): row for row in matrix.get("cells", []) if isinstance(row, dict)}
    lines = ["# Ivan-VHS compatibility matrix", "", "Rows are providers; columns are consumers. Shared contracts are reported as governance links in the dependency graph and are not runtime dependencies.", "", "| Provider / consumer | " + " | ".join(repos) + " |", "|---|" + "---|" * len(repos)]
    for provider in repos:
        values = [provider]
        for consumer in repos:
            if provider == consumer:
                values.append("—")
            else:
                values.append(cells.get((provider, consumer), {}).get("status", "unknown"))
        lines.append("| " + " | ".join(values) + " |")
    lines.extend(["", "## Interpretation", "", "- `independent` means no declared direct interface.", "- `declared-contract` means the interface is declared; it does not claim runtime compatibility without cross-repository test evidence.", "- `partial` and `planned` are not silently upgraded to implemented.", "- `stale-source-pin` identifies a mismatch between DAK's pinned integration snapshot and the current repository head.", ""])
    return "\n".join(lines)

def catalog_migration_fingerprint(catalog: Mapping[str, Any]) -> str:
    """Fingerprint repository identity and source/contract revisions for migration review."""
    rows = []
    for repo in catalog.get("repositories", []):
        if not isinstance(repo, dict):
            continue
        contract = repo.get("contract") if isinstance(repo.get("contract"), dict) else {}
        rows.append({
            "id": repo.get("id"),
            "full_name": repo.get("full_name"),
            "commit_sha": repo.get("commit_sha"),
            "contract_sha": contract.get("sha"),
            "contract_status": contract.get("status"),
            "dependency_scope": repo.get("dependency_scope"),
            "release_participant": repo.get("release_participant", True),
        })
    rows.sort(key=lambda item: str(item.get("id", "")))
    return _canonical_sha256(rows)


def migration_items_fingerprint(registry: Mapping[str, Any]) -> str:
    return _canonical_sha256(registry.get("migrations", []))


def validate_migration_registry(registry: Any, known_ids: set[str] | None = None) -> list[str]:
    errors: list[str] = []
    if not isinstance(registry, dict) or registry.get("schema") != "ivhs.migration-registry.v1" or registry.get("version") != 1:
        return ["migration registry must use ivhs.migration-registry.v1"]
    migrations = registry.get("migrations")
    if not isinstance(migrations, list):
        return ["migrations must be an array"]
    review = registry.get("review")
    if not isinstance(review, dict) or review.get("status") not in ("pending", "complete"):
        errors.append("review.status must be pending or complete")
    elif review.get("status") == "complete":
        if not isinstance(review.get("catalog_fingerprint"), str) or not re.fullmatch(r"[0-9a-f]{64}", review.get("catalog_fingerprint", "")):
            errors.append("complete migration review requires a SHA-256 catalog_fingerprint")
        if not isinstance(review.get("migrations_fingerprint"), str) or not re.fullmatch(r"[0-9a-f]{64}", review.get("migrations_fingerprint", "")):
            errors.append("complete migration review requires a SHA-256 migrations_fingerprint")
        if not isinstance(review.get("reviewed_at"), str) or not review.get("reviewed_at"):
            errors.append("complete migration review requires reviewed_at")
        else:
            try:
                datetime.fromisoformat(review["reviewed_at"].replace("Z", "+00:00"))
            except ValueError:
                errors.append("complete migration review reviewed_at must be ISO-8601")
        if not isinstance(review.get("reviewed_by"), str) or not review.get("reviewed_by"):
            errors.append("complete migration review requires reviewed_by")
    allowed = {"proposed", "in_progress", "evidence_pending", "verified", "blocked", "retired", "excluded"}
    seen: set[str] = set()
    for index, item in enumerate(migrations):
        if not isinstance(item, dict):
            errors.append(f"migrations[{index}] must be an object")
            continue
        feature_id = item.get("feature_id")
        prefix = f"migrations[{index}]"
        if not isinstance(feature_id, str) or not re.fullmatch(r"[A-Z][A-Z0-9-]{2,63}", feature_id):
            errors.append(prefix + ": feature_id must be a stable uppercase identifier")
        elif feature_id in seen:
            errors.append(prefix + f": duplicate feature_id {feature_id}")
        else:
            seen.add(feature_id)
        for field in ("source_repository", "target_repository", "canonical_owner"):
            value = item.get(field)
            if not isinstance(value, str) or not value.startswith(OWNER + "/"):
                errors.append(prefix + f": {field} must be a full repository name")
        if item.get("source_repository") == item.get("target_repository"):
            errors.append(prefix + ": migration source and target must differ")
        if item.get("canonical_owner") not in (item.get("source_repository"), item.get("target_repository")):
            errors.append(prefix + ": canonical_owner must be the source or target repository")
        if item.get("status") not in allowed:
            errors.append(prefix + ": invalid migration status")
        consumers = item.get("consumers", [])
        if not isinstance(consumers, list) or not all(isinstance(value, str) and value.startswith(OWNER + "/") for value in consumers):
            errors.append(prefix + ": consumers must be full repository names")
        if item.get("status") == "verified":
            evidence = item.get("evidence")
            if not isinstance(evidence, dict):
                errors.append(prefix + ": verified migration requires evidence")
                continue
            commit = evidence.get("owner_commit_sha")
            if not isinstance(commit, str) or not HEX40.fullmatch(commit):
                errors.append(prefix + ": verified migration requires owner_commit_sha")
            paths = evidence.get("files")
            if not isinstance(paths, list) or not paths or not all(_safe_repo_path(path) for path in paths):
                errors.append(prefix + ": verified migration requires safe evidence file paths")
            tests = evidence.get("tests")
            if not isinstance(tests, list) or not tests:
                errors.append(prefix + ": verified migration requires tests")
            if not isinstance(evidence.get("ci_url"), str) or "github.com/" not in evidence.get("ci_url", ""):
                errors.append(prefix + ": verified migration requires a GitHub CI URL")
            run_ids = evidence.get("check_run_ids")
            if not isinstance(run_ids, list) or not run_ids or not all(isinstance(value, int) and value > 0 for value in run_ids):
                errors.append(prefix + ": verified migration requires successful check_run_ids")
            if item.get("all_consumers_migrated") is not True:
                errors.append(prefix + ": verified migration requires all_consumers_migrated=true")
    if known_ids is not None:
        unknown = sorted({item.get("feature_id") for item in migrations if isinstance(item, dict)} - known_ids)
        if unknown:
            errors.append("unknown migration IDs are not allowed: " + ", ".join(str(value) for value in unknown))
    return errors
un_ids, list) or not check_run_ids or not all(isinstance(value, int) and value > 0 for value in check_run_ids):
                    errors.append(prefix + ": verified migration requires successful check_run_ids")
                ci_url = evidence.get("ci_run_url")
                if not isinstance(ci_url, str) or not ci_url.startswith("https://github.com/"):
                    errors.append(prefix + ": verified migration requires a GitHub CI run URL")
                if item.get("all_consumers_migrated") is not True:
                    errors.append(prefix + ": verified migration requires all_consumers_migrated=true")
    return errors


def migration_blockers(registry: Mapping[str, Any]) -> list[dict[str, str]]:
    blockers = []
    migrations = registry.get("migrations", []) if isinstance(registry, Mapping) else []
    for item in migrations if isinstance(migrations, list) else []:
        if isinstance(item, dict) and item.get("status") not in ("verified", "retired", "excluded"):
            blockers.append({"code": "migration-not-closed", "feature_id": str(item.get("feature_id", "unknown")), "status": str(item.get("status", "unknown"))})
    return blockers


def evaluate_release(
    catalog: Mapping[str, Any],
    graph: Mapping[str, Any],
    migrations: Mapping[str, Any],
    release_version: str,
    policy: Mapping[str, Any],
) -> dict[str, Any]:
    blockers: list[dict[str, Any]] = []
    known_ids = set(_repo_lookup(catalog))
    required_repositories = set(policy.get("required_repositories", []))
    discovered_repositories = {row.get("full_name") for row in catalog.get("repositories", []) if isinstance(row, dict)}
    for missing_repository in sorted(required_repositories - discovered_repositories):
        blockers.append({"code": "required-repository-not-visible", "repository": missing_repository})
    classified = set((policy.get("repository_overrides") or {}).keys()) | set(policy.get("excluded_repositories", []))
    for unclassified_repository in sorted(discovered_repositories - classified):
        blockers.append({"code": "repository-classification-missing", "repository": unclassified_repository})
    if not RELEASE_ID.fullmatch(release_version):
        blockers.append({"code": "invalid-release-version", "message": "release version must match IVHS-YYYY.MM.PATCH"})
    if not catalog.get("repositories"):
        blockers.append({"code": "empty-catalog", "message": "GitHub returned no repositories for the configured owner"})
    if catalog.get("duplicate_ids"):
        blockers.append({"code": "duplicate-repository-ids", "ids": catalog.get("duplicate_ids")})
    for repo in catalog.get("repositories", []):
        if not isinstance(repo, dict) or not repo.get("release_participant", True):
            continue
        full_name = repo.get("full_name", "unknown")
        if not HEX40.fullmatch(repo.get("commit_sha") or ""):
            blockers.append({"code": "commit-unconfirmed", "repository": full_name})
        if not repo.get("tree_complete"):
            blockers.append({"code": "repository-tree-unverified", "repository": full_name})
        if not HEX40.fullmatch(repo.get("tree_sha") or ""):
            blockers.append({"code": "repository-tree-sha-unconfirmed", "repository": full_name})
        contract = repo.get("contract", {})
        contract_status = contract.get("status") if isinstance(contract, dict) else "missing"
        if contract_status in ("missing", "invalid", "unrecognized"):
            blockers.append({"code": "contract-unconfirmed", "repository": full_name, "status": contract_status})
        elif contract_status in ("standard-v1", "custom", "policy-only") and not HEX40.fullmatch(contract.get("sha") or ""):
            blockers.append({"code": "contract-source-sha-unconfirmed", "repository": full_name, "status": contract_status})
        if contract_status == "policy-only" and not policy.get("allow_policy_only_contracts", False):
            blockers.append({"code": "policy-contract-not-allowed", "repository": full_name})
        if contract.get("missing_evidence_paths"):
            blockers.append({"code": "missing-contract-evidence", "repository": full_name, "paths": contract["missing_evidence_paths"][:30]})
        version = repo.get("version", {})
        if version.get("status") != "confirmed" or not version.get("value"):
            blockers.append({"code": "component-version-unconfirmed", "repository": full_name, "version_status": version.get("status")})
        elif version.get("commit_sha") != repo.get("commit_sha"):
            blockers.append({"code": "component-version-commit-mismatch", "repository": full_name, "version_commit": version.get("commit_sha"), "release_commit": repo.get("commit_sha")})
        checks = repo.get("checks", {})
        if checks.get("status") != "passed":
            blockers.append({"code": "ci-evidence-unconfirmed", "repository": full_name, "status": checks.get("status"), "pending": checks.get("pending", [])[:10], "failures": checks.get("failures", [])[:10], "mismatched_sha": checks.get("mismatched_sha", [])[:10]})
        if repo.get("archived"):
            blockers.append({"code": "archived-repository-in-release", "repository": full_name})
    migration_errors = validate_migration_registry(migrations, known_ids)
    for error in migration_errors:
        blockers.append({"code": "invalid-migration-registry", "message": error})
    review = migrations.get("review", {}) if isinstance(migrations, dict) else {}
    if policy.get("require_migration_review", True):
        if not isinstance(review, dict) or review.get("status") != "complete":
            blockers.append({"code": "migration-inventory-not-reviewed", "message": "An empty or pending registry is not proof that all feature migrations were inventoried."})
        else:
            current_catalog_fingerprint = catalog_migration_fingerprint(catalog)
            current_migrations_fingerprint = migration_items_fingerprint(migrations)
if review.get("catalog_fingerprint") != current_catalog_fingerprint:
                blockers.append({"code": "migration-inventory-out-of-date", "expected_fingerprint": current_catalog_fingerprint, "reviewed_fingerprint": review.get("catalog_fingerprint")})
            if review.get("migrations_fingerprint") != current_migrations_fingerprint:
                blockers.append({"code": "migration-review-content-mismatch", "expected_fingerprint": current_migrations_fingerprint, "reviewed_fingerprint": review.get("migrations_fingerprint")})
    if policy.get("host_integration_graph"):
        host_source = graph.get("host_graph_source", {})
        host_repository = policy.get("host_repository")
        host_row = next((row for row in catalog.get("repositories", []) if isinstance(row, dict) and row.get("full_name") == host_repository), None)
        if not isinstance(host_source, dict) or host_source.get("status") != "loaded":
            blockers.append({"code": "host-integration-graph-unconfirmed", "source": host_source})
        elif not host_row or host_source.get("commit_sha") != host_row.get("commit_sha") or not HEX40.fullmatch(host_source.get("blob_sha") or ""):
            blockers.append({"code": "host-integration-graph-provenance-mismatch", "source": host_source, "host_commit": host_row.get("commit_sha") if host_row else None})
        else:
            by_id = _repo_lookup(catalog)
            for edge in graph.get("edges", []):
                if not isinstance(edge, dict):
                    continue
                host_artifacts = edge.get("host_graph_evidence", [])
                if edge.get("kind") == "host-integration" and not host_artifacts:
                    host_artifacts = edge.get("evidence", [])
                for artifact in host_artifacts:
                    if not _safe_repo_path(artifact):
                        blockers.append({"code": "host-integration-evidence-path-invalid", "edge": edge.get("id"), "path": artifact})
                        continue
                    parts = artifact.split("/")
                    evidence_owner = host_row
                    relative_path = artifact
                    if len(parts) >= 3 and parts[0] == "projects":
                        evidence_owner = by_id.get(parts[1])
                        relative_path = "/".join(parts[2:])
                    if not evidence_owner:
                        blockers.append({"code": "host-integration-evidence-owner-unknown", "edge": edge.get("id"), "path": artifact})
                        continue
                    evidence_paths = set(evidence_owner.get("tree_paths", []))
                    if relative_path not in evidence_paths:
                        blockers.append({"code": "host-integration-evidence-path-missing", "edge": edge.get("id"), "repository": evidence_owner.get("full_name"), "path": relative_path})
    blockers.extend(migration_blockers(migrations))
    for migration in migrations.get("migrations", []) if isinstance(migrations, dict) else []:
        if not isinstance(migration, dict) or migration.get("status") != "verified":
            continue
        owner_id = migration.get("canonical_owner")
        owner_repo = _repo_lookup(catalog).get(owner_id)
        evidence = migration.get("evidence", {})
        if not isinstance(evidence, dict):
            evidence = {}
        if not owner_repo:
            blockers.append({"code": "migration-owner-not-in-catalog", "feature_id": migration.get("feature_id"), "owner": owner_id})
            continue
        if evidence.get("owner_commit_sha") != owner_repo.get("commit_sha"):
            blockers.append({"code": "migration-evidence-stale-commit", "feature_id": migration.get("feature_id"), "owner": owner_id})
        tree_paths = set(owner_repo.get("tree_paths", []))
        for path in evidence.get("files", []) if isinstance(evidence.get("files"), list) else []:
            if path not in tree_paths:
                blockers.append({"code": "migration-evidence-path-missing", "feature_id": migration.get("feature_id"), "owner": owner_id, "path": path})
        passed_ids = set()
        for run in owner_repo.get("checks", {}).get("runs", []):
            if run.get("status") == "completed" and run.get("conclusion") == "success" and run.get("head_sha") == owner_repo.get("commit_sha"):
                passed_ids.add(run.get("id"))
        for run_id in evidence.get("check_run_ids", []):
            if run_id not in passed_ids:
                blockers.append({"code": "migration-ci-evidence-unconfirmed", "feature_id": migration.get("feature_id"), "check_run_id": run_id, "owner": owner_id})
    for edge in graph.get("edges", []):
        if edge.get("required") and edge.get("direction") == "undetermined":
            blockers.append({"code": "required-dependency-direction-unknown", "edge": edge.get("id")})
        if edge.get("source_pin_status") in ("stale", "missing"):
            blockers.append({"code": "stale-or-missing-source-pin", "edge": edge.get("id"), "status": edge.get("source_pin_status")})
        if edge.get("required") and edge.get("status") in ("planned", "partial", "specified_only", "policy_adapter_only", "not_applicable"):
            blockers.append({"code": "required-dependency-not-implemented", "edge": edge.get("id"), "status": edge.get("status")})
    unique = { _canonical_sha256(item): item for item in blockers }
    blockers = [unique[key] for key in sorted(unique)]
    return {
        "schema": "ivhs.release-audit.v1",
        "release_version": release_version,
        "generated_at": _utc_now(),
        "status": "eligible" if not blockers else "blocked",
        "blocker_count": len(blockers),
        "blockers": blockers,
        "catalog_sha256": _canonical_sha256(catalog),
        "dependency_graph_sha256": _canonical_sha256(graph),
        "compatibility_matrix_sha256": None,
        "migration_registry_sha256": _canonical_sha256(migrations),
        "migration_catalog_fingerprint": catalog_migration_fingerprint(catalog),
        "migration_review_status": review.get("status") if isinstance(review, dict) else "missing",
    }


def validate_release_policy(policy: Any) -> list[str]:
    errors = []
    if not isinstance(policy, dict) or policy.get("schema") != "ivhs.ecosystem-release-policy.v1" or policy.get("version") != 1:
        return ["release policy must use ivhs.ecosystem-release-policy.v1"]
    if policy.get("owner") != OWNER:
        errors.append("release policy owner must be Ivan-VHS")
    required = policy.get("required_repositories")
    excluded = policy.get("excluded_repositories", [])
    if not isinstance(required, list) or not required or not all(isinstance(x, str) and x.startswith(OWNER + "/") for x in required):
        errors.append("required_repositories must be a non-empty array of owner-qualified repository names")
    if not isinstance(excluded, list) or not all(isinstance(x, str) and x.startswith(OWNER + "/") for x in excluded):
        errors.append("excluded_repositories must be an array of owner-qualified repository names")
    if isinstance(required, list) and isinstance(excluded, list):
        overlap = sorted(set(required) & set(excluded))
        if overlap:
            errors.append("required_repositories and excluded_repositories overlap: " + ", ".join(overlap))
    overrides = policy.get("repository_overrides")
    if not isinstance(overrides, dict):
        errors.append("repository_overrides must be an object")
    else:
        for repository, override in overrides.items():
            if not isinstance(repository, str) or not repository.startswith(OWNER + "/") or not isinstance(override, dict):
                errors.append("repository_overrides entries must be keyed by Ivan-VHS full name and contain objects")
                continue
            if not isinstance(override.get("project_id"), str) or not re.fullmatch(r"[a-z][a-z0-9-]*", override["project_id"]):
                errors.append(f"{repository}: project_id must be a lowercase identifier")
            if not isinstance(override.get("role"), str) or not override["role"].strip():
                errors.append(f"{repository}: role must be non-empty text")
            if override.get("version_kind", "repository") not in ("repository", "specification", "host-edition"):
                errors.append(f"{repository}: invalid version_kind")
            for source_field in ("contract_source", "version_source"):
                if source_field in override and not _safe_repo_path(override[source_field]):
                    errors.append(f"{repository}: {source_field} must be a safe repository-relative path")
        if isinstance(required, list):
            missing_classifications = sorted(set(required) - set(overrides))
            if missing_classifications:
                errors.append("required repositories need explicit classification: " + ", ".join(missing_classifications))
        if isinstance(excluded, list):
            overlap = sorted(set(excluded) & set(overrides))
            if overlap:
                errors.append("excluded repositories cannot also have overrides: " + ", ".join(overlap))
    if not isinstance(policy.get("minimum_successful_check_runs"), int) or policy["minimum_successful_check_runs"] < 1:
        errors.append("minimum_successful_check_runs must be a positive integer")
    if not isinstance(policy.get("allow_prerelease_component_versions"), bool):
        errors.append("allow_prerelease_component_versions must be boolean")
    if not isinstance(policy.get("allow_policy_only_contracts"), bool):
        errors.append("allow_policy_only_contracts must be boolean")
    if not isinstance(policy.get("require_migration_review"), bool):
        errors.append("require_migration_review must be boolean")
    return errors
onent_versions must be boolean")
    if not isinstance(policy.get("allow_policy_only_contracts"), bool):
        errors.append("allow_policy_only_contracts must be boolean")
    if not isinstance(policy.get("require_migration_review"), bool):
        errors.append("require_migration_review must be boolean")
    return errors


def load_json(path: Path) -> Any:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise ReleaseError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise ReleaseError(f"invalid JSON in {path}: {error}") from error


def write_json(path: Path, value: Any) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temporary.replace(path)


def _load_local_host_graph(client: GitHubAPI, catalog: Mapping[str, Any], policy: Mapping[str, Any]) -> Mapping[str, Any] | None:
    host = str(policy.get("host_repository") or "")
    host_row = next((row for row in catalog.get("repositories", []) if row.get("full_name") == host), None)
    graph_path = policy.get("host_integration_graph")
    if not host_row or not isinstance(graph_path, str) or not host_row.get("commit_sha"):
        return {"_orchestrator_source": {"status": "host-unavailable", "repository": host, "path": graph_path}}
    payload, blob_sha = _fetch_file_json(client, host, graph_path, host_row["commit_sha"])
    if not isinstance(payload, dict):
        return {"_orchestrator_source": {"status": "missing", "repository": host, "path": graph_path, "commit_sha": host_row["commit_sha"]}}
    result = dict(payload)
    result["_orchestrator_source"] = {
        "status": "loaded", "repository": host, "path": graph_path,
        "commit_sha": host_row["commit_sha"], "blob_sha": blob_sha,
    }
    return result


def run_audit(
    root: Path,
    release_version: str,
    output_dir: Path,
    client: GitHubAPI | None = None,
    create_manifest: bool = False,
) -> dict[str, Any]:
    client = client or GitHubAPI()
    policy = load_json(root / POLICY_PATH)
    migrations = load_json(root / MIGRATION_PATH)
    policy_errors = validate_release_policy(policy)
    if policy_errors:
        raise ReleaseError("invalid release policy:\n" + "\n".join(policy_errors))
    catalog = discover_catalog(client, policy)
    host_graph = _load_local_host_graph(client, catalog, policy)
    graph = build_dependency_graph(catalog, host_graph)
    matrix = build_compatibility_matrix(catalog, graph)
    audit = evaluate_release(catalog, graph, migrations, release_version, policy)
    output_dir.mkdir(parents=True, exist_ok=True)
    safe_release_name = release_version if RELEASE_ID.fullmatch(release_version) else "invalid-release-version"
    manifest_path = output_dir / f"{safe_release_name}.manifest.json"
    write_json(output_dir / "repository-catalog.v1.json", catalog)
    write_json(output_dir / "dependency-graph.v1.json", graph)
    write_json(output_dir / "compatibility-matrix.v1.json", matrix)
    (output_dir / "compatibility-matrix.v1.md").write_text(compatibility_markdown(matrix), encoding="utf-8")
    write_json(output_dir / "release-audit.v1.json", audit)
    if audit["status"] == "eligible" and create_manifest:
        if manifest_path.exists():
            raise ReleaseError(f"immutable release manifest already exists: {manifest_path}; use a new ecosystem release ID")
        manifest = {
            "schema": "ivhs.ecosystem-release.v1",
            "release": {"id": release_version, "status": "verified", "created_at": _utc_now()},
            "owner": catalog.get("owner"),
            "components": [
                {
                    "id": row["id"], "repository": row["full_name"],
                    "version": row["version"]["value"], "version_kind": row["version"].get("kind", "repository"),
                    "version_source": row["version"]["source"],
                    "version_commit_sha": row["version"]["commit_sha"],
                    "commit_sha": row["commit_sha"], "default_branch": row["default_branch"],
                    "contract_sha": (row.get("contract") or {}).get("sha"),
                    "checks": row.get("checks"),
                }
                for row in sorted(catalog.get("repositories", []), key=lambda item: item["id"])
                if row.get("release_participant", True)
            ],
            "dependency_graph_sha256": audit["dependency_graph_sha256"],
            "compatibility_matrix_sha256": _canonical_sha256(matrix),
            "migration_registry_sha256": audit["migration_registry_sha256"],
            "migration_catalog_fingerprint": audit["migration_catalog_fingerprint"],
            "evidence": {
                "catalog_sha256": audit["catalog_sha256"],
                "release_audit_sha256": _canonical_sha256(audit),
            },
        }
        manifest["manifest_sha256"] = _canonical_sha256(manifest)
        write_json(manifest_path, manifest)
    return audit


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("audit", "release", "validate-migrations"))
    parser.add_argument("--root", type=Path, default=DEFAULT_ROOT)
    parser.add_argument("--release-version", default="")
    parser.add_argument("--output-dir", type=Path, default=Path("build/ivhs-release"))
    args = parser.parse_args(argv)
    try:
        root = args.root.resolve()
        if args.command == "validate-migrations":
            registry = load_json(root / MIGRATION_PATH)
            errors = validate_migration_registry(registry)
            if errors:
                for error in errors:
                    print("ERROR: " + error, file=sys.stderr)
                return 1
            print("Migration registry valid")
            return 0
        if not args.release_version:
            raise ReleaseError("--release-version is required (IVHS-YYYY.MM.PATCH)")
        audit = run_audit(root, args.release_version, (root / args.output_dir).resolve(), create_manifest=args.command == "release")
        print(json.dumps({"status": audit["status"], "blocker_count": audit["blocker_count"], "audit": str((root / args.output_dir / "release-audit.v1.json").resolve())}, ensure_ascii=False))
        if audit["status"] != "eligible":
            if args.command == "release":
                print("Stable manifest was not written: evidence gates are not satisfied.", file=sys.stderr)
                return 2
            return 0
        if args.command == "release":
            print("Verified ecosystem manifest written")
        else:
            print("Audit eligible; no release manifest was created")
        return 0
    except ReleaseError as error:
        print("ERROR: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
