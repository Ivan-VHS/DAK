#!/usr/bin/env python3
"""Open draft, metadata-only migration receipt PRs in declared target repositories."""
from __future__ import annotations

import argparse
import base64
import json
import os
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any

from validate_migration_flow import (
    GRAPH_PATH,
    MigrationFlowError,
    read_json,
    validate_graph,
    validate_package,
)

API = "https://api.github.com"
RECEIPT_ROOT = ".migration/inbox"


class GitHubAPIError(RuntimeError):
    pass


def request(token: str, method: str, path: str, payload: dict[str, Any] | None = None) -> Any:
    body = None if payload is None else json.dumps(payload, separators=(",", ":")).encode("utf-8")
    request_object = urllib.request.Request(
        API + path,
        data=body,
        method=method,
        headers={
            "Authorization": "Bearer " + token,
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2022-11-28",
            "Content-Type": "application/json",
            "User-Agent": "Ivan-VHS-Unified-Flow",
        },
    )
    try:
        with urllib.request.urlopen(request_object, timeout=30) as response:
            raw = response.read(2 * 1024 * 1024 + 1)
            if len(raw) > 2 * 1024 * 1024:
                raise GitHubAPIError("GitHub API response exceeds 2 MiB")
            return json.loads(raw.decode("utf-8")) if raw else None
    except urllib.error.HTTPError as error:
        detail = error.read(4096).decode("utf-8", errors="replace")
        if error.code == 404:
            return None
        raise GitHubAPIError(
            f"{method} {path} returned HTTP {error.code}: {detail[:1200]}"
        ) from error
    except urllib.error.URLError as error:
        raise GitHubAPIError(f"GitHub API request failed: {error}") from error


def api_repo(repository: str, path: str) -> str:
    return "/repos/" + repository + path


def encoded_path(path: str) -> str:
    return "/".join(urllib.parse.quote(part, safe="") for part in path.split("/"))


def read_branch_file(token: str, repository: str, path: str, branch: str) -> dict[str, str] | None:
    query = urllib.parse.urlencode({"ref": branch})
    result = request(
        token,
        "GET",
        api_repo(repository, "/contents/" + encoded_path(path) + "?" + query),
    )
    if not result:
        return None
    if result.get("type") != "file" or result.get("encoding") != "base64":
        raise GitHubAPIError(f"unsupported contents response for {repository}:{path}")
    content = base64.b64decode(result["content"].replace("\n", "")).decode("utf-8")
    return {"sha": result["sha"], "content": content}


def ensure_branch(token: str, repository: str, base: str, branch: str) -> None:
    encoded_ref = urllib.parse.quote("heads/" + branch, safe="/")
    existing = request(token, "GET", api_repo(repository, "/git/ref/" + encoded_ref))
    if existing:
        return
    base_ref = request(
        token,
        "GET",
        api_repo(repository, "/git/ref/heads/" + urllib.parse.quote(base, safe="/")),
    )
    if not base_ref:
        raise GitHubAPIError(f"cannot resolve {repository}:{base}")
    request(
        token,
        "POST",
        api_repo(repository, "/git/refs"),
        {"ref": "refs/heads/" + branch, "sha": base_ref["object"]["sha"]},
    )


def write_branch_file(
    token: str,
    repository: str,
    path: str,
    branch: str,
    content: str,
    current: dict[str, str] | None,
) -> None:
    payload: dict[str, Any] = {
        "message": "docs(migration): record incoming package " + Path(path).stem,
        "content": base64.b64encode(content.encode("utf-8")).decode("ascii"),
        "branch": branch,
    }
    if current:
        payload["sha"] = current["sha"]
    request(
        token,
        "PUT",
        api_repo(repository, "/contents/" + encoded_path(path)),
        payload,
    )


def ensure_draft_pr(token: str, repository: str, base: str, branch: str, package_id: str, package: dict[str, Any]) -> dict[str, Any]:
    owner = repository.split("/", 1)[0]
    query = urllib.parse.urlencode(
        {"state": "open", "head": owner + ":" + branch, "base": base}
    )
    matches = request(token, "GET", api_repo(repository, "/pulls?" + query)) or []
    if matches:
        return {
            "number": matches[0]["number"],
            "url": matches[0].get("html_url"),
            "status": "existing-open-draft",
        }
    body = (
        "## Unified Flow migration receipt\n\n"
        f"Package: `{package_id}` (version `{package['version']}`)\n\n"
        f"Source: `{package['source']['repository']}@{package['source']['commit']}`\n\n"
        f"Contract: `{package['artifact']['contract']}`\n\n"
        "This PR contains the versioned migration-package envelope and evidence references only. "
        "It does not copy or execute source code, introduce a runtime dependency, or change an API. "
        "Review the target acceptance criteria and run this repository's native checks before merge.\n\n"
        "Generated by the Ivan-VHS Unified Flow coordinator. Critical contracts require architect review."
    )
    result = request(
        token,
        "POST",
        api_repo(repository, "/pulls"),
        {
            "title": "[MIGRATION] Receive " + package_id,
            "head": branch,
            "base": base,
            "draft": True,
            "maintainer_can_modify": True,
            "body": body,
        },
    )
    return {
        "number": result["number"],
        "url": result.get("html_url"),
        "status": "draft-pr-created",
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--package", type=Path, required=True)
    parser.add_argument("--token-env", default="IVAN_VHS_SYNC_TOKEN")
    parser.add_argument("--expected-source-repository")
    parser.add_argument("--expected-source-commit")
    args = parser.parse_args(argv)

    try:
        graph = read_json(GRAPH_PATH)
        graph_errors = validate_graph(graph)
        if graph_errors:
            raise MigrationFlowError("\n".join(graph_errors))
        package = read_json(args.package)
        errors = validate_package(package, graph)
        if errors:
            raise MigrationFlowError("\n".join(errors))
        if args.expected_source_repository and package["source"]["repository"] != args.expected_source_repository:
            raise MigrationFlowError("package source repository does not match dispatch payload")
        if args.expected_source_commit and package["source"]["commit"] != args.expected_source_commit:
            raise MigrationFlowError("package source commit does not match dispatch payload")

        token = os.environ.get(args.token_env, "")
        if not token:
            print(json.dumps({
                "status": "validated-no-write",
                "reason": f"{args.token_env} is not configured",
                "package_id": package["package_id"],
                "targets": [target["repository"] for target in package["targets"]],
            }, indent=2))
            return 0

        serialized = json.dumps(package, ensure_ascii=False, indent=2) + "\n"
        package_id = package["package_id"]
        branch = "migration/inbox-" + package_id
        results = []
        for target in package["targets"]:
            repository = target["repository"]
            metadata = request(token, "GET", api_repo(repository, ""))
            if not metadata:
                raise GitHubAPIError(f"target repository is not accessible: {repository}")
            base = metadata.get("default_branch") or "main"
            ensure_branch(token, repository, base, branch)
            receipt_path = RECEIPT_ROOT + "/" + package_id + ".json"
            current = read_branch_file(token, repository, receipt_path, branch)
            if current is None or current["content"] != serialized:
                write_branch_file(token, repository, receipt_path, branch, serialized, current)
            pr = ensure_draft_pr(token, repository, base, branch, package_id, package)
            results.append({"repository": repository, **pr, "receipt_path": receipt_path})
        print(json.dumps({"status": "draft-receipts-ready", "package_id": package_id, "results": results}, indent=2))
        return 0
    except (MigrationFlowError, GitHubAPIError, KeyError, OSError, ValueError) as error:
        print("ERROR: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
