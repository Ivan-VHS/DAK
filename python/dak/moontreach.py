"""MoonTreach: DAK's graph-driven delivery and system-readiness control plane.

MoonTreach plans work and emits evidence-based decisions. It does not merge
pull requests, execute repository code, publish releases, or install updates.
Those actions remain with their dedicated, more privileged DAK services.
"""
from __future__ import annotations

import argparse
import fnmatch
import json
import os
import re
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SNAPSHOT_SCHEMA = "dak.moontreach.snapshot.v1"
POLICY_SCHEMA = "dak.moontreach.policy.v1"
REPORT_SCHEMA = "dak.moontreach.report.v1"
_SHA_RE = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")
_HEX_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")


class MoonTreachError(ValueError):
    """Invalid input contract or incomplete revision evidence."""


def _is_object(value: Any) -> bool:
    return isinstance(value, dict)


def _load_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise MoonTreachError(f"Cannot read JSON file {path}: {exc}") from exc
    if not _is_object(value):
        raise MoonTreachError(f"Expected a JSON object in {path}.")
    return value


def _safe_repo_path(value: Any) -> str:
    if not isinstance(value, str) or not value or len(value) > 1024:
        raise MoonTreachError("Changed-file paths must be non-empty strings (max 1024 chars).")
    if value.startswith("/") or "\\" in value:
        raise MoonTreachError(f"Unsafe repository-relative path: {value!r}")
    if any(part in ("", ".", "..") for part in value.split("/")):
        raise MoonTreachError(f"Unsafe repository-relative path: {value!r}")
    return value


def _valid_sha(value: Any, label: str) -> str:
    if not isinstance(value, str) or not _SHA_RE.fullmatch(value):
        raise MoonTreachError(f"{label} must be a full 40- or 64-character Git SHA.")
    return value.lower()


def _path_matches(path: str, patterns: list[str]) -> bool:
    for pattern in patterns:
        if not isinstance(pattern, str) or not pattern:
            continue
        if fnmatch.fnmatchcase(path, pattern):
            return True
        if pattern.endswith("/**") and path.startswith(pattern[:-3] + "/"):
            return True
        if pattern.endswith("/") and path.startswith(pattern):
            return True
    return False


def _load_policy(policy: dict[str, Any]) -> dict[str, Any]:
    if policy.get("schema") != POLICY_SCHEMA or policy.get("version") != 1:
        raise MoonTreachError("Unsupported MoonTreach policy schema/version.")
    if not isinstance(policy.get("repository"), str) or "/" not in policy["repository"]:
        raise MoonTreachError("Policy repository must use owner/name form.")
    if not isinstance(policy.get("base_branch"), str) or not policy["base_branch"]:
        raise MoonTreachError("Policy base_branch is required.")
    components = policy.get("components")
    if not isinstance(components, list) or not components:
        raise MoonTreachError("Policy must contain at least one component.")
    seen: set[str] = set()
    for item in components:
        if not _is_object(item):
            raise MoonTreachError("Every component must be an object.")
        component_id = item.get("id")
        if not isinstance(component_id, str) or not component_id or component_id in seen:
            raise MoonTreachError(f"Invalid or duplicate component id: {component_id!r}")
        seen.add(component_id)
        if not isinstance(item.get("paths"), list) or not item["paths"]:
            raise MoonTreachError(f"Component {component_id} has no path patterns.")
        if not isinstance(item.get("tests", []), list):
            raise MoonTreachError(f"Component {component_id} tests must be an array.")
        criticality = item.get("criticality")
        if not isinstance(criticality, int) or isinstance(criticality, bool) or not 1 <= criticality <= 5:
            raise MoonTreachError(f"Component {component_id} criticality must be 1..5.")
    for item in components:
        for dependency in item.get("depends_on", []):
            if dependency not in seen:
                raise MoonTreachError(
                    f"Component {item['id']} references unknown dependency {dependency!r}."
                )
    return policy


