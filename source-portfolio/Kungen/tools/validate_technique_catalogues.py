#!/usr/bin/env python3
"""Validate KUNGEN's machine-readable technique and Renkei catalogues."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]


def load_json(relative: str) -> dict[str, Any]:
    path = ROOT / relative
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {relative}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{relative} must contain a JSON object")
    return value


def validate_schema(data: dict[str, Any], schema_path: str, source_path: str) -> None:
    schema = load_json(schema_path)
    validator = Draft202012Validator(schema, format_checker=FormatChecker())
    errors = sorted(validator.iter_errors(data), key=lambda error: list(error.path))
    if errors:
        details = []
        for error in errors:
            location = ".".join(str(part) for part in error.path) or "<root>"
            details.append(f"{source_path}:{location}: {error.message}")
        raise ValueError("\n".join(details))


def main() -> int:
    try:
        techniques = load_json("data/technique-catalog.json")
        renkei = load_json("data/renkei-index.json")
        taxonomy = load_json("data/technique-taxonomy.json")
        validate_schema(techniques, "data/schemas/technique.schema.json", "data/technique-catalog.json")
        validate_schema(renkei, "data/schemas/renkei.schema.json", "data/renkei-index.json")

        technique_ids = [item["id"] for item in techniques["items"]]
        if len(technique_ids) != len(set(technique_ids)):
            raise ValueError("data/technique-catalog.json contains duplicate technique IDs")

        entries = renkei["entries"]
        ids = [item["id"] for item in entries]
        if len(ids) != len(set(ids)):
            raise ValueError("data/renkei-index.json contains duplicate Renkei IDs")
        expected = {f"{family}-{number:02d}" for family in ("F", "X") for number in range(1, 51)}
        if set(ids) != expected:
            missing = sorted(expected - set(ids))
            extra = sorted(set(ids) - expected)
            raise ValueError(f"Renkei ID coverage mismatch; missing={missing}, extra={extra}")

        source = (ROOT / "docs/method/combination-catalog.md").read_text(encoding="utf-8")
        for item in entries:
            heading = re.compile(rf"^### {re.escape(item['id'])} · ", re.MULTILINE)
            if not heading.search(source):
                raise ValueError(f"Renkei source heading is missing for {item['id']}")

        domain_ids = [item["id"] for item in taxonomy["domains"]]
        if len(domain_ids) != len(set(domain_ids)):
            raise ValueError("data/technique-taxonomy.json contains duplicate domain IDs")

        diagram_ids = {"F-01", "F-06", "F-21", "F-36"}
        indexed_diagrams = {
            item["id"] for item in entries
            if item["diagram_status"] == "representative_diagram_in_visual_atlas"
        }
        if indexed_diagrams != diagram_ids:
            raise ValueError(f"Expected representative Renkei diagrams {sorted(diagram_ids)}, found {sorted(indexed_diagrams)}")

        assets = [
        "docs/assets/techniques/01-punch-mechanics.svg",
        "docs/assets/techniques/02-lead-leg-kick.svg",
        "docs/assets/techniques/03-footwork-and-lines.svg",
        "docs/assets/techniques/04-renkei-sequence-atlas.svg",
        "docs/assets/techniques/05-renkei-catalogue-map.svg",
        "docs/assets/techniques/06-renkei-f-hand-sequences.svg",
        "docs/assets/techniques/07-renkei-f-defense-sequences.svg",
        "docs/assets/techniques/08-renkei-f-keri-sequences.svg",
        "docs/assets/techniques/09-renkei-f-rhythm-sequences.svg",
        "docs/assets/techniques/10-renkei-f-exit-sequences.svg",
        "docs/assets/techniques/11-renkei-x-axis-sequences.svg",
        "docs/assets/techniques/12-renkei-x-movement-sequences.svg",
        "docs/assets/techniques/13-renkei-x-motaseta-sequences.svg",
        "docs/assets/techniques/14-renkei-x-recovery-sequences.svg",
        "docs/assets/techniques/15-renkei-x-tempo-sequences.svg"
]
        missing_assets = [asset for asset in assets if not (ROOT / asset).is_file()]
        if missing_assets:
            raise ValueError(f"Missing visual atlas assets: {missing_assets}")

    except (OSError, ValueError, KeyError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

    print(
        "OK: "
        f"{len(technique_ids)} technique candidates, "
        f"{len(entries)} Renkei forms (50 F + 50 X), "
        f"{len(assets)} SVG atlas assets; IDs, schemas and source headings are consistent."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
