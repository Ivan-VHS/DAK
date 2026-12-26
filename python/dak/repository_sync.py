"""DAK live repository synchronizer.

Mirrors all Git objects reachable from remote branches and open PR heads.
Remote repository content is indexed as data; it is never executed or activated.
"""
from __future__ import annotations

import argparse
import fcntl
import json
import os
import subprocess
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from contextlib import contextmanager
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Iterator
import re

REPOSITORY = "Ivan-VHS/DAK"
DEFAULT_BRANCH = "main"
REPOSITORY_URL = f"https://github.com/{REPOSITORY}.git"
API_PULLS_URL = f"https://api.github.com/repos/{REPOSITORY}/pulls"
DEFAULT_STATE_DIR = Path("/var/lib/dak-repository-sync")
SCHEMA = "ivan-vhs.dak-repository-live-sync.v1"
HISTORY_PREVIEW_LIMIT = 16
MAX_BRANCHES = 2048
MAX_OPEN_PULL_REQUESTS = 1000
GIT_TIMEOUT_SECONDS = 900
API_TIMEOUT_SECONDS = 30
_SHA_RE = re.compile(r"^(?:[0-9a-f]{40}|[0-9a-f]{64})$")


class SyncError(RuntimeError):
    """A repository sync failed without publishing a partial catalog."""


def utc_now() -> str:
    return datetime.now(timezone.utc).isoformat()


def _git_environment() -> dict[str, str]:
    env = os.environ.copy()
    env["GIT_TERMINAL_PROMPT"] = "0"
    env["GIT_CONFIG_NOSYSTEM"] = "1"
    env["GIT_CONFIG_GLOBAL"] = os.devnull
    env["GIT_ALLOW_PROTOCOL"] = "https"
    return env


def _run_process(
    command: list[str],
    *,
    timeout: int = GIT_TIMEOUT_SECONDS,
    input_text: str | None = None,
) -> str:
    try:
        result = subprocess.run(
            command,
            env=_git_environment(),
            input=input_text,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=timeout,
            check=False,
        )
    except FileNotFoundError as exc:
        raise SyncError("Git is required but was not found in PATH.") from exc
    except subprocess.TimeoutExpired as exc:
        raise SyncError(f"Command timed out after {timeout} seconds.") from exc
    if result.returncode != 0:
        detail = (result.stderr or result.stdout or "unknown error").strip()
        raise SyncError(f"Command failed ({result.returncode}): {detail[-2000:]}")
    return result.stdout.strip()


def _run_git(
    git_dir: Path,
    *arguments: str,
    timeout: int = GIT_TIMEOUT_SECONDS,
    input_text: str | None = None,
) -> str:
    command = [
        "git", "--no-pager",
        "-c", "core.hooksPath=/dev/null",
        "-c", "protocol.file.allow=never",
        "-c", "credential.helper=",
        "--git-dir", str(git_dir),
        *arguments,
    ]
    return _run_process(command, timeout=timeout, input_text=input_text)


def validate_pull_request(payload: dict[str, Any]) -> dict[str, Any]:
    """Keep only bounded metadata needed to fetch an open PR head."""
    number = payload.get("number")
    head = payload.get("head")
    base = payload.get("base")
    if not isinstance(number, int) or isinstance(number, bool) or number <= 0:
        raise SyncError("GitHub returned a pull request with an invalid number.")
    if payload.get("state") != "open":
        raise SyncError(f"Pull request #{number} is no longer open.")
    if not isinstance(head, dict) or not isinstance(base, dict):
        raise SyncError(f"Pull request #{number} has incomplete refs.")
    head_sha = head.get("sha")
    head_ref = head.get("ref")
    base_ref = base.get("ref")
    if not isinstance(head_sha, str) or not _SHA_RE.fullmatch(head_sha):
        raise SyncError(f"Pull request #{number} has an invalid head SHA.")
    if not isinstance(head_ref, str) or not head_ref or len(head_ref) > 250:
        raise SyncError(f"Pull request #{number} has an invalid head branch.")
    if not isinstance(base_ref, str) or not base_ref or len(base_ref) > 250:
        raise SyncError(f"Pull request #{number} has an invalid base branch.")
    head_repo = head.get("repo")
    owner_repo = head_repo.get("full_name") if isinstance(head_repo, dict) else None
    return {
        "number": number,
        "title": str(payload.get("title") or f"Pull request #{number}")[:500],
        "url": str(payload.get("html_url") or ""),
        "draft": bool(payload.get("draft", False)),
        "head_sha": head_sha.lower(),
        "head_ref": head_ref,
        "base_ref": base_ref,
        "head_repository": owner_repo if isinstance(owner_repo, str) else None,
        "updated_at": payload.get("updated_at"),
    }