def validate_snapshot(snapshot: dict[str, Any], policy: dict[str, Any]) -> dict[str, Any]:
    if snapshot.get("schema") != SNAPSHOT_SCHEMA or snapshot.get("version") != 1:
        raise MoonTreachError("Unsupported MoonTreach snapshot schema/version.")
    if snapshot.get("repository") != policy["repository"]:
        raise MoonTreachError("Snapshot repository does not match the policy repository.")
    if not isinstance(snapshot.get("pull_requests", []), list):
        raise MoonTreachError("snapshot.pull_requests must be an array.")
    _valid_sha(snapshot.get("main_sha"), "snapshot.main_sha")
    if not isinstance(snapshot.get("generated_at"), str) or not snapshot["generated_at"]:
        raise MoonTreachError("snapshot.generated_at is required.")
    return snapshot


def analyze_change_set(changed_files: list[dict[str, Any]], policy: dict[str, Any]) -> dict[str, Any]:
    """Find directly touched components and the reverse dependency closure."""
    components = policy["components"]
    by_id = {item["id"]: item for item in components}
    direct: dict[str, list[str]] = {item["id"]: [] for item in components}
    unmapped: list[str] = []
    paths: list[str] = []

    for change in changed_files:
        if not _is_object(change):
            raise MoonTreachError("Each changed_files entry must be an object.")
        path = _safe_repo_path(change.get("filename"))
        paths.append(path)
        matched = False
        for component in components:
            if _path_matches(path, component["paths"]):
                direct[component["id"]].append(path)
                matched = True
        if not matched:
            unmapped.append(path)

    direct_ids = {key for key, files in direct.items() if files}
    affected_ids = set(direct_ids)
    changed = True
    while changed:
        changed = False
        for component in components:
            component_id = component["id"]
            if component_id in affected_ids:
                continue
            if any(dep in affected_ids for dep in component.get("depends_on", [])):
                affected_ids.add(component_id)
                changed = True

    affected = [by_id[item] for item in sorted(affected_ids)]
    full_suite_reasons: list[str] = []
    if unmapped:
        full_suite_reasons.append("one or more changed paths have no component owner")
    if not changed_files:
        full_suite_reasons.append("no changed-file evidence was supplied")
    for component in affected:
        if component.get("full_suite", False):
            full_suite_reasons.append(f"critical component changed: {component['id']}")

    selected_tests = set(policy.get("baseline_tests", []))
    for component_id in affected_ids:
        selected_tests.update(by_id[component_id].get("tests", []))
    if full_suite_reasons:
        selected_tests.update(policy.get("full_suite_tests", []))

    touched_criticality = max(
        (by_id[item]["criticality"] for item in direct_ids), default=0
    )
    weighted_paths = sum(
        by_id[item]["criticality"] * min(len(direct[item]), 20)
        for item in direct_ids
    )
    risk_score = min(
        100,
        weighted_paths * 4 + len(affected_ids) * 3 + len(unmapped) * 25
        + (20 if full_suite_reasons else 0) + (10 if len(paths) > 30 else 0),
    )
    if risk_score >= 75 or touched_criticality == 5:
        risk_band = "critical"
    elif risk_score >= 45 or touched_criticality == 4:
        risk_band = "high"
    elif risk_score >= 20:
        risk_band = "moderate"
    else:
        risk_band = "low"

    return {
        "changed_file_count": len(paths),
        "direct_components": sorted(direct_ids),
        "affected_components": sorted(affected_ids),
        "component_files": {key: sorted(value) for key, value in direct.items() if value},
        "unmapped_files": sorted(unmapped),
        "selected_tests": sorted(selected_tests),
        "full_suite_required": bool(full_suite_reasons),
        "full_suite_reasons": sorted(set(full_suite_reasons)),
        "risk_score": risk_score,
        "risk_band": risk_band,
        "impact_priority": max(
            (by_id[item].get("priority", by_id[item]["criticality"]) for item in direct_ids),
            default=0,
        ),
    }


