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


def _collect_evidence_paths(contract: Mapping[str, Any] | 