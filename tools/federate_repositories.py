#!/usr/bin/env python3
"""Materialize all pinned Ivan-VHS source repositories as ordinary files in DAK.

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

SCHEMA = "dak.source-portfolio.v5"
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
    "kungen": ("Ivan-VHS/Kungen", "Apache-2.0", "sha256", "Kungen", "LICENSE"),
    "builder-upt": ("Ivan-VHS/Builder-UPT", "MIT", "sha256", "Builder-UPT", "LICENSE"),
}


class PortfolioError(ValueError):
    """Invalid source registry, upstream checkout, or materialized file tree."""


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


def validate_manifest(data: Any) -> list[str]:
    """Validate every source identity, exact object pin, license, and path."""
    if not isinstance(data, dict):
        return ["registry root must be a JSON object"]
    fixed = {
        "schema": SCHEMA,
        "version": 5,
        "owner": "Ivan-VHS",
        "integration_host": "Ivan-VHS/DAK",
        "source_root": "source-portfolio",
        "materialization": "git-archive-to-ordinary-files",
    }
    errors = [
        f"{key}: expected {expected!r}, got {data.get(key)!r}"
        for key, expected in fixed.items()
        if data.get(key) != expected
    ]
    entries = data.get("repositories")
    if not isinstance(entries, list) or len(entries) != len(EXPECTED):
        return errors + [f"repositories must contain exactly {len(EXPECTED)} projects"]

    seen: set[str] = set()
    paths: set[str] = set()
    for item in entries:
        if not isinstance(item, dict):
            errors.append("every repository entry must be an object")
            continue
        project_id = item.get("id")
        if not isinstance(project_id, str) or project_id not in EXPECTED:
            errors.append(f"unexpected repository id: {project_id!r}")
            continue
        if project_id in seen:
            errors.append(f"duplicate repository id: {project_id}")
        seen.add(project_id)

        repository, license_id, object_format, dirname, license_file = EXPECTED[project_id]
        expected_url = f"https://github.com/{repository}.git"
        expected_path = f"source-portfolio/{dirname}"
        if item.get("repository") != repository:
            errors.append(f"{project_id}: repository must be {repository}")
        if item.get("url") != expected_url:
            errors.append(f"{project_id}: repository URL must be {expected_url}")
        if item.get("license") != license_id:
            errors.append(f"{project_id}: expected license {license_id}")
        if item.get("license_file") != license_file:
            errors.append(f"{project_id}: license_file must be {license_file}")
        if item.get("default_branch") != "main":
            errors.append(f"{project_id}: default_branch must be main")
        if item.get("object_format") != object_format:
            errors.append(f"{project_id}: object_format must be {object_format}")
        pin = item.get("pinned_commit")
        pattern = SHA1 if object_format == "sha1" else SHA256
        if not isinstance(pin, str) or not pattern.fullmatch(pin):
            errors.append(f"{project_id}: pinned_commit must be a full {object_format.upper()} object id")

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
    rules = data.get("rules")
    if not isinstance(rules, list) or not rules or any(not isinstance(x, str) or not x.strip() for x in rules):
        errors.append("rules must be a non-empty array of text")
    return errors


def load_registry(root: Path) -> dict[str, Any]:
    registry = _load_json(root / REGISTRY_RELATIVE, str(REGISTRY_RELATIVE))
    errors = validate_manifest(registry)
    if errors:
        raise PortfolioError("\n".join(errors))
    return registry


def _safe_extract(archive_path: Path, destination: Path) -> None:
    destination.mkdir(parents=True, exist_ok=True)
    try:
        with tarfile.open(archive_path, mode="r:") as archive:
            members = archive.getmembers()
            for member in members:
                relative = PurePosixPath(member.name)
                if relative.is_absolute() or ".." in relative.parts or not relative.parts:
                    raise PortfolioError(f"unsafe path in upstream Git archive: {member.name!r}")
            archive.extractall(destination, members=members, filter="data")
    except (tarfile.TarError, OSError) as error:
        raise PortfolioError(f"cannot extract upstream Git archive: {error}") from error


def _file_inventory(root: Path) -> dict[str, int]:
    count = 0
    total_bytes = 0
    hidden = 0
    for current, directories, files in os.walk(root, followlinks=False):
        current_path = Path(current)
        directories[:] = sorted(directories)
        for name in list(directories):
            item = current_path / name
            if item.is_symlink():
                directories.remove(name)
                count += 1
                total_bytes += len(os.readlink(item).encode("utf-8", errors="surrogateescape"))
                relative = item.relative_to(root).as_posix()
                if any(part.startswith(".") for part in PurePosixPath(relative).parts):
                    hidden += 1
        for name in files:
            item = current_path / name
            if item.name == ".git":
                raise PortfolioError("a Git metadata directory or file leaked into the source snapshot")
            if item.is_symlink():
                size = len(os.readlink(item).encode("utf-8", errors="surrogateescape"))
            else:
                size = item.stat().st_size
            count += 1
            total_bytes += size
            relative = item.relative_to(root).as_posix()
            if any(part.startswith(".") for part in PurePosixPath(relative).parts):
                hidden += 1
    return {"tracked_files": count, "tracked_bytes": total_bytes, "hidden_files": hidden}


def _check_no_dirty_source(root: Path, destination: Path, marker_exists: bool) -> None:
    if not destination.exists():
        return
    if not marker_exists:
        raise PortfolioError(
            f"{destination.relative_to(root)} exists without the materialization marker; "
            "refusing to overwrite user data"
        )
    relative = destination.relative_to(root).as_posix()
    dirty = _git(root, "status", "--porcelain", "--untracked-files=all", "--", relative, check=False)
    if dirty.strip():
        raise PortfolioError(
            f"{relative} contains local changes. Commit or move them before materializing; "
            "no source files were replaced."
        )


def _export_one(root: Path, item: Mapping[str, Any], temporary_root: Path) -> dict[str, Any]:
    repository = item["repository"]
    checkout = temporary_root / f"checkout-{item['id']}"
    export = temporary_root / f"export-{item['id']}"
    archive_path = temporary_root / f"{item['id']}.tar"
    url = item["url"]
    pin = item["pinned_commit"]

    _git(root, "clone", "--no-checkout", "--depth=1", "--no-tags", url, str(checkout))
    object_format = _git(checkout, "rev-parse", "--show-object-format").strip()
    if object_format != item["object_format"]:
        raise PortfolioError(
            f"{repository}: expected {item['object_format']} objects, got {object_format}"
        )
    origin = _git(checkout, "remote", "get-url", "origin").strip()
    if origin != url:
        raise PortfolioError(f"{repository}: cloned origin does not match the canonical URL")

    _git(checkout, "fetch", "--depth=1", "origin", pin)
    _git(checkout, "checkout", "--detach", pin)
    actual = _git(checkout, "rev-parse", "HEAD").strip()
    if actual != pin:
        raise PortfolioError(f"{repository}: checkout {actual} does not match pin {pin}")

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
        "id": item["id"],
        "repository": repository,
        "commit": pin,
        "object_format": object_format,
        "path": item["path"],
        **counts,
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
            result = run_action(root, args.action)

        if args.json:
            print(json.dumps(result, ensure_ascii=False, indent=2))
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
