#!/usr/bin/env python3
"""Fail-closed validator for DAK's local portfolio contribution record."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path, PurePosixPath
from typing import Any

EXPECTED_REPOSITORY = "Ivan-VHS/DAK"
TASK_ID_PATTERN = re.compile(r"[a-z0-9][a-z0-9-]{7,79}\\Z")
COMMIT_PATTERN = re.compile(r"[0-9a-f]{40}\\Z")
OMISSION_MARKERS = (
    "n/a",
    "not applicable",
    "неприменимо",
    "не применимо",
    "skip",
    "skipped",
    "out of scope",
    "no change",
    "no changes",
    "reviewed only",
    "todo",
    "tbd",
    "placeholder",
)


def _is_non_empty_text(value: Any) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _contains_omission_marker(value: str) -> bool:
    folded = value.casefold()
    return any(marker in folded for marker in OMISSION_MARKERS)


def _validate_deliverable(root: Path, value: Any, index: int, errors: list[str]) -> str | None:
    field = f"deliverables[{index}]"
    if not _is_non_empty_text(value):
        errors.append(f"{field}: expected a non-empty repository-relative path")
        return None

    normalized = value.replace("\\\\", "/")
    path = PurePosixPath(normalized)
    if path.is_absolute() or ".." in path.parts or "\\x00" in normalized:
        errors.append(f"{field}: path escapes the repository: {value!r}")
        return None

    candidate = root.joinpath(*path.parts)
    try:
        resolved_root = root.resolve(strict=True)
        resolved_candidate = candidate.resolve(strict=True)
    except OSError:
        errors.append(f"{field}: deliverable does not exist: {value!r}")
        return None

    if not resolved_candidate.is_relative_to(resolved_root):
        errors.append(f"{field}: symlink resolves outside the repository: {value!r}")
        return None
    if candidate.is_symlink():
        errors.append(f"{field}: symlink deliverables are not accepted: {value!r}")
        return None
    if not resolved_candidate.is_file():
        errors.append(f"{field}: deliverable is not a file: {value!r}")
        return None
    return normalized


def validate_task_record(
    record: Any,
    repository_root: Path,
    expected_repository: str = EXPECTED_REPOSITORY,
) -> list[str]:
    """Return all local task-record violations without mutating the worktree."""
    errors: list[str] = []
    if not isinstance(record, dict):
        return ["task record: expected a JSON object"]

    required = (
        "schema_version",
        "task_id",
        "repository",
        "contribution",
        "deliverables",
        "evidence",
        "verification",
        "status",
    )
    missing = [field for field in required if field not in record]
    if missing:
        return ["task record: missing fields: " + ", ".join(missing)]

    if record["schema_version"] != 1:
        errors.append("schema_version: expected 1")

    task_id = record["task_id"]
    if not _is_non_empty_text(task_id) or not TASK_ID_PATTERN.fullmatch(task_id):
        errors.append("task_id: expected a stable lowercase identifier (8-80 characters)")

    repository = record["repository"]
    if repository != expected_repository:
        errors.append(f"repository: expected {expected_repository!r}, got {repository!r}")

    contribution = record["contribution"]
    if not _is_non_empty_text(contribution) or len(contribution.strip()) < 48:
        errors.append("contribution: describe a concrete DAK result in at least 48 characters")
    elif _contains_omission_marker(contribution):
        errors.append("contribution: omission and placeholder markers are forbidden")

    deliverables = record["deliverables"]
    if not isinstance(deliverables, list) or not deliverables:
        errors.append("deliverables: expected a non-empty list")
    else:
        normalized_paths: list[str] = []
        for index, item in enumerate(deliverables):
            path = _validate_deliverable(repository_root, item, index, errors)
            if path is not None:
                normalized_paths.append(path)
        if len(normalized_paths) != len(set(normalized_paths)):
            errors.append("deliverables: duplicate file paths are not allowed")

    evidence = record["evidence"]
    verification = record["verification"]
    if not _is_non_empty_text(evidence) or len(evidence.strip()) < 48:
        errors.append("evidence: provide a concrete artifact and verification reference")
    elif _contains_omission_marker(evidence):
        errors.append("evidence: omission and placeholder markers are forbidden")

    if not isinstance(verification, dict):
        errors.append("verification: expected an object")
    else:
        source_commit = verification.get("source_commit")
        if not _is_non_empty_text(source_commit) or not COMMIT_PATTERN.fullmatch(source_commit):
            errors.append("verification.source_commit: expected the exact 40-character artifact commit SHA")
        elif _is_non_empty_text(evidence) and source_commit not in evidence:
            errors.append("verification.source_commit: the evidence text must include this commit SHA")

        branch = verification.get("branch")
        if not _is_non_empty_text(branch) or any(char.isspace() for char in branch):
            errors.append("verification.branch: expected the exact branch name")

        checks = verification.get("checks")
        if not isinstance(checks, list) or not checks:
            errors.append("verification.checks: at least one exact command result is required")
        else:
            for index, check in enumerate(checks):
                field = f"verification.checks[{index}]"
                if not isinstance(check, dict):
                    errors.append(f"{field}: expected an object")
                    continue
                for name in ("name", "command"):
                    if not _is_non_empty_text(check.get(name)):
                        errors.append(f"{field}.{name}: expected a non-empty value")
                if check.get("result") != "passed":
                    errors.append(f"{field}.result: local checks must be passed before implementation is recorded")

        portfolio_gate = verification.get("portfolio_gate")
        if portfolio_gate not in {"pending", "passed"}:
            errors.append("verification.portfolio_gate: expected 'pending' or 'passed'")

    status = record["status"]
    if status not in {"implemented", "verified"}:
        errors.append("status: expected 'implemented' or 'verified'")
    elif status == "verified" and isinstance(verification, dict):
        if verification.get("portfolio_gate") != "passed":
            errors.append("status: 'verified' requires a passed Reaper portfolio gate")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--task-file", default=".portfolio/task.json")
    parser.add_argument("--expected-repository", default=EXPECTED_REPOSITORY)
    args = parser.parse_args()

    root = args.root.resolve()
    task_path = root / args.task_file
    try:
        record = json.loads(task_path.read_text(encoding="utf-8"))
    except OSError as exc:
        print(f"PORTFOLIO GATE FAILED: cannot read {task_path}: {exc}", file=sys.stderr)
        return 1
    except json.JSONDecodeError as exc:
        print(
            f"PORTFOLIO GATE FAILED: invalid JSON at {task_path}:{exc.lineno}:{exc.colno}: {exc.msg}",
            file=sys.stderr,
        )
        return 1

    errors = validate_task_record(record, root, args.expected_repository)
    if errors:
        for error in errors:
            print(f"PORTFOLIO GATE FAILED: {error}", file=sys.stderr)
        return 1

    print(
        f"PORTFOLIO GATE PASSED: {record['repository']} task {record['task_id']} "
        f"has {len(record['deliverables'])} existing deliverable(s) and passed local checks."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