def _current_head_checks(
    pull_request: dict[str, Any], policy: dict[str, Any]
) -> tuple[list[str], list[str]]:
    head_sha = pull_request["head_sha"]
    checks = pull_request.get("checks", [])
    if not isinstance(checks, list):
        return [], ["checks are not an array"]
    successes: set[str] = set()
    blockers: list[str] = []
    for check in checks:
        if not _is_object(check):
            blockers.append("malformed check-run entry")
            continue
        name = check.get("name")
        if not isinstance(name, str) or not name:
            blockers.append("unnamed check-run entry")
            continue
        if check.get("head_sha") != head_sha:
            blockers.append(f"{name}: check is not attached to current head SHA")
            continue
        if check.get("status") != "completed" or check.get("conclusion") != "success":
            blockers.append(f"{name}: {check.get('status') or 'unknown'}/{check.get('conclusion') or 'pending'}")
            continue
        successes.add(name)
    missing = sorted(set(policy.get("required_checks", [])) - successes)
    blockers.extend(f"required check missing or unsuccessful: {name}" for name in missing)
    return sorted(successes), blockers


def _review_blockers(pull_request: dict[str, Any], policy: dict[str, Any]) -> list[str]:
    blockers: list[str] = []
    head_sha = pull_request["head_sha"]
    reviews = pull_request.get("reviews", [])
    if not isinstance(reviews, list):
        return ["reviews are not an array"]
    latest: dict[str, dict[str, Any]] = {}
    for review in reviews:
        if not _is_object(review):
            blockers.append("malformed review entry")
            continue
        login = review.get("login")
        if not isinstance(login, str) or not login:
            blockers.append("review has no reviewer identity")
            continue
        previous = latest.get(login)
        timestamp = str(review.get("submitted_at") or "")
        if previous is None or timestamp >= str(previous.get("submitted_at") or ""):
            latest[login] = review

    for login in policy.get("required_reviewers", []):
        review = latest.get(login)
        if not review or review.get("state") != "APPROVED" or review.get("commit_id") != head_sha:
            blockers.append(f"current-head approval missing: {login}")

    unresolved = pull_request.get("unresolved_review_threads")
    if not isinstance(unresolved, int) or isinstance(unresolved, bool) or unresolved < 0:
        blockers.append("review-thread count is missing or invalid")
    elif unresolved:
        blockers.append(f"{unresolved} unresolved review thread(s)")
    return blockers


def evaluate_pull_request(pull_request: dict[str, Any], policy: dict[str, Any]) -> dict[str, Any]:
    number = pull_request.get("number")
    if not isinstance(number, int) or isinstance(number, bool) or number <= 0:
        raise MoonTreachError("Each pull request needs a positive integer number.")
    head_sha = _valid_sha(pull_request.get("head_sha"), f"PR #{number} head_sha")
    repository = policy["repository"]
    change = analyze_change_set(pull_request.get("changed_files", []), policy)
    blockers: list[str] = []

    if pull_request.get("state") != "open":
        blockers.append("pull request is not open")
    if pull_request.get("draft") is not False:
        blockers.append("draft pull requests are not merge candidates")
    if pull_request.get("base_branch") != policy["base_branch"]:
        blockers.append(f"base branch must be {policy['base_branch']}")
    if pull_request.get("head_repository") != repository:
        blockers.append("fork-origin pull requests are excluded from privileged merge automation")
    if pull_request.get("mergeable") is not True:
        blockers.append("GitHub has not confirmed a clean mergeable state")
    if pull_request.get("mergeable_state") != "clean":
        blockers.append(f"mergeable_state is not clean: {pull_request.get('mergeable_state')!r}")
    if pull_request.get("verified_head_sha") != head_sha:
        blockers.append("CI evidence is not bound to the current pull-request head SHA")

    _, check_blockers = _current_head_checks(pull_request, policy)
    blockers.extend(check_blockers)
    blockers.extend(_review_blockers(pull_request, policy))

    depends_on = pull_request.get("depends_on_prs", [])
    if not isinstance(depends_on, list) or any(
        not isinstance(item, int) or isinstance(item, bool) or item <= 0 for item in depends_on
    ):
        blockers.append("depends_on_prs contains invalid entries")
        depends_on = []

    return {
        "number": number,
        "title": str(pull_request.get("title") or f"PR #{number}")[:300],
        "url": str(pull_request.get("url") or ""),
        "head_sha": head_sha,
        "change_impact": change,
        "depends_on_prs": sorted(set(depends_on)),
        "blockers": sorted(set(blockers)),
        "ready_for_verified_merge_conveyor": not blockers,
        "merge_authority": "existing DAK Verified Auto-Merge / Merge Conveyor",
        "execution": "analysis_only",
    }


