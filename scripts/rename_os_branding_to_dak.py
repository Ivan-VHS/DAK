#!/usr/bin/env python3
"""Rename the retired Duck product branding to DAK across the tracked DAK repository.

The pass is conservative around Reaper's unrelated duck-typing language profile.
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

# These are compatibility contracts or distinct products, not display labels.
# Keep their v1 spellings until a versioned migration proves consumer parity.
PRESERVED_COMPATIBILITY_TOKENS = (
    "DuckStory", "DUCKSTORY", "duckstory",
    "DuckValue", "DuckCall", "DuckAbi",
    "DUCK_ABI", "DUCK_STATUS", "DUCK_OS", "duck_os",
    "DUCKOS", "DuckOS", "duckos",
    "DUCKID", "DuckID", "duckid",
    "DUCKPKG", "DuckPkg", "duckpkg",
)
PRESERVED_COMPATIBILITY_PREFIXES = (
    "include/duckos/",
    "include/duck/",
    "kernel/include/duckos/",
    "native/abi/include/duckos/",
    "federation/",
    "schemas/",
)

def is_compatibility_path(path: str) -> bool:
    normalized = path.lstrip("./")
    return any(normalized.startswith(prefix) for prefix in PRESERVED_COMPATIBILITY_PREFIXES)

REPLACEMENTS = (
    ("REAPER_DUCK_", "REAPER_DAK_"),
    ("ReaperDuck", "ReaperDAK"),
    ("DUCKBOOT", "DAKBOOT"),
    ("DuckBoot", "DAKBoot"),
    ("duckboot", "dakboot"),
    ("duck-sandbox", "dak-sandbox"),
    ("duck_codegen_fail", "dak_codegen_fail"),
    ("DUCK_", "DAK_"),
)

def rewrite(value: str, *, generic_reaper: bool = False) -> str:
    preserved: dict[str, str] = {}
    for index, token in enumerate(PRESERVED_COMPATIBILITY_TOKENS):
        marker = f"DAKCOMPAT__{index}__"
        if token in value:
            value = value.replace(token, marker)
            preserved[marker] = token
    for old, new in REPLACEMENTS:
        value = value.replace(old, new)
    if not generic_reaper:
        value = re.sub(r"\\bDUCK\\b", "DAK", value)
        value = re.sub(r"\\bDuck\\b", "DAK", value)
        value = re.sub(r"\\bduck\\b", "dak", value)
    for marker, token in preserved.items():
        value = value.replace(marker, token)
    return value

def git_ls_files() -> list[str]:
    raw = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT)
    return [p for p in raw.decode("utf-8").split("\0") if p]

def main() -> int:
    tracked = git_ls_files()
    renamed: dict[str, str] = {}
    for old in sorted(tracked, key=lambda p: (p.count("/"), len(p)), reverse=True):
        if old in GENERIC_REAPER_PATHS or old in {SCRIPT_PATH, WORKFLOW_PATH} or is_compatibility_path(old):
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
        if old in {SCRIPT_PATH, WORKFLOW_PATH} or is_compatibility_path(old):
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

    legacy = re.compile(
        r"(?i)(?:REAPER_DUCK_|ReaperDuck|DUCK_(?:BOOT|SOVEREIGN|PALETTE)|"
        r"\\bDuckBoot\\b|\\bDUCKBOOT\\b|\\bduckboot\\b|"
        r"duck-sandbox|duck-os|duck\\.runtime|duck-host)"
    )
    leftovers: list[str] = []
    for old, new in renamed.items():
        if old in {SCRIPT_PATH, WORKFLOW_PATH} or old in GENERIC_REAPER_CONTENT or is_compatibility_path(old):
            continue
        path = ROOT / new
        if not path.is_file():
            continue
        try:
            data = path.read_bytes().decode("utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        if legacy.search(data):
            leftovers.append(new)
    for old, new in renamed.items():
        if old not in GENERIC_REAPER_PATHS and old not in {SCRIPT_PATH, WORKFLOW_PATH} and not is_compatibility_path(old):
            has_preserved_token = any(
                token.casefold() in new.casefold()
                for token in PRESERVED_COMPATIBILITY_TOKENS
            )
            if not has_preserved_token and re.search(r"(?i)duck(?:os|boot|id|story|pkg)|duck-sandbox", new):
                leftovers.append(f"path:{new}")

    if leftovers:
        print("Legacy DAK branding remains in:", file=sys.stderr)
        for item in sorted(set(leftovers))[:100]:
            print(f"  {item}", file=sys.stderr)
        return 2

    changed_paths = sum(1 for old, new in renamed.items() if old != new)
    print(f"DAK branding migration passed: renamed {changed_paths} tracked paths; updated {edited} text files.")
    print("Reaper duck-typing APIs and fixtures were preserved.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
