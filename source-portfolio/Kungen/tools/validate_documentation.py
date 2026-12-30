#!/usr/bin/env python3
"""Validate KUNGEN's tracked-file inventory, Markdown ownership register and local links."""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath
from typing import Any
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
INVENTORY_PATH = ROOT / "data/repository-inventory.json"
REGISTER_PATH = ROOT / "data/document-register.json"
ALLOWED_CLASSES = {
    "entrypoint", "project-status", "governance", "change-log",
    "canonical", "supporting", "draft", "historical", "archive",
    "reference", "template",
}
SELF_OWNED_CLASSES = {
    "entrypoint", "project-status", "governance", "change-log",
    "canonical", "draft", "reference",
}
OWNER_CLASSES = {
    "entrypoint", "project-status", "governance", "canonical",
    "reference", "change-log",
}
LINK_PATTERN = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Cannot read valid JSON from {path.relative_to(ROOT)}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value


def safe_relative_path(value: str) -> str:
    path = PurePosixPath(value)
    if not value or path.is_absolute() or ".." in path.parts or chr(92) in value:
        raise ValueError(f"Unsafe repository path: {value!r}")
    return path.as_posix()


def tracked_files() -> set[str]:
    result = subprocess.run(
        ["git", "ls-files", "-z"],
        cwd=ROOT,
        check=False,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if result.returncode == 0:
        return {item for item in result.stdout.decode("utf-8").split(chr(0)) if item}

    ignored = {".git", ".venv", "site", "build", "dist", "__pycache__"}
    found: set[str] = set()
    for path in ROOT.rglob("*"):
        if not path.is_file() or any(part in ignored for part in path.relative_to(ROOT).parts):
            continue
        found.add(path.relative_to(ROOT).as_posix())
    return found


def visible_markdown(content: str) -> str:
    output: list[str] = []
    fenced = False
    fence_marker = ""
    tick = chr(96)
    for line in content.splitlines():
        stripped = line.lstrip()
        if stripped.startswith(tick * 3) or stripped.startswith("~~~"):
            marker = stripped[:3]
            if not fenced:
                fenced, fence_marker = True, marker
            elif marker == fence_marker:
                fenced = False
            continue
        if not fenced:
            pattern = tick + r"+[^" + tick + r"]*" + tick + r"+"
            output.append(re.sub(pattern, "", line))
    return chr(10).join(output)


def check_links(path_text: str, errors: list[str]) -> int:
    source = ROOT / path_text
    content = visible_markdown(source.read_text(encoding="utf-8"))
    checked = 0

    for match in LINK_PATTERN.finditer(content):
        raw_target = match.group(1).strip()
        if raw_target.startswith("<") and ">" in raw_target:
            destination = raw_target[1:raw_target.index(">")]
        else:
            destination = raw_target.split(maxsplit=1)[0] if raw_target else ""

        if not destination:
            continue
        parts = urlsplit(destination)
        if parts.scheme.lower() in {"http", "https", "mailto", "tel", "data", "javascript"}:
            continue
        if destination.startswith("//") or not parts.path:
            continue

        decoded_path = unquote(parts.path)
        candidate = (ROOT / decoded_path.lstrip("/")) if decoded_path.startswith("/") else (source.parent / decoded_path)
        candidate = candidate.resolve()
        try:
            candidate.relative_to(ROOT.resolve())
        except ValueError:
            errors.append(f"{path_text}: link escapes repository: {destination}")
            continue

        checked += 1
        if candidate.exists():
            continue
        if candidate.is_dir() and ((candidate / "index.md").is_file() or (candidate / "README.md").is_file()):
            continue
        errors.append(f"{path_text}: missing local link target: {destination}")

    return checked


def main() -> int:
    errors: list[str] = []
    try:
        inventory = read_json(INVENTORY_PATH)
        register = read_json(REGISTER_PATH)
    except ValueError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1

    if inventory.get("schema_version") != 1 or register.get("schema_version") != 1:
        errors.append("Unsupported inventory/register schema_version")

    tracked = tracked_files()
    inventory_items = inventory.get("files")
    if not isinstance(inventory_items, list):
        errors.append("repository-inventory.json: 'files' must be a list")
        inventory_items = []

    inventory_paths: list[str] = []
    for item in inventory_items:
        if not isinstance(item, dict) or not isinstance(item.get("path"), str):
            errors.append("repository-inventory.json: every file entry needs a path")
            continue
        try:
            inventory_paths.append(safe_relative_path(item["path"]))
        except ValueError as exc:
            errors.append(str(exc))

    if len(inventory_paths) != len(set(inventory_paths)):
        errors.append("repository-inventory.json: duplicate file paths")
    inventory_set = set(inventory_paths)
    for path in sorted(tracked - inventory_set):
        errors.append(f"Unregistered tracked file: {path}")
    for path in sorted(inventory_set - tracked):
        errors.append(f"Inventory path is not tracked: {path}")

    records = register.get("documents")
    if not isinstance(records, list):
        errors.append("document-register.json: 'documents' must be a list")
        records = []

    by_path: dict[str, dict[str, Any]] = {}
    for item in records:
        if not isinstance(item, dict) or not isinstance(item.get("path"), str):
            errors.append("document-register.json: every record needs a path")
            continue
        try:
            path = safe_relative_path(item["path"])
        except ValueError as exc:
            errors.append(str(exc))
            continue

        if path in by_path:
            errors.append(f"Duplicate Markdown register path: {path}")
            continue
        by_path[path] = item
        if not path.endswith(".md"):
            errors.append(f"Registered document is not Markdown: {path}")
        if not (ROOT / path).is_file():
            errors.append(f"Registered document does not exist: {path}")
        classification = item.get("classification")
        if classification not in ALLOWED_CLASSES:
            errors.append(f"{path}: invalid classification {classification!r}")
        if not item.get("area"):
            errors.append(f"{path}: missing area")
        if classification in SELF_OWNED_CLASSES and item.get("owner") != path:
            errors.append(f"{path}: canonical owner must point to itself")
        if classification == "template" and item.get("owner") not in (None, ""):
            errors.append(f"{path}: templates must not claim a normative owner")

    for path, item in by_path.items():
        classification = item.get("classification")
        if classification in {"supporting", "historical", "archive"}:
            owner = item.get("owner")
            if owner not in by_path:
                errors.append(f"{path}: owner is missing from document register: {owner!r}")
                continue
            owner_class = by_path[owner].get("classification")
            if owner_class not in OWNER_CLASSES:
                errors.append(f"{path}: owner {owner} is not a valid canonical source")

    registered_markdown = set(by_path)
    actual_markdown = {path for path in tracked if path.lower().endswith(".md")}
    for path in sorted(actual_markdown - registered_markdown):
        errors.append(f"Markdown file missing from document register: {path}")
    for path in sorted(registered_markdown - actual_markdown):
        errors.append(f"Document register path is not a tracked Markdown file: {path}")

    link_count = 0
    for path in sorted(actual_markdown & registered_markdown):
        try:
            link_count += check_links(path, errors)
        except OSError as exc:
            errors.append(f"Cannot inspect Markdown file {path}: {exc}")

    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        print(f"FAILED: {len(errors)} issue(s).", file=sys.stderr)
        return 1

    print(
        f"OK: {len(tracked)} tracked files inventoried; "
        f"{len(registered_markdown)} Markdown documents registered; "
        f"{link_count} local links checked."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