def _conflicts(left: set[str], right: set[str], by_id: dict[str, dict[str, Any]]) -> bool:
    if left & right:
        return True
    for item in left:
        if item in by_id and set(by_id[item].get("depends_on", [])) & right:
            return True
    for item in right:
        if item in by_id and set(by_id[item].get("depends_on", [])) & left:
            return True
    return False


def build_merge_waves(evaluated: list[dict[str, Any]], policy: dict[str, Any]) -> list[list[int]]:
    """Greedily pack eligible PRs into bounded, non-conflicting waves."""
    by_id = {item["id"]: item for item in policy["components"]}
    limit = policy.get("max_parallel_merges", 3)
    if not isinstance(limit, int) or isinstance(limit, bool) or not 1 <= limit <= 16:
        raise MoonTreachError("max_parallel_merges must be between 1 and 16.")
    eligible = [item for item in evaluated if item["ready_for_verified_merge_conveyor"]]
    eligible.sort(key=lambda item: (
        -item["change_impact"]["impact_priority"],
        item["change_impact"]["risk_score"],
        item["number"],
    ))
    waves: list[list[dict[str, Any]]] = []
    for candidate in eligible:
        components = set(candidate["change_impact"]["affected_components"])
        placed = False
        for wave in waves:
            if len(wave) >= limit:
                continue
            if any(_conflicts(
                components,
                set(existing["change_impact"]["affected_components"]),
                by_id,
            ) for existing in wave):
                continue
            wave.append(candidate)
            placed = True
            break
        if not placed:
            waves.append([candidate])
    return [[item["number"] for item in wave] for wave in waves]


def evaluate_release_evidence(
    evidence: Any, snapshot: dict[str, Any], policy: dict[str, Any]
) -> dict[str, Any]:
    """Evaluate signed-build and target evidence before release/update admission."""
    requirements = policy.get("release_requirements", {})
    if not _is_object(evidence):
        evidence = {}
    blockers: list[str] = []
    source_sha = evidence.get("source_sha")
    if source_sha != snapshot["main_sha"]:
        blockers.append("release source SHA does not match the current main SHA")
    if evidence.get("repository") != policy["repository"]:
        blockers.append("release repository identity does not match policy")
    if evidence.get("source_branch") != policy["base_branch"]:
        blockers.append("release source branch is not the protected main branch")
    digest = evidence.get("artifact_sha256")
    if not isinstance(digest, str) or not _HEX_SHA256_RE.fullmatch(digest):
        blockers.append("artifact SHA-256 digest is missing or invalid")
    for key, message in (
        ("signature_verified", "artifact signature is not verified"),
        ("provenance_verified", "build provenance is not verified"),
        ("target_profile_verified", "target profile is not verified"),
    ):
        if requirements.get(key, True) and evidence.get(key) is not True:
            blockers.append(message)
    for key, message in (
        ("qemu_boot_passed", "required QEMU boot evidence is missing"),
        ("rollback_test_passed", "required rollback evidence is missing"),
    ):
        if requirements.get(key, False) and evidence.get(key) is not True:
            blockers.append(message)
    expected_identity = policy.get("trusted_workflow_identity")
    if expected_identity and evidence.get("workflow_identity") != expected_identity:
        blockers.append("build workflow identity is not trusted")
    if evidence.get("release_state") not in ("candidate", "published"):
        blockers.append("release is not an explicitly declared candidate or published artifact")
    ready = not blockers
    return {
        "status": "admitted" if ready else "blocked",
        "stable_update_admission": ready,
        "source_sha": source_sha if isinstance(source_sha, str) else None,
        "artifact_sha256": digest if isinstance(digest, str) else None,
        "blockers": sorted(set(blockers)),
        "activation": "signed-artifact-only; inactive-slot staging remains a separate privileged step",
        "automatic_reboot": False,
    }