def fetch_open_pull_requests() -> list[dict[str, Any]]:
    """Read all pages of open PR metadata from GitHub's REST API."""
    token = os.environ.get("GITHUB_TOKEN", "").strip()
    page = 1
    found: list[dict[str, Any]] = []
    while True:
        query = urllib.parse.urlencode(
            {"state": "open", "per_page": 100, "page": page}
        )
        headers = {
            "Accept": "application/vnd.github+json",
            "User-Agent": "DAK-Repository-Synchronizer/1.0",
            "X-GitHub-Api-Version": "2022-11-28",
        }
        if token:
            headers["Authorization"] = f"Bearer {token}"
        request = urllib.request.Request(f"{API_PULLS_URL}?{query}", headers=headers)
        try:
            with urllib.request.urlopen(request, timeout=API_TIMEOUT_SECONDS) as response:
                payload = json.loads(response.read().decode("utf-8"))
        except (urllib.error.URLError, urllib.error.HTTPError, TimeoutError) as exc:
            raise SyncError(f"Cannot retrieve open pull requests: {exc}") from exc
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise SyncError("GitHub returned invalid pull request JSON.") from exc
        if not isinstance(payload, list):
            raise SyncError("GitHub pull request response is not a JSON array.")
        found.extend(validate_pull_request(item) for item in payload)
        if len(found) > MAX_OPEN_PULL_REQUESTS:
            raise SyncError(
                f"Open PR count exceeds the configured cap ({MAX_OPEN_PULL_REQUESTS})."
            )
        if len(payload) < 100:
            break
        page += 1
    found.sort(key=lambda item: item["number"])
    return found


def _initialize_mirror(state_dir: Path) -> Path:
    git_dir = state_dir / "repository.git"
    if not (git_dir / "HEAD").is_file():
        git_dir.parent.mkdir(parents=True, exist_ok=True)
        _run_process(["git", "init", "--bare", str(git_dir)], timeout=60)
    remotes = _run_git(git_dir, "remote").splitlines()
    if "origin" not in remotes:
        _run_git(git_dir, "remote", "add", "origin", REPOSITORY_URL, timeout=30)
    else:
        current_url = _run_git(git_dir, "remote", "get-url", "origin", timeout=30)
        if current_url != REPOSITORY_URL:
            _run_git(git_dir, "remote", "set-url", "origin", REPOSITORY_URL, timeout=30)
    return git_dir


def _fetch_branches(git_dir: Path) -> list[str]:
    _run_git(
        git_dir, "fetch", "--atomic", "--no-tags", "--prune", "origin",
        "+refs/heads/*:refs/remotes/origin/*",
    )
    names = _run_git(
        git_dir, "for-each-ref", "--format=%(refname:strip=3)",
        "refs/remotes/origin",
    ).splitlines()
    names = sorted(name for name in names if name and name != "HEAD")
    if len(names) > MAX_BRANCHES:
        raise SyncError(f"Branch count exceeds the configured cap ({MAX_BRANCHES}).")
    if DEFAULT_BRANCH not in names:
        raise SyncError(f"Default branch {DEFAULT_BRANCH!r} is missing from origin.")
    for name in names:
        _run_git(git_dir, "check-ref-format", f"refs/heads/{name}", timeout=30)
    return names


def _fetch_pull_request_heads(
    git_dir: Path, pull_requests: list[dict[str, Any]]
) -> None:
    open_numbers = {item["number"] for item in pull_requests}
    refspecs = [
        f"+refs/pull/{number}/head:refs/remotes/pull/{number}"
        for number in sorted(open_numbers)
    ]
    if refspecs:
        _run_git(git_dir, "fetch", "--atomic", "--no-tags", "origin", *refspecs)

    stale_refs = _run_git(
        git_dir, "for-each-ref", "--format=%(refname)", "refs/remotes/pull"
    ).splitlines()
    stale_refs = [
        ref for ref in stale_refs
        if ref.startswith("refs/remotes/pull/")
        and ref.rsplit("/", 1)[-1].isdigit()
        and int(ref.rsplit("/", 1)[-1]) not in open_numbers
    ]
    if stale_refs:
        commands = "".join(f"delete {ref}\n" for ref in stale_refs)
        _run_git(git_dir, "update-ref", "--stdin", input_text=commands)


def _resolve_sha(git_dir: Path, ref: str) -> str:
    sha = _run_git(
        git_dir, "rev-parse", "--verify", "--end-of-options", f"{ref}^{{commit}}"
    ).lower()
    if not _SHA_RE.fullmatch(sha):
        raise SyncError(f"Git returned an invalid commit identifier for {ref}.")
    return sha


