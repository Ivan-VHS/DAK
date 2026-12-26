#!/usr/bin/env python3
"""Validate and synchronize the complete pinned Ivan-VHS source portfolio.

SHA-1 repositories are normal DAK gitlinks. SHA-256 repositories are cloned as
independent worktrees because their object IDs cannot be represented by a
SHA-1 superproject gitlink. Synchronization never builds or executes source.
"""
from __future__ import annotations

import argparse
import configparser
import json
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath
from typing import Any, Mapping, Sequence

SCHEMA = "dak.repository-federation.v3"
DEFAULT_ROOT = Path(__file__).resolve().parents[1]
EXPECTED = {
    "pytyliki": ("Ivan-VHS/Pytyliki", "MIT", "sha1", "git-submodule", "ecosystem/Pytyliki"),
    "reaper": ("Ivan-VHS/Reaper", "Apache-2.0", "sha1", "git-submodule", "ecosystem/Reaper"),
    "oplague": ("Ivan-VHS/OPlague", "Apache-2.0", "sha1", "git-submodule", "ecosystem/OPlague"),
    "ventusample": ("Ivan-VHS/VentuSample", "Apache-2.0", "sha1", "git-submodule", "ecosystem/VentuSample"),
    "kaskad": ("Ivan-VHS/Kaskad", "Apache-2.0", "sha1", "git-submodule", "ecosystem/Kaskad"),
    "sam": ("Ivan-VHS/SAM", "Apache-2.0", "sha256", "standalone-sha256-clone", "build/federation/SAM"),
    "potreby": ("Ivan-VHS/Potreby", "Apache-2.0", "sha256", "standalone-sha256-clone", "build/federation/Potreby"),
    "dind": ("Ivan-VHS/DIND", "Apache-2.0", "sha256", "standalone-sha256-clone", "build/federation/DIND"),
}
SHA1 = re.compile(r"^[0-9a-f]{40}$")
SHA256 = re.compile(r"^[0-9a-f]{64}$")


class FederationError(ValueError):
    """Invalid repository pin, checkout, or federation contract."""