def analyze_snapshot(snapshot: dict[str, Any], policy: dict[str, Any]) -> dict[str, Any]:
    policy = _load_policy(policy)
    snapshot = validate_snapshot(snapshot, policy)
    evaluated = [evaluate_pull_request(item, policy) for item in snapshot.get("pull_requests", [])]
    numbers = [item["number"] for item in evaluated]
    if len(numbers) != len(set(numbers)):
        raise MoonTreachError("Snapshot contains duplicate pull request numbers.")
    by_number = {item["number"]: item for item in evaluated}

    for item in evaluated:
        for dependency in item["depends_on_prs"]:
            dependency_item = by_number.get(dependency)
            if dependency_item is None or not dependency_item["ready_for_verified_merge_conveyor"]:
                item["blockers"].append(f"dependent PR #{dependency} is not verified/merged")
        item["blockers"] = sorted(set(item["blockers"]))
        item["ready_for_verified_merge_conveyor"] = not item["blockers"]

    waves = build_merge_waves(evaluated, policy)
    queued = {number for wave in waves for number in wave}
    for item in evaluated:
        item["queue_state"] = (
            "admitted_to_planned_wave" if item["number"] in queued
            else "blocked_pending_evidence"
        )
    release = evaluate_release_evidence(snapshot.get("release_evidence"), snapshot, policy)
    direct_components = sorted({
        component
        for item in evaluated
        for component in item["change_impact"]["direct_components"]
    })
    critical_prs = [
        item["number"] for item in evaluated
        if item["change_impact"]["risk_band"] == "critical"
    ]
    total = len(evaluated)
    ready_count = sum(item["ready_for_verified_merge_conveyor"] for item in evaluated)
    return {
        "schema": REPORT_SCHEMA,
        "version": 1,
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "repository": policy["repository"],
        "main_sha": snapshot["main_sha"],
        "collection": snapshot.get("collection", {"source": "normalized_snapshot", "warnings": []}),
        "system_seller": {
            "name": "MoonTreach Delivery Intelligence",
            "outcome": "Turn repository changes into explainable, test-selected, verified DAK system releases.",
            "pull_requests_analyzed": total,
            "pull_requests_ready": ready_count,
            "pull_requests_blocked": total - ready_count,
            "critical_risk_pull_requests": critical_prs,
            "directly_changed_system_components": direct_components,
            "release_admission": release["status"],
        },
        "pull_requests": sorted(evaluated, key=lambda item: item["number"]),
        "merge_waves": waves,
        "release_admission": release,
        "invariants": {
            "moon_treach_does_not_merge": True,
            "moon_treach_does_not_execute_repository_code": True,
            "moon_treach_does_not_install_or_reboot": True,
            "live_collection_uses_read_only_github_apis": True,
            "all_ci_evidence_is_bound_to_exact_head_sha": True,
            "unmapped_changes_require_full_suite": True,
            "overlapping_component_changes_are_not_parallelized": True,
            "existing_verified_merge_conveyor_is_final_authority": True,
        },
    }


def write_report(path: Path, report: dict[str, Any]) -> None:
    path = path.expanduser()
    path.parent.mkdir(parents=True, exist_ok=True)
    payload = json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True) + "\n"
    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", dir=path.parent,
            prefix=f".{path.name}.", suffix=".tmp", delete=False,
        ) as stream:
            stream.write(payload)
            stream.flush()
            temporary = Path(stream.name)
        temporary.replace(path)
    finally:
        if temporary and temporary.exists():
            temporary.unlink()


def _github_request_json(
    method: str,
    path: str,
    *,
    token: str | None,
    body: dict[str, Any] | None = None,
) -> Any:
    if not path.startswith("/") or path.startswith("//"):
        raise MoonTreachError("GitHub API paths must be absolute API paths.")
    headers = {
        "Accept": "application/vnd.github+json",
        "User-Agent": "DAK-MoonTreach/1.0",
        "X-GitHub-Api-Version": "2022-11-28",
    }
    if token:
        headers["Authorization"] = f"Bearer {token}"
    data = json.dumps(body).encode("utf-8") if body is not None else None
    if data is not None:
        headers["Content-Type"] = "application/json"
    request = urllib.request.Request(
        "https://api.github.com" + path,
        data=data,
        headers=headers,
        method=method,
    )
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            return json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        detail = exc.read(4096).decode("utf-8", errors="replace")
        raise MoonTreachError(f"GitHub API returned HTTP {exc.code} for {path}: {detail}") from exc
    except (urllib.error.URLError, TimeoutError) as exc:
        raise MoonTreachError(f"GitHub API request failed for {path}: {exc}") from exc
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise MoonTreachError(f"GitHub API returned invalid JSON for {path}.") from exc


