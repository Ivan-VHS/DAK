#!/usr/bin/env python3
"""Migrate user-facing DAK OS product labels without rewriting peer snapshots.

The source portfolio is immutable imported provenance. Technical compatibility
identifiers and Reaper's unrelated duck-typing language vocabulary are retained.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT_PATH = "scripts/rename_os_branding_to_dak.py"
WORKFLOW_PATH = ".github/workflows/dak-branding-migration.yml"

GENERIC_REAPER_PATHS = {
    "projects/reaper/reaper/duck.py",
    "projects/reaper/docs/DUCK_LANGUAGE_PROFILE.md",
    "projects/reaper/examples/duck_profile.rpr",
    "projects/reaper/examples/duck_pipeline.rpr",
    "projects/reaper/examples/data/duck_pipeline_input.json",
    "projects/reaper/tests/test_duck_profile.py",
    "projects/reaper/tests/test_duck_pipeline.py",
}
GENERIC_REAPER_CONTENT = GENERIC_REAPER_PATHS | {
    "projects/reaper/reaper/source_profile.py",
    "projects/reaper/reaper/typecheck.py",
    "projects/reaper/reaper/runtime.py",
    "projects/reaper/tests/test_expressive_language.py",
    "projects/reaper/docs/SYNTAX_RULES_66_TRACEABILITY.md",
}

# Imported source snapshots and published interface contracts are not rewritten.
PRESERVED_PATH_PREFIXES = (
    "source-portfolio/",
    "include/duckos/",
    "include/duck/",
    "kernel/include/duckos/",
    "native/abi/include/duckos/",
    "federation/",
    "schemas/",
)

# Match product labels only. Lowercase "duck" is deliberately not rewritten:
# it is used by duck typing and other independent technical terminology.
PRODUCT_LABEL = re.compile(r"(?<![A-Za-z0-9_])(?:Duck\s+OS|DUCK\s+OS|Duck|DUCK)(?![A-Za-z0-9_])")


def is_preserved_path(path: str) -> bool:
    normalized = path.lstrip("./")
    return any(normalized.startswith(prefix) for prefix in PRESERVED_PATH_PREFIXES)


def rewrite(value: str, *, generic_reaper: bool = False) -> str:
    if generic_reaper:
        return value
    return PRODUCT_LABEL.sub(lambda match: "DAK OS" if "OS" in match.group(0) else "DAK", value)


def git_ls_files() -> list[str]:
    raw = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT)
    return [path for path in raw.decode("utf-8").split("\0") if path]


def main() -> int:
    tracked = git_ls_files()
    renamed: dict[str, str] = {}

    for old in sorted(tracked, key=lambda path: (path.count("/"), len(path)), reverse=True):
        if old in GENERIC_REAPER_PATHS or old in {SCRIPT_PATH, WORKFLOW_PATH} or is_preserved_path(old):
            renamed[old] = old
            continue
        new = rewrite(old)
        if new == old:
            renamed[old] = old
            continue

        source = ROOT / old
        target = ROOT / new
        if not source.exists():
            raise RuntimeError(f"Tracked source disappeared before rename: {old}")
        if target.exists():
            raise RuntimeError(f"Rename collision: {old} -> {new}")
        target.parent.mkdir(parents=True, exist_ok=True)
        source.rename(target)
        renamed[old] = new

    edited = 0
    for old, new in renamed.items():
        if old in {SCRIPT_PATH, WORKFLOW_PATH} or is_preserved_path(old):
            continue
        path = ROOT / new
        if not path.is_file():
            continue
        try:
            original = path.read_bytes()
            text = original.decode("utf-8")
        except (UnicodeDecodeError, OSError):
            continue

        updated = rewrite(text, generic_reaper=(old in GENERIC_REAPER_CONTENT))
        if updated != text:
            path.write_bytes(updated.encode("utf-8"))
            edited += 1

    leftovers: list[str] = []
    for old, new in renamed.items():
        if old in {SCRIPT_PATH, WORKFLOW_PATH} or is_preserved_path(old):
            continue
        path = ROOT / new
        if not path.is_file():
            continue
        try:
            data = path.read_bytes().decode("utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        if PRODUCT_LABEL.search(data) and old not in GENERIC_REAPER_CONTENT:
            leftovers.append(new)

    if leftovers:
        print("Legacy DAK OS product labels remain in:", file=sys.stderr)
        for item in sorted(set(leftovers))[:100]:
            print(f"  {item}", file=sys.stderr)
        return 2

    changed_paths = sum(1 for old, new in renamed.items() if old != new)
    print(f"DAK OS branding migration passed: renamed {changed_paths} tracked paths; updated {edited} text files.")
    print("Imported source snapshots, compatibility paths and duck-typing terminology were preserved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
