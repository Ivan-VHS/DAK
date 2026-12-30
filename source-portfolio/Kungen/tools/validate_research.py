#!/usr/bin/env python3
"""Validate Kungen research slices, evidence references, and verified invariants."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

import yaml
from jsonschema import Draft202012Validator, FormatChecker


ROOT = Path(__file__).resolve().parents[1]
SLICE_SCHEMA_PATH = Path("data/schemas/research-slice.schema.json")
INVARIANT_SCHEMA_PATH = Path("data/schemas/research-invariant.schema.json")
ONTOLOGY_SCHEMA_PATH = Path("data/schemas/research-ontology.schema.json")
ANCHORS_PATH = Path("data/research/anchors.json")
ONTOLOGY_PATH = Path("data/research/ontology.json")
PROPOSALS_DIR = Path("research/slices/proposals")
ANALYSIS_DIR = Path("research/slices/analysis")
VERIFIED_DIR = Path("research/slices/verified")
REQUIRED_ANALYSIS_HEADINGS = (
    "## Контекст",
    "## Данные",
    "## Анализ",
    "## Кандидаты в инварианты",
    "## Ограничения",
    "## Практические следствия",
    "## Источники",
)


def read_json(root: Path, relative_path: Path) -> dict[str, Any]:
    path = root / relative_path
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {relative_path.as_posix()}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{relative_path.as_posix()} must contain a JSON object")
    return value


def read_yaml(path: Path, relative_to: Path) -> dict[str, Any]:
    try:
        value = yaml.safe_load(path.read_text(encoding="utf-8"))
    except (OSError, yaml.YAMLError) as exc:
        raise ValueError(f"Cannot read valid YAML from {path.relative_to(relative_to)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(relative_to)} must contain a YAML mapping")
    return value


def read_frontmatter(path: Path, root: Path) -> tuple[dict[str, Any], str]:
    try:
        content = path.read_text(encoding="utf-8")
    except OSError as exc:
        raise ValueError(f"Cannot read {path.relative_to(root)}: {exc}") from exc

    if not content.startswith("---\n"):
        raise ValueError(f"{path.relative_to(root)} is missing YAML frontmatter")

    parts = content.split("---", 2)
    if len(parts) != 3:
        raise ValueError(f"{path.relative_to(root)} has an unterminated YAML frontmatter block")

    try:
        metadata = yaml.safe_load(parts[1])
    except yaml.YAMLError as exc:
        raise ValueError(f"Invalid YAML frontmatter in {path.relative_to(root)}: {exc}") from exc

    if not isinstance(metadata, dict):
        raise ValueError(f"Frontmatter in {path.relative_to(root)} must be a mapping")
    return metadata, parts[2]


def schema_errors(value: dict[str, Any], schema: dict[str, Any], label: str) -> list[str]:
    validator = Draft202012Validator(schema, format_checker=FormatChecker())
    errors = sorted(validator.iter_errors(value), key=lambda error: list(error.path))
    result: list[str] = []
    for error in errors:
        location = ".".join(str(part) for part in error.path) or "<root>"
        result.append(f"{label}: {location}: {error.message}")
    return result


def load_anchor_ids(anchors_data: dict[str, Any]) -> set[str]:
    anchors = anchors_data.get("anchors")
    if not isinstance(anchors, list):
        raise ValueError("data/research/anchors.json: 'anchors' must be an array")

    ids: list[str] = []
    for index, anchor in enumerate(anchors):
        if not isinstance(anchor, dict) or not isinstance(anchor.get("id"), str):
            raise ValueError(f"data/research/anchors.json: anchors[{index}] must have a string id")
        ids.append(anchor["id"])

    if len(ids) != len(set(ids)):
        raise ValueError("data/research/anchors.json: duplicate anchor ids")
    return set(ids)


def load_ontology_entities(ontology_data: dict[str, Any]) -> dict[str, str]:
    entities = ontology_data.get("entities")
    if not isinstance(entities, list):
        raise ValueError("data/research/ontology.json: 'entities' must be an array")

    registry: dict[str, str] = {}
    for index, entity in enumerate(entities):
        if not isinstance(entity, dict) or not isinstance(entity.get("id"), str):
            raise ValueError(f"data/research/ontology.json: entities[{index}] must have a string id")
        entity_id = entity["id"]
        if entity_id in registry:
            raise ValueError(f"data/research/ontology.json: duplicate entity id {entity_id!r}")
        registry[entity_id] = entity.get("status", "")
    return registry


def validate_repository(root: Path) -> list[str]:
    """Return all research-validation errors found below root."""
    errors: list[str] = []
    try:
        anchors_data = read_json(root, ANCHORS_PATH)
        ontology_data = read_json(root, ONTOLOGY_PATH)
        slice_schema = read_json(root, SLICE_SCHEMA_PATH)
        invariant_schema = read_json(root, INVARIANT_SCHEMA_PATH)
        ontology_schema = read_json(root, ONTOLOGY_SCHEMA_PATH)
        anchor_ids = load_anchor_ids(anchors_data)
        Draft202012Validator.check_schema(slice_schema)
        Draft202012Validator.check_schema(invariant_schema)
        Draft202012Validator.check_schema(ontology_schema)
        ontology_errors = schema_errors(ontology_data, ontology_schema, ONTOLOGY_PATH.as_posix())
        if ontology_errors:
            return ontology_errors
        ontology_entities = load_ontology_entities(ontology_data)
    except Exception as exc:
        return [f"Research schema or registry error: {exc}"]

    proposals: dict[str, dict[str, Any]] = {}
    source_index: dict[str, set[str]] = {}
    proposal_files = sorted((root / PROPOSALS_DIR).glob("*.yaml"))
    seen_questions: dict[tuple[str, tuple[str, ...]], str] = {}

    for path in proposal_files:
        relative = path.relative_to(root).as_posix()
        try:
            item = read_yaml(path, root)
        except ValueError as exc:
            errors.append(str(exc))
            continue

        errors.extend(schema_errors(item, slice_schema, relative))
        slice_id = item.get("id")
        if not isinstance(slice_id, str):
            continue
        if path.stem != slice_id:
            errors.append(f"{relative}: filename must match slice id {slice_id}")
        if slice_id in proposals:
            errors.append(f"{relative}: duplicate proposal id {slice_id}")
            continue

        proposals[slice_id] = item
        item_anchors = item.get("anchors", [])
        if isinstance(item_anchors, list):
            if len(item_anchors) > 2:
                errors.append(f"{relative}: a slice may use at most 2 anchors")
            for anchor_id in item_anchors:
                if anchor_id not in anchor_ids:
                    errors.append(f"{relative}: unknown anchor id {anchor_id!r}")

        question = item.get("question")
        if isinstance(question, str) and isinstance(item_anchors, list):
            question_key = (" ".join(question.split()).casefold(), tuple(sorted(item_anchors)))
            previous_id = seen_questions.get(question_key)
            if previous_id is not None:
                errors.append(
                    f"{relative}: duplicate research question for the same anchors; "
                    f"already proposed in {previous_id}"
                )
            else:
                seen_questions[question_key] = slice_id

        item_sources = item.get("sources", [])
        ids: list[str] = []
        if isinstance(item_sources, list):
            for source in item_sources:
                if isinstance(source, dict) and isinstance(source.get("id"), str):
                    ids.append(source["id"])
        if len(ids) != len(set(ids)):
            errors.append(f"{relative}: source ids must be unique within a slice")
        source_index[slice_id] = set(ids)

    analyses: dict[str, dict[str, Any]] = {}
    analysis_files = sorted((root / ANALYSIS_DIR).glob("*.md"))
    for path in analysis_files:
        if path.name.lower() == "readme.md":
            continue
        relative = path.relative_to(root).as_posix()
        try:
            metadata, body = read_frontmatter(path, root)
        except ValueError as exc:
            errors.append(str(exc))
            continue

        errors.extend(schema_errors(metadata, slice_schema, relative))
        slice_id = metadata.get("id")
        if not isinstance(slice_id, str):
            continue
        if path.stem != slice_id:
            errors.append(f"{relative}: filename must match slice id {slice_id}")
        if slice_id in analyses:
            errors.append(f"{relative}: duplicate analysis id {slice_id}")
            continue
        analyses[slice_id] = metadata

        proposal = proposals.get(slice_id)
        if proposal is None:
            errors.append(f"{relative}: matching proposal is missing for {slice_id}")
        else:
            for field in ("anchors", "question", "boundaries"):
                if metadata.get(field) != proposal.get(field):
                    errors.append(f"{relative}: frontmatter {field!r} does not match proposal {slice_id}")
            proposal_source_ids = {
                source.get("id") for source in proposal.get("sources", []) if isinstance(source, dict)
            }
            analysis_source_ids = {
                source.get("id") for source in metadata.get("sources", []) if isinstance(source, dict)
            }
            if proposal_source_ids != analysis_source_ids:
                errors.append(f"{relative}: source IDs do not match proposal {slice_id}")

        missing_headings = [heading for heading in REQUIRED_ANALYSIS_HEADINGS if heading not in body]
        if missing_headings:
            errors.append(f"{relative}: missing required analysis headings: {', '.join(missing_headings)}")

    invariants_dir = root / VERIFIED_DIR
    invariant_files = sorted(invariants_dir.glob("*.yaml"))
    for path in invariant_files:
        relative = path.relative_to(root).as_posix()
        try:
            invariant = read_yaml(path, root)
        except ValueError as exc:
            errors.append(str(exc))
            continue

        errors.extend(schema_errors(invariant, invariant_schema, relative))
        invariant_id = invariant.get("id")
        if not isinstance(invariant_id, str):
            continue
        if path.stem != invariant_id:
            errors.append(f"{relative}: filename must match invariant id {invariant_id}")

        reviewers = invariant.get("reviewers", [])
        reviewer_ids = [
            reviewer.get("reviewer_id") for reviewer in reviewers if isinstance(reviewer, dict)
        ]
        if len(reviewer_ids) != len(set(reviewer_ids)):
            errors.append(f"{relative}: reviewer IDs must be unique")
        if any(
            not isinstance(reviewer, dict) or reviewer.get("decision") != "accepted"
            for reviewer in reviewers
        ):
            errors.append(f"{relative}: verified invariant requires accepted decisions from all reviewers")

        evidence = invariant.get("evidence", [])
        referenced_slices: set[str] = set()
        referenced_sources: set[str] = set()
        for record in evidence:
            if not isinstance(record, dict):
                continue
            slice_id = record.get("slice_id")
            if isinstance(slice_id, str):
                referenced_slices.add(slice_id)
                if slice_id not in analyses:
                    errors.append(f"{relative}: evidence references missing analysis slice {slice_id}")
            source_ids = record.get("source_ids", [])
            if isinstance(source_ids, list):
                for source_id in source_ids:
                    if not isinstance(source_id, str):
                        continue
                    referenced_sources.add(source_id)
                    if isinstance(slice_id, str) and source_id not in source_index.get(slice_id, set()):
                        errors.append(f"{relative}: source {source_id} is not registered for slice {slice_id}")

        ontology_reference = invariant.get("ontology_reference")
        if isinstance(ontology_reference, str):
            ontology_status = ontology_entities.get(ontology_reference)
            if ontology_status is None:
                errors.append(f"{relative}: unknown ontology entity {ontology_reference!r}")
            elif ontology_status == "deprecated":
                errors.append(f"{relative}: ontology entity {ontology_reference!r} is deprecated")

        status = invariant.get("verification_status")
        if status == "partially_verified" and (not referenced_slices or not referenced_sources):
            errors.append(f"{relative}: partially_verified invariant requires at least one linked slice and source")
        if status == "fully_verified":
            if len(referenced_slices) < 2:
                errors.append(f"{relative}: fully_verified requires at least two distinct evidence slices")
            if len(referenced_sources) < 2:
                errors.append(f"{relative}: fully_verified requires at least two distinct source ids")
            if len(reviewer_ids) < 2:
                errors.append(f"{relative}: fully_verified requires at least two independent reviewers")

    return sorted(errors)


def main() -> int:
    errors = validate_repository(ROOT)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    proposal_count = len(list((ROOT / PROPOSALS_DIR).glob("*.yaml")))
    analysis_count = len(
        [path for path in (ROOT / ANALYSIS_DIR).glob("*.md") if path.name.lower() != "readme.md"]
    )
    invariant_count = len(list((ROOT / VERIFIED_DIR).glob("*.yaml")))
    print(
        "OK: research schemas valid; "
        f"{proposal_count} proposals, {analysis_count} analyses, "
        f"{invariant_count} verified-invariant records checked."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