def _github_list(
    path: str,
    *,
    token: str | None,
    response_key: str | None = None,
    maximum_pages: int = 30,
) -> list[dict[str, Any]]:
    values: list[dict[str, Any]] = []
    for page in range(1, maximum_pages + 1):
        separator = "&" if "?" in path else "?"
        query = urllib.parse.urlencode({"per_page": 100, "page": page})
        payload = _github_request_json("GET", f"{path}{separator}{query}", token=token)
        if response_key is None:
            page_values = payload
        else:
            page_values = payload.get(response_key) if _is_object(payload) else None
        if not isinstance(page_values, list):
            raise MoonTreachError(f"GitHub list endpoint returned an invalid array: {path}")
        if not all(_is_object(item) for item in page_values):
            raise MoonTreachError(f"GitHub list endpoint contains malformed rows: {path}")
        values.extend(page_values)
        if len(values) > 5000:
            raise MoonTreachError(f"GitHub list exceeded the 5000-row safety limit: {path}")
        if len(page_values) < 100:
            return values
    raise MoonTreachError(f"GitHub pagination exceeded {maximum_pages} pages: {path}")


_REVIEW_THREADS_QUERY = """query($owner:String!,$name:String!,$number:Int!,$cursor:String) {
  repository(owner:$owner,name:$name) {
    pullRequest(number:$number) {
      reviewThreads(first:100,after:$cursor) {
        nodes { isResolved }
        pageInfo { hasNextPage endCursor }
      }
    }
  }
}"""


def _collect_unresolved_threads(
    owner: str,
    name: str,
    number: int,
    token: str,
) -> int:
    cursor: str | None = None
    unresolved = 0
    pages = 0
    while True:
        pages += 1
        if pages > 100:
            raise MoonTreachError(f"PR #{number} review thread pagination exceeded its limit.")
        payload = _github_request_json(
            "POST",
            "/graphql",
            token=token,
            body={
                "query": _REVIEW_THREADS_QUERY,
                "variables": {
                    "owner": owner,
                    "name": name,
                    "number": number,
                    "cursor": cursor,
                },
            },
        )
        if not _is_object(payload) or payload.get("errors"):
            raise MoonTreachError(f"Cannot verify review threads for PR #{number}.")
        try:
            connection = payload["data"]["repository"]["pullRequest"]["reviewThreads"]
            nodes = connection["nodes"]
            page_info = connection["pageInfo"]
        except (KeyError, TypeError) as exc:
            raise MoonTreachError(f"GitHub returned incomplete review-thread data for PR #{number}.") from exc
        if not isinstance(nodes, list) or not _is_object(page_info):
            raise MoonTreachError(f"GitHub returned malformed review-thread data for PR #{number}.")
        unresolved += sum(
            1 for node in nodes
            if not _is_object(node) or node.get("isResolved") is not True
        )
        if page_info.get("hasNextPage") is not True:
            return unresolved
        next_cursor = page_info.get("endCursor")
        if not isinstance(next_cursor, str) or not next_cursor or next_cursor == cursor:
            raise MoonTreachError(f"GitHub returned an invalid review-thread cursor for PR #{number}.")
        cursor = next_cursor


