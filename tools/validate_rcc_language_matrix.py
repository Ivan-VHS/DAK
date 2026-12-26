#!/usr/bin/env python3
"""Validate Duck's checked-in RCC language ownership matrix."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any


EXPECTED_COUNTS = {
    "system_layers": 18,
    "graphics_gui": 25,
}


def validate_matrix(matrix: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    if matrix.get("schema_version") != "duck.rcc.language-matrix.v1":
        errors.append("unexpected or missing schema_version")

    toolchains = matrix.get("toolchains")
    if not isinstance(toolchains, dict):
        errors.append("toolchains must be an object")
        toolchains = {}

    referenced_languages: set[str] = set()
    for section, expected_count in EXPECTED_COUNTS.items():
        entries = matrix.get(section)
        if not isinstance(entries, list):
            errors.append(f"{section} must be an array")
            continue
        if len(entries) != expected_count:
            errors.append(f"{section} must contain {expected_count} records; found {len(entries)}")

        seen_ids: set[str] = set()
        for index, record in enumerate(entries):
            prefix = f"{section}[{index}]"
            if not isinstance(record, dict):
                errors.append(f"{prefix} must be an object")
                continue
            for required in ("id", "name", "primary", "additional", "activation"):
                if required not in record:
                    errors.append(f"{prefix} is missing {required}")

            item_id = record.get("id")
            if not isinstance(item_id, str) or not item_id:
                errors.append(f"{prefix}.id must be non-empty text")
            elif item_id in seen_ids:
                errors.append(f"{prefix}.id is duplicated: {item_id}")
            else:
                seen_ids.add(item_id)

            if not isinstance(record.get("name"), str) or not record["name"].strip():
                errors.append(f"{prefix}.name must be non-empty text")

            primary = record.get("primary")
            additional = record.get("additional")
            if not isinstance(primary, list) or not primary:
                errors.append(f"{prefix}.primary must be a non-empty array")
                primary = []
            if not isinstance(additional, list):
                errors.append(f"{prefix}.additional must be an array")
                additional = []

            languages = primary + additional
            if any(not isinstance(language, str) or not language.strip() for language in languages):
                errors.append(f"{prefix} contains an empty or non-string language")
            if len(languages) != len(set(languages)):
                errors.append(f"{prefix} repeats a language between primary/additional lists")
            referenced_languages.update(language for language in languages if isinstance(language, str))

            if not isinstance(record.get("activation"), str) or not record["activation"].strip():
                errors.append(f"{prefix}.activation must be non-empty text")

    for language in sorted(referenced_languages):
        commands = toolchains.get(language)
        if not isinstance(commands, list) or not commands:
            errors.append(f"no toolchain discovery rule for language: {language}")
        elif any(not isinstance(command, str) or not command.strip() for command in commands):
            errors.append(f"toolchain discovery rule contains an empty command: {language}")

    policies = matrix.get("activation_policy")
    if not isinstance(policies, dict) or not {"user-space", "service", "signed-driver-package", "kernel-release"} <= set(policies):
        errors.append("activation_policy must define user-space, service, signed-driver-package and kernel-release")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--matrix",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "mora" / "rcc" / "language_matrix.v1.json",
    )
    args = parser.parse_args()

    try:
        matrix = json.loads(args.matrix.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"RCC matrix validation failed: {error}", file=sys.stderr)
        return 2

    if not isinstance(matrix, dict):
        print("RCC matrix validation failed: root must be an object", file=sys.stderr)
        return 2

    errors = validate_matrix(matrix)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    system_count = len(matrix["system_layers"])
    gui_count = len(matrix["graphics_gui"])
    languages = {
        language
        for section in EXPECTED_COUNTS
        for record in matrix[section]
        for language in record["primary"] + record["additional"]
    }
    print(
        "RCC language matrix valid: "
        f"{system_count} system layers, {gui_count} graphics/GUI subsystems, "
        f"{len(languages)} languages."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
