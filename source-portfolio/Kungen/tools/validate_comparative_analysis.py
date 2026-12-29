#!/usr/bin/env python3
"""Validate the Kungen comparative-analysis register and linked proposal files."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Any

import yaml
from jsonschema import Draft202012Validator, FormatChecker


ROOT = Path(__file__).resolve().parents[1]
REGISTER_PATH = ROOT / "data/comparative/register.json"
ANCHORS_PATH = ROOT / "data/comparative/anchors.json"
SCHEMA_PATH = ROOT / "data/schemas/comparative-register.schema.json"
REVIEW_STATUSES = {"review", "verified"}


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def safe_repo_path(relative_path: str, *, expected_prefix: str) -> Path:
    relative = Path(relative_path)
    expected_parts = tuple(part for part in expected_prefix.split("/") if part)
    if relative.is_absolute() or ".." in relative.parts or relative.parts[: len(expected_parts)] != expected_parts:
        raise ValueError(f"Path must remain under {expected_prefix}: {relative_path}")
    candidate = (ROOT / relative).resolve()
    try:
        candidate.relative_to(ROOT.resolve())
    except ValueError as exc:
        raise ValueError(f"Path escapes repository root: {relative_path}") from exc
    return candidate


def read_yaml(path: Path) -> dict[str, Any]:
    try:
        value = yaml.safe_load(path.read_text(encoding="utf-8"))
    except (OSError, yaml.YAMLError) as exc:
        raise ValueError(f"Cannot read valid YAML from {path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a YAML mapping")
    return value


def normalise_question(value: str) -> str:
    return re.sub(r"\s+", " ", value.casefold()).strip()


def validate() -> list[str]:
    errors: list[str] = []
    try:
        schema = read_json(SCHEMA_PATH)
        register = read_json(REGISTER_PATH)
        anchors_data = read_json(ANCHORS_PATH)
    except ValueError as exc:
        return [str(exc)]

    schema_errors = sorted(
        Draft202012Validator(schema, format_checker=FormatChecker()).iter_errors(register),
        key=lambda error: list(error.path),
    )
    for error in schema_errors:
        location = ".".join(str(part) for part in error.path) or "<root>"
        errors.append(f"register {location}: {error.message}")
    if schema_errors:
        return errors

    if anchors_data.get("schema_version") != 1 or anchors_data.get("system") != "Kungen":
        errors.append("anchors.json has an unsupported schema version or system name")
    anchors = anchors_data.get("anchors")
    if not isinstance(anchors, list):
        return errors + ["data/comparative/anchors.json: anchors must be an array"]

    anchor_ids = [item.get("id") for item in anchors if isinstance(item, dict)]
    if len(anchor_ids) != len(anchors):
        errors.append("anchors.json contains a non-object anchor")
    if any(not isinstance(value, str) or not value for value in anchor_ids):
        errors.append("anchors.json contains an invalid Anchor ID")
    if len(anchor_ids) != len(set(anchor_ids)):
        errors.append("anchors.json contains duplicate Anchor IDs")

    expected_anchors = {
        "biomechanics", "distance-management", "timing-rhythm",
        "psychology-cognition", "rules-constraints",
        "pedagogy-transmission", "cultural-historical-context",
    }
    if set(anchor_ids) != expected_anchors:
        errors.append("anchors.json must define exactly the seven canonical Anchors")

    known_anchor_ids = set(anchor_ids)
    slice_by_id: dict[str, dict[str, Any]] = {}
    seen_paths: set[str] = set()
    seen_questions: set[tuple[tuple[str, ...], str]] = set()

    for item in register["slices"]:
        slice_id = item["id"]
        if slice_id in slice_by_id:
            errors.append(f"duplicate slice ID: {slice_id}")
            continue
        slice_by_id[slice_id] = item

        proposal_path = item["proposal_path"]
        if proposal_path in seen_paths:
            errors.append(f"duplicate proposal path: {proposal_path}")
        seen_paths.add(proposal_path)

        unknown_anchors = set(item["anchors"]) - known_anchor_ids
        if unknown_anchors:
            errors.append(f"{slice_id}: unknown Anchors: {', '.join(sorted(unknown_anchors))}")
        question_key = (tuple(sorted(item["anchors"])), normalise_question(item["question"]))
        if question_key in seen_questions:
            errors.append(f"{slice_id}: duplicate question for the same Anchor set")
        seen_questions.add(question_key)

        try:
            proposal_file = safe_repo_path(proposal_path, expected_prefix="slices/proposals/")
            proposal = read_yaml(proposal_file)
        except ValueError as exc:
            errors.append(f"{slice_id}: {exc}")
            continue

        for field in ("id", "status", "anchors", "question"):
            if proposal.get(field) != item[field]:
                errors.append(f"{slice_id}: proposal metadata field {field!r} does not match the register")

        reviewers = proposal.get("reviewers", [])
        if not isinstance(reviewers, list) or any(not isinstance(value, str) for value in reviewers):
            errors.append(f"{slice_id}: reviewers must be a list of strings")
            reviewers = []
        if item["reviewers"] != reviewers:
            errors.append(f"{slice_id}: reviewer list does not match the register")
        if len(reviewers) != len(set(reviewers)):
            errors.append(f"{slice_id}: duplicate reviewer entry")

        sources = proposal.get("preliminary_sources", [])
        if not isinstance(sources, list):
            errors.append(f"{slice_id}: preliminary_sources must be a YAML list")
            sources = []
        source_ids: set[str] = set()
        for source in sources:
            if not isinstance(source, dict):
                errors.append(f"{slice_id}: every source entry must be a mapping")
                continue
            source_id = source.get("id")
            if not isinstance(source_id, str) or not source_id or source_id in source_ids:
                errors.append(f"{slice_id}: source IDs must be present and unique strings")
            else:
                source_ids.add(source_id)
            if not source.get("reference") and not source.get("title"):
                errors.append(f"{slice_id}: each source needs a title or reference")

        status = item["status"]
        analysis_path = item["analysis_path"]
        if status in REVIEW_STATUSES:
            if not analysis_path:
                errors.append(f"{slice_id}: status {status!r} requires analysis_path")
            else:
                try:
                    analysis_file = safe_repo_path(analysis_path, expected_prefix="slices/analysis/")
                    if not analysis_file.is_file():
                        errors.append(f"{slice_id}: analysis file does not exist: {analysis_path}")
                    elif not analysis_file.read_text(encoding="utf-8").strip():
                        errors.append(f"{slice_id}: analysis file is empty: {analysis_path}")
                except (ValueError, OSError) as exc:
                    errors.append(f"{slice_id}: {exc}")

        if status == "verified":
            if len(reviewers) < 2:
                errors.append(f"{slice_id}: verified slices require at least two reviewers")
            if not sources:
                errors.append(f"{slice_id}: verified slices require at least one cited source")

    known_slice_ids = set(slice_by_id)
    invariant_ids: set[str] = set()
    for invariant in register["invariants"]:
        invariant_id = invariant["id"]
        if invariant_id in invariant_ids:
            errors.append(f"duplicate invariant ID: {invariant_id}")
        invariant_ids.add(invariant_id)
        for slice_id in invariant["evidence_slice_ids"]:
            if slice_id not in known_slice_ids:
                errors.append(f"{invariant_id}: evidence references unknown slice {slice_id}")

        if invariant["verification_status"] == "fully_verified":
            if len(invariant["reviewers"]) < 2 or not invariant["evidence_slice_ids"]:
                errors.append(f"{invariant_id}: fully_verified requires evidence and at least two reviewers")
            for slice_id in invariant["evidence_slice_ids"]:
                linked_slice = slice_by_id.get(slice_id)
                if linked_slice and linked_slice["status"] != "verified":
                    errors.append(f"{invariant_id}: fully_verified references non-verified slice {slice_id}")

    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    register = read_json(REGISTER_PATH)
    print(
        "OK: comparative schema valid; "
        f"{len(register['slices'])} slice proposal(s), "
        f"{len(register['invariants'])} invariant record(s), seven canonical Anchors."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