def collect_live_snapshot(
    policy: dict[str, Any],
    *,
    token: str | None = None,
) -> dict[str, Any]:
    """Collect a read-only, exact-head snapshot from GitHub's REST/GraphQL APIs."""
    policy = _load_policy(policy)
    token = token or os.environ.get("GITHUB_TOKEN") or os.environ.get("GH_TOKEN")
    owner, name = policy["repository"].split("/", 1)
    repository_path = f"/repos/{owner}/{name}"
    branch = urllib.parse.quote(policy["base_branch"], safe="")
    branch_data = _github_request_json(
        "GET",
        f"{repository_path}/branches/{branch}",
        token=token,
    )
    if not _is_object(branch_data) or not _is_object(branch_data.get("commit")):
        raise MoonTreachError("GitHub did not return the protected base branch commit.")
    main_sha = _valid_sha(branch_data["commit"].get("sha"), "GitHub main branch SHA")

    pull_rows = _github_list(
        f"{repository_path}/pulls?state=open&base={urllib.parse.quote(policy['base_branch'], safe='')}",
        token=token,
    )
    if len(pull_rows) > 500:
        raise MoonTreachError("Open pull-request count exceeds the 500-item safety limit.")

    pull_requests: list[dict[str, Any]] = []
    warnings: list[str] = []
    for raw_pr in pull_rows:
        number = raw_pr.get("number")
        head = raw_pr.get("head")
        base = raw_pr.get("base")
        if not isinstance(number, int) or isinstance(number, bool) or not _is_object(head) or not _is_object(base):
            raise MoonTreachError("GitHub returned a malformed pull-request record.")
        detail = _github_request_json(
            "GET", f"{repository_path}/pulls/{number}", token=token
        )
        if _is_object(detail):
            raw_pr = detail
            head = raw_pr.get("head")
            base = raw_pr.get("base")
            if not _is_object(head) or not _is_object(base):
                raise MoonTreachError(f"GitHub returned incomplete detail for PR #{number}.")
        head_sha = _valid_sha(head.get("sha"), f"PR #{number} head SHA")
        head_repo = head.get("repo")
        head_repository = head_repo.get("full_name") if _is_object(head_repo) else None

        files = _github_list(f"{repository_path}/pulls/{number}/files", token=token)
        changed_files = [
            {"filename": _safe_repo_path(item.get("filename")), "status": item.get("status")}
            for item in files
        ]
        checks = _github_list(
            f"{repository_path}/commits/{head_sha}/check-runs",
            token=token,
            response_key="check_runs",
        )
        statuses = _github_list(
            f"{repository_path}/commits/{head_sha}/statuses",
            token=token,
        )
        latest_check_runs: dict[tuple[str, Any], dict[str, Any]] = {}
        for item in checks:
            name_value = str(item.get("name") or "")
            app = item.get("app") if _is_object(item.get("app")) else {}
            key = (name_value, app.get("id"))
            stamp = str(item.get("completed_at") or item.get("started_at") or "")
            previous = latest_check_runs.get(key)
            if previous is None or stamp >= str(previous.get("_moontreach_stamp") or ""):
                latest_check_runs[key] = {**item, "_moontreach_stamp": stamp}
        normalized_checks = [
            {
                "name": name_value,
                "head_sha": head_sha,
                "status": item.get("status"),
                "conclusion": item.get("conclusion"),
            }
            for (name_value, _), item in latest_check_runs.items()
        ]
        latest_statuses: dict[str, dict[str, Any]] = {}
        for item in statuses:
            context = str(item.get("context") or "")
            stamp = str(item.get("updated_at") or item.get("created_at") or "")
            previous = latest_statuses.get(context)
            if previous is None or stamp >= str(previous.get("_moontreach_stamp") or ""):
                latest_statuses[context] = {**item, "_moontreach_stamp": stamp}
        normalized_checks.extend(
            {
                "name": context,
                "head_sha": head_sha,
                "status": "completed",
                "conclusion": item.get("state"),
            }
            for context, item in latest_statuses.items()
        )

        reviews = _github_list(
            f"{repository_path}/pulls/{number}/reviews",
            token=token,
        )
        normalized_reviews = [
            {
                "login": item.get("user", {}).get("login") if _is_object(item.get("user")) else None,
                "state": item.get("state"),
                "commit_id": item.get("commit_id"),
                "submitted_at": item.get("submitted_at"),
            }
            for item in reviews
        ]
        try:
            unresolved_threads = (
                _collect_unresolved_threads(owner, name, number, token)
                if token else None
            )
            if unresolved_threads is None:
                warnings.append(
                    f"PR #{number}: GITHUB_TOKEN/GH_TOKEN missing; review threads were not verified."
                )
        except MoonTreachError as exc:
            unresolved_threads = None
            warnings.append(str(exc))

        pull_requests.append(
            {
                "number": number,
                "title": str(raw_pr.get("title") or f"PR #{number}"),
                "url": raw_pr.get("html_url"),
                "state": raw_pr.get("state"),
                "draft": raw_pr.get("draft"),
                "head_repository": head_repository,
                "base_branch": base.get("ref"),
                "head_sha": head_sha,
                "verified_head_sha": head_sha,
                "mergeable": raw_pr.get("mergeable"),
                "mergeable_state": raw_pr.get("mergeable_state"),
                "changed_files": changed_files,
                "checks": normalized_checks,
                "reviews": normalized_reviews,
                "unresolved_review_threads": unresolved_threads,
                "depends_on_prs": [],
            }
        )

    snapshot = {
        "schema": SNAPSHOT_SCHEMA,
        "version": 1,
        "repository": policy["repository"],
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "main_sha": main_sha,
        "pull_requests": pull_requests,
        "release_evidence": None,
        "collection": {
            "source": "GitHub REST and GraphQL read-only APIs",
            "warnings": warnings,
            "review_threads_verified": not warnings,
        },
    }
    return validate_snapshot(snapshot, policy)