def build_revision_record(
    git_dir: Path,
    *,
    ref: str,
    name: str,
    kind: str,
    metadata: dict[str, Any] | None = None,
) -> dict[str, Any]:
    sha = _resolve_sha(git_dir, ref)
    commit_count = int(_run_git(git_dir, "rev-list", "--count", sha))
    raw_history = _run_git(
        git_dir, "log", "-n", str(HISTORY_PREVIEW_LIMIT),
        "--format=%H%x09%ct%x09%s", sha,
    )
    history: list[dict[str, Any]] = []
    for line in raw_history.splitlines():
        parts = line.split("\t", 2)
        if len(parts) != 3 or not _SHA_RE.fullmatch(parts[0]):
            continue
        try:
            committed_at = int(parts[1])
        except ValueError:
            continue
        history.append(
            {"sha": parts[0], "committed_at": committed_at, "subject": parts[2][:300]}
        )
    result: dict[str, Any] = {
        "kind": kind,
        "name": name,
        "git_ref": ref,
        "sha": sha,
        "commit_count_reachable": commit_count,
        "history_preview_limit": HISTORY_PREVIEW_LIMIT,
        "history": history,
        "source_available_locally": True,
        "execution_status": "indexed_not_executed",
    }
    if metadata:
        result.update(metadata)
    return result


def assemble_catalog(
    *,
    branches: list[dict[str, Any]],
    pull_requests: list[dict[str, Any]],
    commit_objects_reachable: int,
    previous: dict[str, Any] | None = None,
) -> dict[str, Any]:
    previous = previous or {}
    old_branches = previous.get("branches", [])
    old_prs = previous.get("open_pull_requests", [])
    old_branch_shas = {
        item.get("name"): item.get("sha")
        for item in old_branches if isinstance(item, dict)
    } if isinstance(old_branches, list) else {}
    old_pr_shas = {
        item.get("number"): item.get("sha")
        for item in old_prs if isinstance(item, dict)
    } if isinstance(old_prs, list) else {}
    changed_branches = [
        item["name"] for item in branches
        if old_branch_shas.get(item["name"]) != item["sha"]
    ]
    changed_prs = [
        item["number"] for item in pull_requests
        if old_pr_shas.get(item["number"]) != item["sha"]
    ]
    main = next(item for item in branches if item["name"] == DEFAULT_BRANCH)
    return {
        "schema": SCHEMA,
        "schema_version": 1,
        "repository": {
            "full_name": REPOSITORY,
            "url": f"https://github.com/{REPOSITORY}",
            "default_branch": DEFAULT_BRANCH,
        },
        "synced_at": utc_now(),
        "sync_mode": "read_only_git_mirror",
        "counts": {
            "branches": len(branches),
            "open_pull_requests": len(pull_requests),
            "unique_reachable_commits": commit_objects_reachable,
            "changed_branch_heads": len(changed_branches),
            "changed_pull_request_heads": len(changed_prs),
        },
        "stable_candidate": {
            "branch": DEFAULT_BRANCH,
            "sha": main["sha"],
            "status": "indexed_waiting_for_signed_release",
        },
        "branches": branches,
        "open_pull_requests": pull_requests,
        "changes_since_previous_sync": {
            "branches": changed_branches,
            "pull_requests": changed_prs,
        },
        "safety": {
            "repository_code_executed": False,
            "build_scripts_executed": False,
            "git_hooks_executed": False,
            "submodules_initialized": False,
            "pull_requests_merged": False,
            "active_system_slot_written": False,
            "user_data_modified": False,
        },
        "activation": {
            "status": "not_connected",
            "reason": "native A/B slot writer and boot-health integration are not yet implemented",
            "automatic_reboot": False,
            "last_known_good_preserved": True,
        },
    }