def validate_manifest(data: Any) -> list[str]:
    """Validate the portfolio registry without requiring a Git checkout."""
    if not isinstance(data, dict):
        return ["registry root must be a JSON object"]
    fixed = {
        "schema": SCHEMA,
        "version": 3,
        "owner": "Ivan-VHS",
        "integration_host": "Ivan-VHS/DAK",
        "source_root": "ecosystem",
        "checkout_strategy": "pinned-hybrid-git",
    }
    errors = [
        f"{key}: expected {value!r}, got {data.get(key)!r}"
        for key, value in fixed.items()
        if data.get(key) != value
    ]
    repositories = data.get("repositories")
    if not isinstance(repositories, list) or len(repositories) != len(EXPECTED):
        return errors + [f"repositories must contain exactly {len(EXPECTED)} sources"]

    seen_ids: set[str] = set()
    seen_paths: set[str] = set()
    by_id: dict[str, Mapping[str, Any]] = {}
    for item in repositories:
        if not isinstance(item, dict):
            errors.append("each repository entry must be an object")
            continue
        project_id = item.get("id")
        if not isinstance(project_id, str) or project_id not in EXPECTED:
            errors.append(f"unexpected repository id: {project_id!r}")
            continue
        if project_id in seen_ids:
            errors.append(f"duplicate repository id: {project_id}")
        seen_ids.add(project_id)
        by_id[project_id] = item

        repository, license_id, object_format, checkout_kind, checkout_path = EXPECTED[project_id]
        if item.get("repository") != repository:
            errors.append(f"{project_id}: repository must be {repository}")
        if item.get("url") != f"https://github.com/{repository}.git":
            errors.append(f"{project_id}: non-canonical repository URL")
        if item.get("default_branch") != "main":
            errors.append(f"{project_id}: default_branch must be main")
        if item.get("license") != license_id:
            errors.append(f"{project_id}: expected license {license_id}")
        if item.get("license_file") not in ({"LICENSE", "LICENSE.rpr"} if project_id == "dind" else {"LICENSE"}):
            errors.append(f"{project_id}: unexpected upstream license file")
        if item.get("object_format") != object_format:
            errors.append(f"{project_id}: object_format must be {object_format}")
        pin = item.get("pinned_commit")
        pin_pattern = SHA1 if object_format == "sha1" else SHA256
        if not isinstance(pin, str) or not pin_pattern.fullmatch(pin):
            errors.append(f"{project_id}: pinned_commit must be a {object_format.upper()} object id")
        checkout = item.get("checkout")
        if not isinstance(checkout, dict):
            errors.append(f"{project_id}: checkout must be an object")
        else:
            if checkout.get("kind") != checkout_kind:
                errors.append(f"{project_id}: checkout kind must be {checkout_kind}")
            path = checkout.get("path")
            if path != checkout_path:
                errors.append(f"{project_id}: checkout path must be {checkout_path}")
            if not isinstance(path, str) or path in seen_paths:
                errors.append(f"{project_id}: duplicate or invalid checkout path")
            else:
                seen_paths.add(path)
                parsed = PurePosixPath(path)
                if parsed.is_absolute() or ".." in parsed.parts or "\\" in path:
                    errors.append(f"{project_id}: checkout path must stay inside the repository")
        for field in ("domain", "responsibility", "runtime_boundary", "build_system", "integration_status"):
            value = item.get(field)
            if not isinstance(value, str) or not value.strip():
                errors.append(f"{project_id}: {field} must be non-empty text")
        if item.get("auto_build") is not False or item.get("auto_execute") is not False:
            errors.append(f"{project_id}: auto_build and auto_execute must remain false")
        inventory = item.get("inventory")
        if not isinstance(inventory, dict):
            errors.append(f"{project_id}: inventory must be an object")
        else:
            for field in ("tree_entries", "tracked_files", "tracked_bytes", "hidden_files"):
                value = inventory.get(field)
                if not isinstance(value, int) or value < 0:
                    errors.append(f"{project_id}: inventory.{field} must be a non-negative integer")
    missing = set(EXPECTED) - seen_ids
    if missing:
        errors.append(f"missing repositories: {', '.join(sorted(missing))}")
    rules = data.get("shared_rules")
    if not isinstance(rules, list) or not rules or any(not isinstance(x, str) or not x.strip() for x in rules):
        errors.append("shared_rules must be a non-empty array of text")
    return errors


def load_registry(root: Path) -> dict[str, Any]:
    path = root / "federation" / "repositories.v3.json"
    try:
        if path.stat().st_size > 2 * 1024 * 1024:
            raise FederationError("portfolio registry exceeds the 2 MiB limit")
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise FederationError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise FederationError(f"invalid JSON in {path}: {error}") from error
    errors = validate_manifest(data)
    if errors:
        raise FederationError("\n".join(errors))
    return data


def parse_gitmodules(content: str) -> dict[str, dict[str, str]]:
    parser = configparser.ConfigParser(interpolation=None, strict=True)
    parser.optionxform = str.lower
    try:
        parser.read_string(content)
    except configparser.Error as error:
        raise FederationError(f"invalid .gitmodules: {error}") from error
    result: dict[str, dict[str, str]] = {}
    for section in parser.sections():
        match = re.fullmatch(r'submodule "([^"]+)"', section)
        if not match:
            raise FederationError(f"unexpected .gitmodules section: {section}")
        section_name = match.group(1)
        if section_name in result:
            raise FederationError(f"duplicate .gitmodules entry: {section_name}")
        result[section_name] = {
            "path": parser.get(section, "path", fallback=""),
            "url": parser.get(section, "url", fallback=""),
            "branch": parser.get(section, "branch", fallback=""),
        }
    return result


