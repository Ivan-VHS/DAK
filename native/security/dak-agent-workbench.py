#!/usr/bin/env python3
"""Run a manifest-defined agent task in a disposable, evaluated workspace.

This is a host-side development tool. It delegates every command to the
repository's Bubblewrap wrapper and never writes results back to the source
workspace. A passing evaluation produces a reviewable proposal directory.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import uuid
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

MANIFEST_SCHEMA = "dak.agent-task.v1"
REPORT_SCHEMA = "dak.agent-run-report.v1"
DEFAULT_LIMITS = {
    "wall_seconds": 300,
    "cpu_seconds": 120,
    "memory_mib": 2048,
    "file_size_mib": 256,
    "process_count": 32,
}
MAX_LIMITS = {
    "wall_seconds": 3600,
    "cpu_seconds": 3600,
    "memory_mib": 16384,
    "file_size_mib": 4096,
    "process_count": 128,
}
MAX_MANIFEST_BYTES = 64 * 1024
MAX_INPUTS = 128
MAX_COMMAND_ITEMS = 64
MAX_CHECKS = 32
MAX_PATH_LENGTH = 512
MAX_ARG_LENGTH = 4096
MAX_FILE_COUNT = 10000
MAX_TOTAL_BYTES = 1024 * 1024 * 1024
BLOCKED_NAMES = {
    ".git", ".ssh", ".aws", ".azure", ".gnupg", ".env", ".env.local",
    ".env.production", "secrets", "credentials", "id_rsa", "id_ed25519",
}
BLOCKED_SUFFIXES = {".pem", ".key", ".p12", ".pfx"}
TASK_ID_RE = re.compile(r"^[a-z0-9][a-z0-9._-]{0,63}$")


class WorkbenchError(ValueError):
    """Raised when a task cannot be safely prepared or evaluated."""


def _is_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def _sensitive_name(name: str) -> bool:
    lowered = name.casefold()
    return (
        lowered in BLOCKED_NAMES
        or lowered.startswith(".env")
        or lowered.startswith("credentials.")
        or lowered.startswith("secrets.")
        or lowered.startswith("secret.")
        or Path(lowered).suffix in BLOCKED_SUFFIXES
    )


def _validate_command(value: Any, field: str) -> list[str]:
    if not isinstance(value, list) or not value or len(value) > MAX_COMMAND_ITEMS:
        raise WorkbenchError(f"{field} must be a non-empty argv array of at most {MAX_COMMAND_ITEMS} items")
    result: list[str] = []
    for index, item in enumerate(value):
        if not isinstance(item, str) or not item or len(item) > MAX_ARG_LENGTH or "\x00" in item:
            raise WorkbenchError(f"{field}[{index}] must be a non-empty string without NUL")
        result.append(item)
    return result


def validate_manifest(document: Any) -> dict[str, Any]:
    if not isinstance(document, dict):
        raise WorkbenchError("manifest root must be an object")
    allowed = {"schema", "task_id", "description", "inputs", "command", "checks", "limits"}
    unknown = set(document) - allowed
    if unknown:
        raise WorkbenchError(f"unknown manifest field(s): {', '.join(sorted(unknown))}")
    if document.get("schema") != MANIFEST_SCHEMA:
        raise WorkbenchError(f"schema must be {MANIFEST_SCHEMA}")

    task_id = document.get("task_id")
    if not isinstance(task_id, str) or not TASK_ID_RE.fullmatch(task_id):
        raise WorkbenchError("task_id must match [a-z0-9][a-z0-9._-]{0,63}")

    description = document.get("description", "")
    if not isinstance(description, str) or len(description) > 512:
        raise WorkbenchError("description must be a string of at most 512 characters")

    inputs = document.get("inputs")
    if not isinstance(inputs, list) or not inputs or len(inputs) > MAX_INPUTS:
        raise WorkbenchError(f"inputs must contain 1..{MAX_INPUTS} relative paths")
    clean_inputs: list[str] = []
    for item in inputs:
        if not isinstance(item, str) or not item or len(item) > MAX_PATH_LENGTH or "\\" in item or "\x00" in item:
            raise WorkbenchError("each input must be a short relative POSIX path")
        path = PurePosixPath(item)
        if path.is_absolute() or any(part in {"", ".", ".."} for part in path.parts):
            raise WorkbenchError(f"unsafe input path: {item}")
        if any(_sensitive_name(part) for part in path.parts):
            raise WorkbenchError(f"sensitive input path is not permitted: {item}")
        normalized = path.as_posix()
        if normalized in clean_inputs:
            raise WorkbenchError(f"duplicate input path: {normalized}")
        clean_inputs.append(normalized)
    for left_index, left in enumerate(clean_inputs):
        left_parts = PurePosixPath(left).parts
        for right in clean_inputs[left_index + 1:]:
            right_parts = PurePosixPath(right).parts
            if left_parts == right_parts[:len(left_parts)] or right_parts == left_parts[:len(right_parts)]:
                raise WorkbenchError(f"overlapping input paths: {left} and {right}")

    command = _validate_command(document.get("command"), "command")
    raw_checks = document.get("checks")
    if not isinstance(raw_checks, list) or not 1 <= len(raw_checks) <= MAX_CHECKS:
        raise WorkbenchError(f"checks must contain 1..{MAX_CHECKS} evaluation commands")
    checks: list[dict[str, Any]] = []
    seen_names: set[str] = set()
    for index, check in enumerate(raw_checks):
        if not isinstance(check, dict) or set(check) != {"name", "command"}:
            raise WorkbenchError(f"checks[{index}] must contain exactly name and command")
        name = check["name"]
        if not isinstance(name, str) or not TASK_ID_RE.fullmatch(name) or name in seen_names:
            raise WorkbenchError(f"checks[{index}].name must be unique and use the task id format")
        seen_names.add(name)
        checks.append({"name": name, "command": _validate_command(check["command"], f"checks[{index}].command")})

    raw_limits = document.get("limits", {})
    if not isinstance(raw_limits, dict) or set(raw_limits) - set(DEFAULT_LIMITS):
        raise WorkbenchError("limits must be an object containing only supported limit names")
    limits = dict(DEFAULT_LIMITS)
    limits.update(raw_limits)
    for name, value in limits.items():
        if not _is_int(value) or value < 1 or value > MAX_LIMITS[name]:
            raise WorkbenchError(f"limits.{name} must be an integer from 1 to {MAX_LIMITS[name]}")
    if limits["cpu_seconds"] > limits["wall_seconds"]:
        raise WorkbenchError("limits.cpu_seconds cannot exceed limits.wall_seconds")

    return {
        "schema": MANIFEST_SCHEMA,
        "task_id": task_id,
        "description": description,
        "inputs": clean_inputs,
        "command": command,
        "checks": checks,
        "limits": limits,
    }


def load_manifest(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as error:
        raise WorkbenchError(f"cannot read manifest: {error}") from error
    if len(raw) > MAX_MANIFEST_BYTES:
        raise WorkbenchError(f"manifest exceeds {MAX_MANIFEST_BYTES} bytes")
    try:
        document = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise WorkbenchError(f"manifest is not valid UTF-8 JSON: {error}") from error
    return validate_manifest(document)


def _safe_source_path(root: Path, relative: str) -> Path:
    current = root
    for part in PurePosixPath(relative).parts:
        current = current / part
        try:
            info = current.lstat()
        except OSError as error:
            raise WorkbenchError(f"input does not exist: {relative}") from error
        if stat.S_ISLNK(info.st_mode):
            raise WorkbenchError(f"symlinks are not permitted in inputs: {relative}")
    return current


def _copy_entry(source: Path, target: Path, counter: dict[str, int]) -> None:
    info = source.lstat()
    if stat.S_ISLNK(info.st_mode):
        raise WorkbenchError(f"symlink found in input tree: {source.name}")
    counter["entries"] += 1
    if counter["entries"] > MAX_FILE_COUNT:
        raise WorkbenchError(f"input tree exceeds {MAX_FILE_COUNT} entries")
    if stat.S_ISDIR(info.st_mode):
        target.mkdir(parents=True, exist_ok=False)
        with os.scandir(source) as entries:
            names = sorted(entry.name for entry in entries)
        for name in names:
            if _sensitive_name(name):
                raise WorkbenchError(f"sensitive file found in input tree: {name}")
            _copy_entry(source / name, target / name, counter)
        return
    if not stat.S_ISREG(info.st_mode):
        raise WorkbenchError(f"special files are not permitted in inputs: {source.name}")
    counter["bytes"] += info.st_size
    if counter["bytes"] > MAX_TOTAL_BYTES:
        raise WorkbenchError(f"input tree exceeds {MAX_TOTAL_BYTES} bytes")
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, target, follow_symlinks=False)


def prepare_workspace(source_root: Path, destination: Path, inputs: list[str]) -> dict[str, Any]:
    try:
        root = source_root.resolve(strict=True)
    except OSError as error:
        raise WorkbenchError(f"cannot resolve source workspace: {error}") from error
    if not root.is_dir():
        raise WorkbenchError("source workspace must be a directory")
    destination.mkdir(parents=True, exist_ok=False)
    counter = {"entries": 0, "bytes": 0}
    for relative in inputs:
        source = _safe_source_path(root, relative)
        if not (stat.S_ISDIR(source.lstat().st_mode) or stat.S_ISREG(source.lstat().st_mode)):
            raise WorkbenchError(f"input must be a regular file or directory: {relative}")
        _copy_entry(source, destination / relative, counter)
    return {"entries": counter["entries"], "input_bytes": counter["bytes"]}


def _inventory(root: Path) -> list[dict[str, Any]]:
    records: list[dict[str, Any]] = []
    total_bytes = 0
    for current, directories, files in os.walk(root, followlinks=False):
        directories.sort()
        files.sort()
        current_path = Path(current)
        for name in list(directories):
            item = current_path / name
            if item.is_symlink():
                raise WorkbenchError(f"agent produced a symlink: {item.relative_to(root).as_posix()}")
        for name in files:
            item = current_path / name
            info = item.lstat()
            if not stat.S_ISREG(info.st_mode):
                raise WorkbenchError(f"agent produced a special file: {item.relative_to(root).as_posix()}")
            if item.is_symlink():
                raise WorkbenchError(f"agent produced a symlink: {item.relative_to(root).as_posix()}")
            total_bytes += info.st_size
            if len(records) >= MAX_FILE_COUNT or total_bytes > MAX_TOTAL_BYTES:
                raise WorkbenchError("proposal output exceeds the file-count or size limit")
            digest = hashlib.sha256()
            with item.open("rb") as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                    digest.update(chunk)
            records.append({
                "path": item.relative_to(root).as_posix(),
                "size_bytes": info.st_size,
                "sha256": digest.hexdigest(),
            })
    return records


def _sandbox_command(sandbox_script: Path, workspace: Path, limits: dict[str, int],
                     command: list[str], read_only: bool) -> list[str]:
    argv = [
        sys.executable, str(sandbox_script),
        "--workspace", str(workspace),
        "--wall-seconds", str(limits["wall_seconds"]),
        "--cpu-seconds", str(limits["cpu_seconds"]),
        "--memory-mib", str(limits["memory_mib"]),
        "--file-size-mib", str(limits["file_size_mib"]),
        "--process-count", str(limits["process_count"]),
    ]
    if read_only:
        argv.append("--read-only")
    argv.extend(["--", *command])
    return argv


def _write_report(path: Path, report: dict[str, Any]) -> None:
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    os.replace(temporary, path)


def run_task(manifest: dict[str, Any], source_root: Path, runs_root: Path,
             sandbox_script: Path | None = None) -> tuple[int, Path, dict[str, Any]]:
    try:
        source = source_root.resolve(strict=True)
    except OSError as error:
        raise WorkbenchError(f"cannot resolve source workspace: {error}") from error
    runs = runs_root.resolve(strict=False)
    if runs == source or source in runs.parents or runs in source.parents:
        raise WorkbenchError("runs directory and source workspace must be separate, non-nested directories")
    runs.mkdir(parents=True, exist_ok=True)
    if not runs.is_dir():
        raise WorkbenchError("runs directory must be a directory")

    run_id = f"{manifest['task_id']}-{datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')}-{uuid.uuid4().hex[:8]}"
    run_dir = runs / run_id
    run_dir.mkdir(mode=0o700)
    workspace = run_dir / "workspace"
    sandbox = sandbox_script or Path(__file__).with_name("dak-sandbox.py")
    if not sandbox.is_file():
        raise WorkbenchError(f"required sandbox wrapper is missing: {sandbox}")

    prepared = prepare_workspace(source, workspace, manifest["inputs"])
    input_inventory = _inventory(workspace)
    report: dict[str, Any] = {
        "schema": REPORT_SCHEMA,
        "run_id": run_id,
        "task_id": manifest["task_id"],
        "created_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "status": "failed",
        "execution": {
            "wrapper": "dak-sandbox.py",
            "network_policy": "isolated_by_bubblewrap_unshare_all",
            "workspace_policy": "allowlisted_disposable_copy",
            "source_workspace_modified": False,
            "promotion": "manual_review_only",
            "input_entries": prepared["entries"],
            "input_bytes": prepared["input_bytes"],
        },
        "limits": manifest["limits"],
        "task": {"exit_code": None},
        "inputs": input_inventory,
        "checks": [],
        "outputs": [],
    }

    try:
        task_result = subprocess.run(
            _sandbox_command(sandbox, workspace, manifest["limits"], manifest["command"], False),
            check=False,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            timeout=manifest["limits"]["wall_seconds"] + 30,
        )
        report["task"]["exit_code"] = task_result.returncode
    except subprocess.TimeoutExpired:
        report["task"]["exit_code"] = 124
        report["task"]["host_timeout"] = True
    except OSError as error:
        report["task"]["launch_error"] = type(error).__name__

    task_ok = report["task"]["exit_code"] == 0
    if task_ok:
        for check in manifest["checks"]:
            check_record = {"name": check["name"], "exit_code": None}
            try:
                result = subprocess.run(
                    _sandbox_command(sandbox, workspace, manifest["limits"], check["command"], True),
                    check=False,
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                    timeout=manifest["limits"]["wall_seconds"] + 30,
                )
                check_record["exit_code"] = result.returncode
            except subprocess.TimeoutExpired:
                check_record["exit_code"] = 124
                check_record["host_timeout"] = True
            except OSError as error:
                check_record["launch_error"] = type(error).__name__
            check_record["passed"] = check_record["exit_code"] == 0
            report["checks"].append(check_record)
            if not check_record["passed"]:
                break

    try:
        report["outputs"] = _inventory(workspace)
        report["output_count"] = len(report["outputs"])
    except WorkbenchError as error:
        report["output_inventory_error"] = str(error)

    checks_ok = len(report["checks"]) == len(manifest["checks"]) and all(item["passed"] for item in report["checks"])
    outputs_ok = "output_inventory_error" not in report
    report["status"] = "passed" if task_ok and checks_ok and outputs_ok else "failed"
    _write_report(run_dir / "report.json", report)
    return (0 if report["status"] == "passed" else 1), run_dir, report


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, required=True, help="path to a dak.agent-task.v1 JSON manifest")
    parser.add_argument("--workspace", type=Path, required=True, help="source workspace; never modified")
    parser.add_argument("--runs-dir", type=Path, required=True, help="separate directory for disposable runs and proposals")
    parser.add_argument("--sandbox-script", type=Path, help=argparse.SUPPRESS)
    return parser


def main(argv: list[str] | None = None) -> int:
    args = _parser().parse_args(argv)
    try:
        manifest = load_manifest(args.manifest)
        code, run_dir, report = run_task(manifest, args.workspace, args.runs_dir, args.sandbox_script)
    except (WorkbenchError, OSError) as error:
        print(f"dak-agent-workbench: {error}", file=sys.stderr)
        return 2
    print(json.dumps({
        "schema": REPORT_SCHEMA,
        "run_id": report["run_id"],
        "status": report["status"],
        "report": str(run_dir / "report.json"),
        "proposal_workspace": str(run_dir / "workspace"),
    }, indent=2))
    return code


if __name__ == "__main__":
    raise SystemExit(main())
