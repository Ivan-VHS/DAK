#!/usr/bin/env python3
"""Validate DIND-owned contracts and optional project manifests."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from dind_core import validate_project


ROOT = Path(__file__).resolve().parents[1]


def load_json(path: Path) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"{path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)}: root must be a JSON object")
    return value


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, help="Optional .dind.json project to validate.")
    args = parser.parse_args()

    try:
        project_schema = load_json(ROOT / "contracts" / "dind.project.v1.schema.json")
        motion_schema = load_json(ROOT / "contracts" / "dind.motion-clip.v1.schema.json")
        integrations = load_json(ROOT / "integrations" / "repository-mesh.v1.json")
        if project_schema.get("$id") != "dind.project.v1" or motion_schema.get("$id") != "dind.motion-clip.v1":
            raise ValueError("DIND contract identifiers do not match the expected versions.")
        peers = integrations.get("integrations", [])
        expected = {"DAK", "Reaper", "Pytyliki", "VentuSample", "OPlague", "Kaskad", "Potreby", "SAM", "Kungen"}
        actual = {item.get("repository") for item in peers if isinstance(item, dict)}
        if actual != expected:
            raise ValueError(f"repository integration inventory mismatch: {sorted(actual)}")
        if args.project:
            value = load_json(args.project)
            errors = validate_project(value)
            if errors:
                raise ValueError("project validation failed:\n- " + "\n- ".join(errors))
    except ValueError as exc:
        print(f"DIND validation error: {exc}", file=sys.stderr)
        return 1

    print("DIND contracts and integration inventory: OK")
    if args.project:
        print(f"Project manifest: {args.project} — OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