def _render_summary(report: dict[str, Any]) -> str:
    seller = report["system_seller"]
    lines = [
        "MOONTREACH — DAK DELIVERY INTELLIGENCE",
        f"Repository: {report['repository']}",
        f"Main SHA: {report['main_sha']}",
        "",
        f"PRs analyzed: {seller['pull_requests_analyzed']}",
        f"Ready for verified conveyor: {seller['pull_requests_ready']}",
        f"Blocked on evidence: {seller['pull_requests_blocked']}",
        f"Critical-risk PRs: {len(seller['critical_risk_pull_requests'])}",
        f"Stable release admission: {seller['release_admission']}",
        f"Collection warnings: {len(report.get('collection', {}).get('warnings', []))}",
        "",
        "Planned non-conflicting waves:",
    ]
    if report["merge_waves"]:
        lines.extend(
            f"  Wave {index}: " + ", ".join(f"#{number}" for number in wave)
            for index, wave in enumerate(report["merge_waves"], start=1)
        )
    else:
        lines.append("  (none — current evidence does not admit a PR)")
    for item in report["pull_requests"]:
        state = "READY" if item["ready_for_verified_merge_conveyor"] else "BLOCKED"
        lines.append(f"  PR #{item['number']} [{state}] risk={item['change_impact']['risk_band']}")
        lines.extend(f"    - {reason}" for reason in item["blockers"])
    if report["release_admission"]["blockers"]:
        lines.extend(["", "Release blockers:"])
        lines.extend(f"  - {reason}" for reason in report["release_admission"]["blockers"])
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Plan risk-aware DAK delivery, tests, merge waves and release admission."
    )
    source_group = parser.add_mutually_exclusive_group(required=True)
    source_group.add_argument("--snapshot", type=Path, help="normalized GitHub snapshot JSON")
    source_group.add_argument("--collect-live", action="store_true", help="collect current open PRs from GitHub read-only APIs")
    parser.add_argument(
        "--policy",
        type=Path,
        default=Path("distribution/moontreach-system-seller-policy.v1.json"),
        help="MoonTreach component graph and gate policy",
    )
    parser.add_argument("--token", help="optional read-only GitHub token; otherwise GITHUB_TOKEN or GH_TOKEN is used")
    parser.add_argument("--report-only", action="store_true", help="return success after writing a report, even when evidence gates are blocked")
    parser.add_argument("--output", type=Path, help="atomically write full JSON report")
    args = parser.parse_args(argv)
    try:
        selected_policy = _load_json(args.policy)
        if args.collect_live:
            snapshot = collect_live_snapshot(selected_policy, token=args.token)
        else:
            snapshot = _load_json(args.snapshot)
        report = analyze_snapshot(snapshot, selected_policy)
        if args.output:
            write_report(args.output, report)
        print(_render_summary(report))
        if args.report_only:
            return 0
        if report["system_seller"]["pull_requests_blocked"]:
            return 1
        if not report["release_admission"]["stable_update_admission"]:
            return 2
        return 0
    except (MoonTreachError, OSError) as exc:
        print(f"moontreach: {exc}", file=sys.stderr)
        return 3


if __name__ == "__main__":
    raise SystemExit(main())
