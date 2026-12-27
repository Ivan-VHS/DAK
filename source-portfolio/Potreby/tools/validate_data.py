#!/usr/bin/env python3
"""Validate the versioned Potreby project data using only the Python standard library."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]
SOURCE_ROOT = REPOSITORY_ROOT / "02-Current-Source" / "v0.4.0"


class ValidationError(Exception):
    """Raised when an authoritative project data contract is inconsistent."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValidationError(message)


def load_json(path: Path) -> dict[str, Any]:
    require(path.is_file(), f"required file is missing: {path.relative_to(REPOSITORY_ROOT)}")
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValidationError(f"cannot read valid UTF-8 JSON from {path}: {error}") from error
    require(isinstance(value, dict), f"top-level JSON value must be an object: {path}")
    return value


def resolve_source_path(relative_path: str, label: str) -> Path:
    candidate = Path(relative_path)
    require(not candidate.is_absolute(), f"{label} must be repository-relative: {relative_path}")
    require(".." not in candidate.parts, f"{label} must not escape the source package: {relative_path}")

    resolved = (SOURCE_ROOT / candidate).resolve()
    source_root = SOURCE_ROOT.resolve()
    require(resolved.is_relative_to(source_root), f"{label} escapes the source package: {relative_path}")
    require(resolved.is_file(), f"{label} points to a missing file: {relative_path}")
    return resolved


def main() -> int:
    project = load_json(SOURCE_ROOT / "project.json")
    fighters_data = load_json(SOURCE_ROOT / "data" / "fighters.v1.json")
    arenas_data = load_json(SOURCE_ROOT / "data" / "arenas.v1.json")

    require(project.get("schema") == "potreby.project.v1", "unexpected project schema")
    require(fighters_data.get("schema") == "potreby.fighters.v1", "unexpected fighter schema")
    require(arenas_data.get("schema") == "potreby.arenas.v1", "unexpected arena schema")

    roster = project.get("roster")
    fighters = fighters_data.get("fighters")
    arenas = arenas_data.get("arenas")
    require(isinstance(roster, list) and roster, "project roster must be a non-empty array")
    require(isinstance(fighters, list) and fighters, "fighters must be a non-empty array")
    require(isinstance(arenas, list) and arenas, "arenas must be a non-empty array")
    require(len(roster) == len(set(roster)), "project roster contains duplicate IDs")

    fighter_ids = [fighter.get("id") for fighter in fighters]
    require(all(isinstance(item, str) and item for item in fighter_ids), "every fighter needs a stable string ID")
    require(len(fighter_ids) == len(set(fighter_ids)), "fighter data contains duplicate IDs")
    require(fighter_ids == roster, "fighter data order/IDs do not match project.json roster")

    numeric_ids = [fighter.get("fighter_id") for fighter in fighters]
    require(all(isinstance(item, int) and item > 0 for item in numeric_ids), "fighter_id values must be positive integers")
    require(len(numeric_ids) == len(set(numeric_ids)), "fighter_id values must be unique")

    portrait_indices: list[int] = []
    for fighter in fighters:
        portrait = fighter.get("portrait")
        require(isinstance(portrait, dict), f"{fighter['id']} is missing its portrait descriptor")
        atlas_path = portrait.get("atlas")
        require(isinstance(atlas_path, str) and atlas_path, f"{fighter['id']} has no atlas path")
        resolve_source_path(atlas_path, f"{fighter['id']} portrait atlas")

        index = portrait.get("index")
        cell = portrait.get("cell")
        require(isinstance(index, int) and index >= 0, f"{fighter['id']} has an invalid portrait index")
        require(isinstance(cell, int) and cell > 0, f"{fighter['id']} has an invalid portrait cell size")
        portrait_indices.append(index)

    require(len(portrait_indices) == len(set(portrait_indices)), "portrait atlas indices must be unique")

    arena_ids = [arena.get("id") for arena in arenas]
    require(all(isinstance(item, int) and item > 0 for item in arena_ids), "arena IDs must be positive integers")
    require(len(arena_ids) == len(set(arena_ids)), "arena IDs must be unique")
    require(arenas_data.get("count") == len(arenas), "arenas.v1.json count does not match its records")
    require(project.get("stage_count") == len(arenas), "project stage_count does not match arena data")

    runtime = project.get("canonical_runtime", {})
    require(runtime.get("simulation_rate_hz") == 60, "canonical simulation rate must remain 60 Hz")

    content_policy = project.get("content_policy", {})
    require(content_policy.get("allow_audio_production_modules") is False,
            "Potreby must not declare an audio production module")
    require(content_policy.get("online_pvp_claimed") is False,
            "online PvP must not be claimed by this source snapshot")

    source_of_truth = project.get("source_of_truth")
    require(isinstance(source_of_truth, dict) and source_of_truth,
            "project source_of_truth map is missing")
    for label, relative_path in source_of_truth.items():
        require(isinstance(relative_path, str) and relative_path,
                f"source_of_truth entry {label} must be a non-empty path")
        resolve_source_path(relative_path, f"source_of_truth.{label}")

    print(f"OK: {len(fighters)} fighters, {len(arenas)} arenas, 60 Hz target")
    print(f"OK: {len(source_of_truth)} source-of-truth paths resolve inside v0.4.0")
    print("OK: no audio-production or online-PvP capability is claimed")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except ValidationError as error:
        print(f"DATA VALIDATION FAILED: {error}", file=sys.stderr)
        raise SystemExit(1)
