#!/usr/bin/env python3
"""Validate OPlague's component catalogue against native repository sources."""

from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "control-center" / "catalog.json"

NATIVE_ENTRYPOINTS = (
    "apps/desktop/Cargo.toml",
    "apps/desktop/build.rs",
    "apps/desktop/src/main.rs",
    "ui/app.slint",
)


def resolve_repository_path(value: Any) -> Path | None:
    """Resolve a catalogue path without allowing it to escape the repository."""
    if not isinstance(value, str) or not value.strip():
        return None

    candidate = (ROOT / value).resolve()
    try:
        candidate.relative_to(ROOT.resolve())
    except ValueError:
        return None

    return candidate


def main() -> int:
    try:
        catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"catalog error: {exc}", file=sys.stderr)
        return 2

    errors: list[str] = []
    if catalog.get("schema") != "ivhs.control-center.v1":
        errors.append("unsupported Control Center schema")
    if catalog.get("repo") != "Ivan-VHS/OPlague":
        errors.append("catalogue repository identity mismatch")

    for relative_path in NATIVE_ENTRYPOINTS:
        target = resolve_repository_path(relative_path)
        if target is None or not target.is_file():
            errors.append(f"missing native desktop source: {relative_path}")

    main_application = catalog.get("mainApplication", {})
    main_path = main_application.get("path") if isinstance(main_application, dict) else None
    main_target = resolve_repository_path(main_path)
    if main_target is None or not main_target.is_file():
        errors.append("main application does not resolve to a repository file")
    elif main_path not in {"apps/desktop/src/main.rs", "ui/app.slint"}:
        errors.append("main application must point to the native Rust/Slint desktop")

    groups = catalog.get("groups")
    if not isinstance(groups, list) or not groups:
        errors.append("catalogue has no component groups")
        groups = []

    group_ids: set[str] = set()
    entry_count = 0
    for group in groups:
        if not isinstance(group, dict):
            errors.append("invalid component group")
            continue
        group_id = group.get("id")
        if not isinstance(group_id, str) or not group_id or group_id in group_ids:
            errors.append(f"invalid or duplicate group id: {group_id!r}")
        else:
            group_ids.add(group_id)

        items = group.get("items")
        if not isinstance(items, list):
            errors.append(f"group {group_id!r} has no item list")
            continue

        for item in items:
            if not isinstance(item, dict):
                errors.append(f"group {group_id!r} contains an invalid item")
                continue
            entry_count += 1
            relative_path = item.get("path")
            target = resolve_repository_path(relative_path)
            if target is None or not target.exists():
                errors.append(f"missing or unsafe catalogue path: {relative_path!r}")

    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    preview = CATALOG_PATH.parent / "index.html"
    preview_label = "available" if preview.is_file() else "not installed"
    print(
        f"Control Center OK: {catalog['repo']} · "
        f"{len(groups)} layers · {entry_count} entries · "
        f"native Rust/Slint desktop verified · HTML preview {preview_label}."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