def write_catalog(state_dir: Path, catalog: dict[str, Any]) -> Path:
    state_dir.mkdir(parents=True, exist_ok=True)
    destination = state_dir / "catalog.json"
    fd, temporary_name = tempfile.mkstemp(
        prefix=".catalog-", suffix=".tmp", dir=str(state_dir)
    )
    temporary = Path(temporary_name)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as stream:
            json.dump(catalog, stream, ensure_ascii=False, indent=2, sort_keys=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.chmod(temporary, 0o640)
        os.replace(temporary, destination)
        try:
            directory_fd = os.open(state_dir, os.O_RDONLY)
            try:
                os.fsync(directory_fd)
            finally:
                os.close(directory_fd)
        except OSError:
            pass
    finally:
        temporary.unlink(missing_ok=True)
    return destination


@contextmanager
def sync_lock(state_dir: Path) -> Iterator[None]:
    """Serialize sync runs; the kernel releases the lock after a crash."""
    state_dir.mkdir(parents=True, exist_ok=True)
    lock_path = state_dir / "sync.lock"
    fd = os.open(lock_path, os.O_CREAT | os.O_RDWR, 0o600)
    try:
        try:
            fcntl.flock(fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError as exc:
            raise SyncError(f"Another sync is already running ({lock_path}).") from exc
        os.ftruncate(fd, 0)
        os.write(fd, f"{os.getpid()}\n".encode("ascii"))
        os.fsync(fd)
        yield
    finally:
        try:
            fcntl.flock(fd, fcntl.LOCK_UN)
        finally:
            os.close(fd)


def _load_previous_catalog(state_dir: Path) -> dict[str, Any] | None:
    path = state_dir / "catalog.json"
    if not path.exists():
        return None
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise SyncError(f"Existing catalog is unreadable; refusing to overwrite it: {exc}") from exc
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        raise SyncError("Existing catalog has an unknown schema; refusing to overwrite it.")
    return data


def sync_repository(state_dir: Path = DEFAULT_STATE_DIR) -> dict[str, Any]:
    state_dir = state_dir.expanduser().resolve()
    with sync_lock(state_dir):
        previous = _load_previous_catalog(state_dir)
        git_dir = _initialize_mirror(state_dir)
        branch_names = _fetch_branches(git_dir)
        pull_metadata = fetch_open_pull_requests()
        _fetch_pull_request_heads(git_dir, pull_metadata)

        branch_records = [
            build_revision_record(
                git_dir,
                ref=f"refs/remotes/origin/{name}",
                name=name,
                kind="branch",
            )
            for name in branch_names
        ]

        pr_records: list[dict[str, Any]] = []
        for item in pull_metadata:
            ref = f"refs/remotes/pull/{item['number']}"
            actual_sha = _resolve_sha(git_dir, ref)
            if actual_sha != item["head_sha"]:
                raise SyncError(
                    f"Pull request #{item['number']} moved during fetch; retry the sync."
                )
            metadata = {
                "number": item["number"],
                "title": item["title"],
                "url": item["url"],
                "draft": item["draft"],
                "head_ref": item["head_ref"],
                "base_ref": item["base_ref"],
                "head_repository": item["head_repository"],
                "updated_at": item["updated_at"],
            }
            pr_records.append(
                build_revision_record(
                    git_dir,
                    ref=ref,
                    name=f"PR-{item['number']}",
                    kind="pull_request",
                    metadata=metadata,
                )
            )

        unique_commits = int(_run_git(git_dir, "rev-list", "--all", "--count"))
        catalog = assemble_catalog(
            branches=branch_records,
            pull_requests=pr_records,
            commit_objects_reachable=unique_commits,
            previous=previous,
        )
        catalog_path = write_catalog(state_dir, catalog)
        catalog["catalog_path"] = str(catalog_path)
        return catalog


def show_status(state_dir: Path) -> int:
    path = state_dir.expanduser().resolve() / "catalog.json"
    if not path.is_file():
        print(json.dumps({"status": "not_synced", "catalog_path": str(path)}, indent=2))
        return 1
    try:
        catalog = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise SyncError(f"Cannot read sync catalog: {exc}") from exc
    summary = {
        "status": "indexed",
        "synced_at": catalog.get("synced_at"),
        "repository": catalog.get("repository"),
        "counts": catalog.get("counts"),
        "stable_candidate": catalog.get("stable_candidate"),
        "activation": catalog.get("activation"),
        "catalog_path": str(path),
    }
    print(json.dumps(summary, ensure_ascii=False, indent=2))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Mirror DAK branches, full Git history and open pull requests."
    )
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--sync-once", action="store_true", help="perform one sync and exit")
    mode.add_argument("--status", action="store_true", help="show the last sync catalog")
    parser.add_argument(
        "--state-dir", type=Path, default=DEFAULT_STATE_DIR,
        help=f"persistent mirror/catalog directory (default: {DEFAULT_STATE_DIR})",
    )
    args = parser.parse_args(argv)
    try:
        if args.status:
            return show_status(args.state_dir)
        catalog = sync_repository(args.state_dir)
        print(
            json.dumps(
                {
                    "status": "synced",
                    "synced_at": catalog["synced_at"],
                    "counts": catalog["counts"],
                    "stable_candidate": catalog["stable_candidate"],
                    "catalog_path": catalog["catalog_path"],
                    "activation": catalog["activation"],
                },
                ensure_ascii=False,
                indent=2,
            )
        )
        return 0
    except (SyncError, OSError, ValueError) as exc:
        print(f"dak-repository-sync: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