def _run_git(cwd: Path, *args: str, check: bool = True) -> subprocess.CompletedProcess[str]:
    try:
        result = subprocess.run(
            ["git", "-C", str(cwd), *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=900,
            check=False,
        )
    except FileNotFoundError as error:
        raise FederationError("Git is required to validate or synchronize the source portfolio") from error
    except subprocess.TimeoutExpired as error:
        raise FederationError(f"Git command timed out: {' '.join(args)}") from error
    if check and result.returncode:
        detail = (result.stderr or result.stdout or "unknown Git error").strip()
        raise FederationError(f"git {' '.join(args)} failed: {detail[:2000]}")
    return result


def validate_gitmodules(root: Path, repositories: Sequence[Mapping[str, Any]]) -> list[str]:
    try:
        found = parse_gitmodules((root / ".gitmodules").read_text(encoding="utf-8"))
    except OSError as error:
        return [f"cannot read .gitmodules: {error}"]
    except FederationError as error:
        return [str(error)]
    expected = {
        item["checkout"]["path"]: item
        for item in repositories
        if item["checkout"]["kind"] == "git-submodule"
    }
    errors: list[str] = []
    if set(found) != set(expected):
        errors.append(".gitmodules must contain exactly the five SHA-1 source submodules")
    for path, item in expected.items():
        entry = found.get(path)
        if entry is None:
            errors.append(f"missing .gitmodules entry: {path}")
            continue
        if entry["path"] != path:
            errors.append(f"{path}: .gitmodules path does not match")
        if entry["url"] != item["url"]:
            errors.append(f"{path}: .gitmodules URL does not match registry")
        if entry["branch"] not in ("", item["default_branch"]):
            errors.append(f"{path}: .gitmodules branch does not match registry")
    return errors


def validate_gitlinks(root: Path, repositories: Sequence[Mapping[str, Any]]) -> list[str]:
    if _run_git(root, "rev-parse", "--show-toplevel", check=False).returncode:
        return ["DAK source directory is not a Git working tree"]
    errors: list[str] = []
    for item in repositories:
        checkout = item["checkout"]
        if checkout["kind"] != "git-submodule":
            continue
        path = checkout["path"]
        result = _run_git(root, "ls-tree", "HEAD", path, check=False)
        fields = result.stdout.strip().split(None, 3)
        if result.returncode or len(fields) < 4:
            errors.append(f"missing Git tree entry: {path}")
            continue
        mode, object_type, sha, tree_path = fields
        if (mode, object_type, tree_path) != ("160000", "commit", path):
            errors.append(f"{path} must be a Git submodule entry (mode 160000)")
        if sha != item["pinned_commit"]:
            errors.append(f"{path} pin differs: registry={item['pinned_commit']} tree={sha}")
    return errors


def _checkout_state(root: Path, item: Mapping[str, Any]) -> dict[str, Any]:
    checkout = item["checkout"]
    path = root / checkout["path"]
    base = {
        "id": item["id"],
        "repository": item["repository"],
        "path": checkout["path"],
        "expected_commit": item["pinned_commit"],
        "object_format": item["object_format"],
        "checkout_kind": checkout["kind"],
    }
    git_marker = path / ".git"
    if not path.exists() or not git_marker.exists():
        return {**base, "actual_commit": None, "state": "not_initialized"}
    top = _run_git(path, "rev-parse", "--show-toplevel", check=False)
    if top.returncode or Path(top.stdout.strip()).resolve() != path.resolve():
        return {**base, "actual_commit": None, "state": "invalid_checkout"}
    fmt = _run_git(path, "rev-parse", "--show-object-format", check=False)
    if fmt.returncode or fmt.stdout.strip() != item["object_format"]:
        return {**base, "actual_commit": None, "actual_object_format": fmt.stdout.strip(), "state": "wrong_object_format"}
    remote = _run_git(path, "remote", "get-url", "origin", check=False)
    if remote.returncode or remote.stdout.strip() != item["url"]:
        return {**base, "actual_commit": None, "state": "wrong_remote"}
    head = _run_git(path, "rev-parse", "HEAD", check=False)
    if head.returncode:
        return {**base, "actual_commit": None, "state": "no_checkout"}
    dirty = _run_git(path, "status", "--porcelain", "--untracked-files=all", check=False)
    if dirty.returncode or dirty.stdout.strip():
        return {**base, "actual_commit": head.stdout.strip(), "state": "dirty"}
    actual = head.stdout.strip()
    if actual != item["pinned_commit"]:
        return {**base, "actual_commit": actual, "state": "commit_mismatch"}
    return {**base, "actual_commit": actual, "state": "ready"}


def status_report(root: Path, registry: Mapping[str, Any]) -> dict[str, Any]:
    states = [_checkout_state(root, item) for item in registry["repositories"]]
    return {
        "schema": "DAK.repository-federation-status.v3",
        "root": str(root),
        "repositories": states,
        "ready": sum(item["state"] == "ready" for item in states),
        "total": len(states),
    }


def _refuse_dirty_checkouts(root: Path, repositories: Sequence[Mapping[str, Any]]) -> None:
    for item in repositories:
        state = _checkout_state(root, item)
        if state["state"] == "dirty":
            raise FederationError(
                f"{item['checkout']['path']} contains local changes or untracked files. "
                "Commit or move them before synchronization; no source was updated."
            )
        if state["state"] in {"invalid_checkout", "wrong_object_format", "wrong_remote"}:
            raise FederationError(
                f"{item['checkout']['path']} is {state['state']}; resolve it manually before synchronization."
            )


def _sync_submodules(root: Path) -> None:
    _run_git(root, "submodule", "sync", "--recursive")
    _run_git(root, "submodule", "update", "--init", "--recursive", "--jobs", "4")


def _sync_sha256_clone(root: Path, item: Mapping[str, Any]) -> None:
    target = root / item["checkout"]["path"]
    target.parent.mkdir(parents=True, exist_ok=True)
    if not (target / ".git").exists():
        if target.exists() and any(target.iterdir()):
            raise FederationError(f"{target} exists and is not an empty Git checkout; refusing to overwrite it")
        if target.exists():
            target.rmdir()
        _run_git(root, "clone", "--no-checkout", item["url"], str(target))
    else:
        state = _checkout_state(root, item)
        if state["state"] not in {"ready", "commit_mismatch", "no_checkout"}:
            raise FederationError(f"{target} is not safe to synchronize: {state['state']}")
    fmt = _run_git(target, "rev-parse", "--show-object-format").stdout.strip()
    if fmt != "sha256":
        raise FederationError(f"{item['repository']} must use SHA-256 objects, Git reported {fmt!r}")
    remote = _run_git(target, "remote", "get-url", "origin").stdout.strip()
    if remote != item["url"]:
        raise FederationError(f"{target} origin differs from the pinned source URL")
    _run_git(target, "fetch", "--no-tags", "origin", item["pinned_commit"])
    _run_git(target, "checkout", "--detach", item["pinned_commit"])
    if (target / ".gitmodules").is_file():
        _run_git(target, "submodule", "sync", "--recursive")
        _run_git(target, "submodule", "update", "--init", "--recursive", "--jobs", "4")


def run_action(root: Path, action: str) -> dict[str, Any]:
    root = root.expanduser().resolve()
    registry = load_registry(root)
    repositories = registry["repositories"]
    errors = validate_gitmodules(root, repositories) + validate_gitlinks(root, repositories)
    if errors:
        raise FederationError("\n".join(errors))
    if action == "sync":
        _refuse_dirty_checkouts(root, repositories)
        _sync_submodules(root)
        for item in repositories:
            if item["checkout"]["kind"] == "standalone-sha256-clone":
                _sync_sha256_clone(root, item)
    report = status_report(root, registry)
    report["validated"] = True
    report["action"] = action
    return report


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("validate", "status", "sync"))
    parser.add_argument("--root", type=Path, default=DEFAULT_ROOT)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    try:
        report = run_action(args.root, args.action)
        if args.json:
            print(json.dumps(report, ensure_ascii=False, indent=2))
        else:
            print(f"DAK source federation: {args.action}")
            for item in report["repositories"]:
                print(
                    f"{item['state']:20} {item['id']:12} "
                    f"{item['actual_commit'] or 'not checked out'}"
                )
            print(f"Ready: {report['ready']}/{report['total']}")
        return 1 if args.action == "status" and report["ready"] != report["total"] else 0
    except (FederationError, OSError, ValueError) as error:
        if args.json:
            print(json.dumps({"schema": "DAK.repository-federation-error.v3", "error": str(error)},
                             ensure_ascii=False, indent=2), file=sys.stderr)
        else:
            print(f"DAK source federation: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
