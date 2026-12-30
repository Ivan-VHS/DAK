#!/usr/bin/env python3
"""Materialize all eleven pinned Ivan-VHS source repositories as ordinary files in DAK.

Every source is exported from its exact upstream commit into source-portfolio/.
No gitlinks remain, no upstream .git directory is copied, and no source is
built or executed. SHA-1 and SHA-256 upstream repositories are both supported.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any, Mapping, Sequence

SCHEMA = "dak.repository-federation.v2"
EXPECTED_PROJECTS = {
    "pytyliki": ("Ivan-VHS/Pytyliki", "MIT", "ecosystem/Pytyliki"),
    "reaper": ("Ivan-VHS/Reaper", "Apache-2.0", "ecosystem/Reaper"),
    "oplague": ("Ivan-VHS/OPlague", "Apache-2.0", "ecosystem/OPlague"),
    "ventusample": ("Ivan-VHS/VentuSample", "Apache-2.0", "ecosystem/VentuSample"),
    "kaskad": ("Ivan-VHS/Kaskad", "Apache-2.0", "ecosystem/Kaskad"),
}
PIN = re.compile(r"^[0-9a-f]{40}$")
DEFAULT_ROOT = Path(__file__).resolve().parents[1]
REGISTRY_RELATIVE = Path("federation/repositories.v5.json")
MATERIALIZATION_RELATIVE = Path("federation/source-materialization.v5.json")
SOURCE_ROOT = Path("source-portfolio")
SHA1 = re.compile(r"^[0-9a-f]{40}$")
SHA256 = re.compile(r"^[0-9a-f]{64}$")

EXPECTED = {
    "pytyliki": ("Ivan-VHS/Pytyliki", "MIT", "sha1", "Pytyliki", "LICENSE"),
    "reaper": ("Ivan-VHS/Reaper", "Apache-2.0", "sha1", "Reaper", "LICENSE"),
    "oplague": ("Ivan-VHS/OPlague", "Apache-2.0", "sha1", "OPlague", "LICENSE"),
    "ventusample": ("Ivan-VHS/VentuSample", "Apache-2.0", "sha1", "VentuSample", "LICENSE"),
    "kaskad": ("Ivan-VHS/Kaskad", "Apache-2.0", "sha1", "Kaskad", "LICENSE"),
    "sam": ("Ivan-VHS/SAM", "Apache-2.0", "sha256", "SAM", "LICENSE"),
    "potreby": ("Ivan-VHS/Potreby", "Apache-2.0", "sha256", "Potreby", "LICENSE"),
    "dind": ("Ivan-VHS/DIND", "Apache-2.0", "sha256", "DIND", "LICENSE.rpr"),
    "noi": ("Ivan-VHS/Noi", "MIT", "sha256", "Noi", "LICENSE"),
    "builder-upt": ("Ivan-VHS/Builder-UPT", "MIT", "sha256", "Builder-UPT", "LICENSE"),
    "kungen": ("Ivan-VHS/Kungen", "Apache-2.0", "sha256", "Kungen", "LICENSE"),
}


class FederationError(ValueError):
    """Invalid repository pin, checkout, overlay or federation contract."""


def _git(cwd: Path, *args: str, check: bool = True, timeout: int = 1800) -> str:
    try:
        result = subprocess.run(
            ["git", "-C", str(cwd), *args],
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except FileNotFoundError as error:
        raise PortfolioError("Git is required to materialize the source portfolio") from error
    except subprocess.TimeoutExpired as error:
        raise PortfolioError(f"Git timed out: {' '.join(args)}") from error
    if check and result.returncode:
        detail = (result.stderr or result.stdout or "unknown Git error").strip()
        raise PortfolioError(f"git {' '.join(args)} failed: {detail[:2500]}")
    return result.stdout


def _load_json(path: Path, label: str) -> dict[str, Any]:
    try:
        if path.stat().st_size > 2 * 1024 * 1024:
            raise PortfolioError(f"{label} exceeds the 2 MiB safety limit")
        value = json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise PortfolioError(f"cannot read {label}: {error}") from error
    except json.JSONDecodeError as error:
        raise PortfolioError(f"invalid JSON in {label}: {error}") from error
    if not isinstance(value, dict):
        raise PortfolioError(f"{label} root must be a JSON object")
    return value


def _safe_repo_path(value: Any) -> bool:
    if not isinstance(value, str) or not value or "\\" in value:
        return False
    parsed = PurePosixPath(value)
    return not parsed.is_absolute() and ".." not in parsed.parts and "." not in parsed.parts


def validate_manifest(data: Any) -> list[str]:
    """Validate the canonical v2 registry independently of a Git checkout."""
    if not isinstance(data, dict):
        return ["repository registry must be a JSON object"]

    required = {
        "schema": SCHEMA, "version": 1, "owner": "Ivan-VHS",
        "integration_host": "DAK", "checkout_strategy": "git-submodules",
        "projects_root": "ecosystem",
    }
    errors = [
        f"{key}: expected {value!r}, got {data.get(key)!r}"
        for key, value in required.items()
        if data.get(key) != value
    ]
    projects = data.get("repositories")
    if not isinstance(projects, list) or len(projects) != len(EXPECTED_PROJECTS):
        return errors + [f"repositories must contain exactly {len(EXPECTED_PROJECTS)} upstream sources"]

    seen_ids: set[str] = set()
    seen_paths: set[str] = set()
    seen_overlays: set[str] = set()
    by_id: dict[str, Mapping[str, Any]] = {}

    for item in projects:
        if not isinstance(item, dict):
            errors.append("every repository entry must be an object")
            continue

        project_id = item.get("id")
        if not isinstance(project_id, str) or project_id not in EXPECTED:
            errors.append(f"unexpected repository id: {project_id!r}")
            continue
        if project_id in seen:
            errors.append(f"duplicate repository id: {project_id}")
        seen_ids.add(project_id)
        by_id[project_id] = item

        expected = EXPECTED_PROJECTS.get(project_id)
        if expected is None:
            errors.append(f"unexpected repository id: {project_id}")
            expected_repository = None
            expected_license = None
            upstream_name = None
        else:
            expected_repository, expected_license, upstream_name = expected
            if item.get("repository") != expected_repository:
                errors.append(f"{project_id}: repository must be {expected_repository}")
            if item.get("license") != expected_license:
                errors.append(f"{project_id}: expected upstream license {expected_license}")

        expected_path = expected[2] if expected else f"ecosystem/{project_id}"
        path = item.get("path")
        if path != expected_path:
            errors.append(f"{project_id}: authoritative upstream checkout must be {expected_path}")
        if not _safe_repo_path(path):
            errors.append(f"{project_id}: upstream path is unsafe")
        elif path in seen_paths:
            errors.append(f"{project_id}: duplicate upstream checkout path {path}")
        else:
            seen_paths.add(path)

        expected_overlay = f"projects/{project_id}"
        overlay = item.get("overlay_path")
        if overlay != expected_overlay:
            errors.append(f"{project_id}: Duck-owned overlay must be {expected_overlay}")
        if not _safe_repo_path(overlay):
            errors.append(f"{project_id}: overlay path is unsafe")
        elif overlay in seen_overlays:
            errors.append(f"{project_id}: duplicate Duck-owned overlay path {overlay}")
        else:
            seen_overlays.add(overlay)
        if path and overlay and path == overlay:
            errors.append(f"{project_id}: upstream checkout and local overlay must be separate")

        expected_url = f"https://github.com/{expected_repository}.git" if expected_repository else ""
        if item.get("url") != expected_url:
            errors.append(f"{project_id}: repository URL must be {expected_url}")
        if item.get("license") != license_id:
            errors.append(f"{project_id}: expected license {license_id}")
        if item.get("license_file") != license_file:
            errors.append(f"{project_id}: license_file must be {license_file}")
        if item.get("default_branch") != "main":
            errors.append(f"{project_id}: default_branch must be main")
        if not isinstance(item.get("pinned_commit"), str) or not PIN.fullmatch(item["pinned_commit"]):
            errors.append(f"{project_id}: pinned_commit must be a 40-character lowercase Git SHA")
        if item.get("license_file") != "LICENSE":
            errors.append(f"{project_id}: license_file must preserve the upstream LICENSE")
        for field in ("domain", "responsibility", "runtime_boundary", "build_system"):
            if not _is_text(item.get(field)):
                errors.append(f"{project_id}: {field} must be non-empty text")
        modes = item.get("integration_mode")
        if not isinstance(modes, list) or not modes or not all(_is_text(value) for value in modes):
            errors.append(f"{project_id}: integration_mode must be a non-empty text array")

        for field in ("depends_on", "optional_dependencies"):
            values = item.get(field)
            if not isinstance(values, list) or not all(isinstance(value, str) for value in values):
                errors.append(f"{project_id}: {field} must be an array of repository IDs")
            elif len(set(values)) != len(values):
                errors.append(f"{project_id}: {field} contains duplicate IDs")

        expected_status = "native-workbench" if project_id == "reaper" else "source-pinned-only"
        if item.get("integration_status") != expected_status:
            errors.append(f"{project_id}: integration_status must be {expected_status!r}")
        if item.get("auto_build") is not False or item.get("auto_execute") is not False:
            errors.append(f"{project_id}: automatic build and execution must remain disabled")

        path = item.get("path")
        if path != expected_path:
            errors.append(f"{project_id}: materialized path must be {expected_path}")
        if not isinstance(path, str) or path in paths:
            errors.append(f"{project_id}: duplicated or invalid materialized path")
        else:
            paths.add(path)
            parsed = PurePosixPath(path)
            if parsed.is_absolute() or ".." in parsed.parts or "\\" in path:
                errors.append(f"{project_id}: path must remain inside the DAK repository")

        for field in ("domain", "responsibility", "runtime_boundary", "build_system"):
            value = item.get(field)
            if not isinstance(value, str) or not value.strip():
                errors.append(f"{project_id}: {field} must be non-empty text")
        if item.get("auto_build") is not False or item.get("auto_execute") is not False:
            errors.append(f"{project_id}: auto_build and auto_execute must both be false")

        inventory = item.get("inventory")
        if not isinstance(inventory, dict):
            errors.append(f"{project_id}: inventory must be an object")
        else:
            for key in ("tree_entries", "tracked_files", "tracked_bytes", "hidden_files"):
                value = inventory.get(key)
                if not isinstance(value, int) or value < 0:
                    errors.append(f"{project_id}: inventory.{key} must be a non-negative integer")

    missing = set(EXPECTED) - seen
    if missing:
        errors.append(f"missing repositories: {', '.join(sorted(missing))}")

    for project_id, item in by_id.items():
        for field in ("depends_on", "optional_dependencies"):
            dependencies = item.get(field, [])
            if not isinstance(dependencies, list):
                continue
            for dependency in dependencies:
                if dependency == project_id:
                    errors.append(f"{project_id}: a repository cannot depend on itself")
                elif dependency not in EXPECTED_PROJECTS:
                    errors.append(f"{project_id}: unknown dependency {dependency!r}")

    if len(seen_ids) == len(EXPECTED_PROJECTS):
        state: dict[str, int] = {}

        def visit(project_id: str) -> None:
            marker = state.get(project_id, 0)
            if marker == 1:
                errors.append(f"dependency cycle detected at {project_id}")
                return
            if marker == 2:
                return
            state[project_id] = 1
            item = by_id.get(project_id, {})
            dependencies: list[str] = []
            for field in ("depends_on", "optional_dependencies"):
                values = item.get(field, [])
                if isinstance(values, list):
                    dependencies.extend(value for value in values if isinstance(value, str))
            for dependency in dependencies:
                if dependency in by_id:
                    visit(dependency)
            state[project_id] = 2

        for project_id in sorted(by_id):
            visit(project_id)

    rules = data.get("shared_rules")
    if not isinstance(rules, list) or not rules or not all(_is_text(rule) for rule in rules):
        errors.append("shared_rules must be a non-empty array of non-empty strings")
    return errors


def load_registry(root: Path) -> dict[str, Any]:
    path = root / "federation" / "repositories.v2.json"
    try:
        if path.stat().st_size > 2 * 1024 * 1024:
            raise FederationError("repository registry exceeds the 2 MiB limit")
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as error:
        raise FederationError(f"cannot read {path}: {error}") from error
    except json.JSONDecodeError as error:
        raise FederationError(f"invalid JSON in {path}: {error}") from error
    errors = validate_manifest(data)
    if errors:
        raise PortfolioError("\n".join(errors))
    return registry


def _safe_extract(archive_path: Path, destination: Path) -> None:
    destination.mkdir(parents=True, exist_ok=True)
    try:
        parser.read_string(content)
    except configparser.Error as error:
        raise FederationError(f"invalid .gitmodules: {error}") from error
    result: dict[str, dict[str, str]] = {}
    for section in parser.sections():
        match = re.fullmatch(r'submodule "([^"]+)"', section)
        if not match:
            raise FederationError(f"unexpected .gitmodules section: {section}")
        name = match.group(1)
        if name in result:
            raise FederationError(f"duplicate .gitmodules entry: {name}")
        result[name] = {
            "path": parser.get(section, "path", fallback=""),
            "url": parser.get(section, "url", fallback=""),
            "branch": parser.get(section, "branch", fallback=""),
        }
    return result


def validate_gitmodules(root: Path, projects: Sequence[Mapping[str, Any]]) -> list[str]:
    try:
        found = parse_gitmodules((root / ".gitmodules").read_text(encoding="utf-8"))
    except OSError as error:
        return [f"cannot read .gitmodules: {error}"]
    except FederationError as error:
        return [str(error)]

    errors: list[str] = []
    expected = {item["path"]: item for item in projects}
    if set(found) != set(expected):
        unexpected = sorted(set(found) - set(expected))
        missing = sorted(set(expected) - set(found))
        errors.append(f".gitmodules entries differ from the v2 registry (unexpected={unexpected}, missing={missing})")
    for project_path, project in expected.items():
        entry = found.get(project_path)
        if entry is None:
            continue
        if entry["path"] != project_path:
            errors.append(f"{project_path}: .gitmodules path does not match its section")
        if entry["url"] != project["url"]:
            errors.append(f"{project_path}: .gitmodules URL differs from the registry")
        if entry["branch"] not in ("", project["default_branch"]):
            errors.append(f"{project_path}: .gitmodules branch differs from the registry")
    return errors


def _git(root: Path, *args: str, check: bool = True) -> subprocess.CompletedProcess[str]:
    try:
        result = subprocess.run(
            ["git", "-C", str(root), *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=300,
            check=False,
        )


def validate_gitlinks(root: Path, projects: Sequence[Mapping[str, Any]]) -> list[str]:
    if _git(root, "rev-parse", "--show-toplevel", check=False).returncode:
        return ["DAK source directory is not a Git working tree"]

    errors: list[str] = []
    expected = {item["path"]: item for item in projects}
    for path, project in expected.items():
        result = _git(root, "ls-tree", "HEAD", path, check=False)
        if result.returncode:
            errors.append(f"cannot inspect pinned Git entry for {path}")
            continue
        fields = result.stdout.strip().split(None, 3)
        if len(fields) < 4:
            errors.append(f"missing upstream submodule Git entry: {path}")
            continue
        mode, object_type, sha, actual_path = fields
        if mode != "160000" or object_type != "commit":
            errors.append(f"{path} must be an upstream Git submodule entry (mode 160000)")
        if sha != project["pinned_commit"]:
            errors.append(f"{path} pin differs: registry={project['pinned_commit']} Git tree={sha}")
        if actual_path != path:
            errors.append(f"unexpected Git tree path for {path}")

    tree = _git(root, "ls-tree", "-r", "--full-tree", "HEAD", check=False)
    if tree.returncode:
        errors.append("cannot enumerate Git tree to check for duplicate source submodules")
        return errors
    actual_gitlinks: set[str] = set()
    for line in tree.stdout.splitlines():
        metadata, separator, path = line.partition("\t")
        fields = metadata.split()
        if separator and len(fields) == 3 and fields[0] == "160000":
            actual_gitlinks.add(path)
    unexpected = sorted(actual_gitlinks - set(expected))
    if unexpected:
        errors.append(f"unexpected submodule Gitlinks outside ecosystem/: {unexpected}")
    return errors


def validate_overlay_trees(root: Path, projects: Sequence[Mapping[str, Any]]) -> list[str]:
    errors: list[str] = []
    for project in projects:
        path = project["overlay_path"]
        result = _git(root, "ls-tree", "HEAD", path, check=False)
        if result.returncode:
            errors.append(f"cannot inspect Duck-owned overlay {path}")
            continue
        fields = result.stdout.strip().split(None, 3)
        if len(fields) < 4 or fields[0] != "040000" or fields[1] != "tree" or fields[3] != path:
            errors.append(f"{path} must remain a normal Duck-owned Git tree, not an upstream submodule")
    return errors

    _git(root, "clone", "--no-checkout", "--depth=1", "--no-tags", url, str(checkout))
    object_format = _git(checkout, "rev-parse", "--show-object-format").strip()
    if object_format != item["object_format"]:
        raise PortfolioError(
            f"{repository}: expected {item['object_format']} objects, got {object_format}"
        )
    origin = _git(checkout, "remote", "get-url", "origin").strip()
    if origin != url:
        raise PortfolioError(f"{repository}: cloned origin does not match the canonical URL")

def _submodule_states(root: Path, projects: Sequence[Mapping[str, Any]]) -> list[dict[str, Any]]:
    result = _git(root, "submodule", "status", "--recursive", check=False)
    lines = result.stdout.splitlines() if result.returncode == 0 else []
    by_path: dict[str, tuple[str, str]] = {}
    for line in lines:
        if len(line) < 42:
            continue
        marker = line[0]
        parts = line[1:].split(None, 2)
        if len(parts) >= 2:
            by_path[parts[1]] = (marker, parts[0])
    states = []
    for project in projects:
        marker, actual = by_path.get(project["path"], ("-", ""))
        label = {
            " ": "ready",
            "-": "not_initialized",
            "+": "checkout_differs_from_pin",
            "U": "merge_conflict",
        }.get(marker, "unknown")
        states.append({
            "id": project["id"],
            "path": project["path"],
            "overlay_path": project["overlay_path"],
            "repository": project["repository"],
            "expected_commit": project["pinned_commit"],
            "actual_commit": actual or None,
            "state": label,
        })
    return states

    nested = _git(checkout, "ls-tree", "-r", pin)
    if any(line.startswith("160000 commit ") for line in nested.splitlines()):
        raise PortfolioError(
            f"{repository}: nested Git submodules need an explicit inclusion policy; refusing a partial export"
        )

    _git(checkout, "archive", "--format=tar", f"--output={archive_path}", pin)
    _safe_extract(archive_path, export)
    counts = _file_inventory(export)
    expected = item["inventory"]
    for key in ("tracked_files", "tracked_bytes", "hidden_files"):
        if counts[key] != expected[key]:
            raise PortfolioError(
                f"{repository}: exported {key}={counts[key]}, inventory expects {expected[key]}"
            )
    return {
        "schema": "DAK.repository-federation-status.v2",
        "root": str(root),
        "layers": [
            {"id": "upstream", "path": "ecosystem", "authority": "pinned external source checkouts"},
            {"id": "contracts", "path": "federation", "authority": "Duck-owned manifests, schemas and evidence; no source submodules"},
            {"id": "local-overlays", "path": "projects", "authority": "Duck-owned integrations and adaptations; never overwritten by submodule sync"},
        ],
        "repositories": _submodule_states(root, registry["repositories"]),
        "recursive_submodule_status": result.stdout.splitlines(),
    }


def sync_sources(root: Path, registry: Mapping[str, Any]) -> dict[str, Any]:
    root = root.resolve()
    marker = root / MATERIALIZATION_RELATIVE
    marker_exists = marker.is_file() or (root / "federation" / "source-materialization.v4.json").is_file()

    # Refuse to replace any manually edited materialized copy.
    for item in registry["repositories"]:
        target = root / item["path"]
        _check_no_dirty_source(root, target, marker_exists)

    build_root = root / "build"
    build_root.mkdir(parents=True, exist_ok=True)
    materialized: list[dict[str, Any]] = []

    with tempfile.TemporaryDirectory(prefix="duck-source-portfolio-", dir=build_root) as temporary:
        temporary_root = Path(temporary)
        for item in registry["repositories"]:
            exported = _export_one(root, item, temporary_root)
            target = root / item["path"]
            staged = temporary_root / f"staged-{item['id']}"
            shutil.move(str(temporary_root / f"export-{item['id']}"), staged)
            if target.exists():
                shutil.rmtree(target)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(staged), target)
            materialized.append(exported)

    record = {
        "schema": "dak.source-materialization.v5",
        "version": 5,
        "source_root": "source-portfolio",
        "repositories": materialized,
        "verification": {
            "all_sources_at_exact_commit": True,
            "hidden_tracked_files_included": True,
            "upstream_git_metadata_copied": False,
            "upstream_file_paths_preserved": True,
            "licenses_preserved": True,
            "automatic_build": False,
            "automatic_execution": False,
        },
    }
    marker.parent.mkdir(parents=True, exist_ok=True)
    temporary_marker = marker.with_name(marker.name + ".tmp")
    temporary_marker.write_text(
        json.dumps(record, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )
    os.replace(temporary_marker, marker)
    return record


def status_report(root: Path, registry: Mapping[str, Any]) -> dict[str, Any]:
    root = root.resolve()
    marker_path = root / MATERIALIZATION_RELATIVE
    marker = None
    if marker_path.is_file():
        try:
            marker = _load_json(marker_path, str(MATERIALIZATION_RELATIVE))
        except PortfolioError:
            marker = None

    rows: list[dict[str, Any]] = []
    for item in registry["repositories"]:
        target = root / item["path"]
        if not target.is_dir():
            state = "not_materialized"
            actual: dict[str, int] | None = None
        else:
            actual = _file_inventory(target)
            expected = item["inventory"]
            state = "ready" if all(
                actual[key] == expected[key]
                for key in ("tracked_files", "tracked_bytes", "hidden_files")
            ) else "inventory_mismatch"
            if marker is None:
                state = "missing_materialization_record"
            else:
                recorded = {
                    row.get("id"): row
                    for row in marker.get("repositories", [])
                    if isinstance(row, dict)
                }.get(item["id"])
                if not recorded or recorded.get("commit") != item["pinned_commit"]:
                    state = "pin_record_mismatch"
        rows.append({
            "id": item["id"],
            "repository": item["repository"],
            "path": item["path"],
            "expected_commit": item["pinned_commit"],
            "actual_inventory": actual,
            "state": state,
        })

    return {
        "schema": "dak.source-portfolio-status.v5",
        "repositories": rows,
        "ready": sum(row["state"] == "ready" for row in rows),
        "total": len(rows),
        "materialization_record": marker is not None,
    }


def run_action(root: Path, action: str) -> dict[str, Any]:
    root = root.expanduser().resolve()
    registry = load_registry(root)
    projects = registry["repositories"]
    errors = (
        validate_gitmodules(root, projects)
        + validate_gitlinks(root, projects)
        + validate_overlay_trees(root, projects)
    )
    if errors:
        raise FederationError("\n".join(errors))
    if action == "sync":
        sync = sync_sources(root, registry)
        report = status_report(root, registry)
        report["materialized"] = sync
    else:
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
        root = args.root.expanduser().resolve()
        registry = load_registry(root)
        if args.action == "validate":
            result: dict[str, Any] = {
                "schema": "dak.source-portfolio-validation.v5",
                "validated": True,
                "repositories": len(registry["repositories"]),
                "action": "validate",
            }
        else:
            print(f"DAK repository federation: {args.action}")
            for item in report["repositories"]:
                print(f"{item['state']:28} {item['id']:12} {item['actual_commit'] or 'not cloned'}")
            print("Upstream pins, federation boundaries and Duck-owned overlays: passed")
        incomplete = any(item["state"] != "ready" for item in report["repositories"])
        return 1 if args.action == "status" and incomplete else 0
    except (FederationError, OSError, ValueError) as error:
        if args.json:
            print(json.dumps({
                "schema": "DAK.repository-federation-error.v2",
                "error": str(error),
            }, ensure_ascii=False, indent=2), file=sys.stderr)
        else:
            print(f"DAK source portfolio: {args.action}")
            if args.action == "validate":
                print(f"Registry valid: {len(registry['repositories'])} repositories.")
            else:
                for item in result["repositories"]:
                    counts = item.get("actual_inventory") or {}
                    print(
                        f"{item['state']:28} {item['id']:12} "
                        f"{counts.get('tracked_files', 0):>6} files"
                    )
                print(f"Ready: {result['ready']}/{result['total']}")
        return 1 if args.action == "status" and result["ready"] != result["total"] else 0
    except (PortfolioError, OSError, ValueError, subprocess.SubprocessError) as error:
        if args.json:
            print(json.dumps({
                "schema": "dak.source-portfolio-error.v5",
                "validated": False,
                "error": str(error),
            }, ensure_ascii=False, indent=2), file=sys.stderr)
        else:
            print(f"DAK source portfolio: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
