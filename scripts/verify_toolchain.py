#!/usr/bin/env python3
"""Verify exact toolchain versions and pinned action commits on the OS CI runner."""
from __future__ import annotations

import json
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def version(command: list[str], prefix: str = "") -> str | None:
    try:
        result = subprocess.run(command, check=True, capture_output=True, text=True)
    except (OSError, subprocess.CalledProcessError):
        return None
    lines = (result.stdout or result.stderr).strip().splitlines()
    return lines[0].removeprefix(prefix).strip() if lines else None


def main() -> int:
    lock_path = ROOT / "devices" / "toolchain.lock.json"
    try:
        lock = json.loads(lock_path.read_text(encoding="utf-8"))
        expected = lock["tools"]
    except (OSError, json.JSONDecodeError, KeyError, TypeError) as exc:
        print(f"ERROR: invalid toolchain lock: {exc}", file=sys.stderr)
        return 2
    observed = {
        "python": platform.python_version(),
        "cmake": version(["cmake", "--version"], "cmake version "),
        "gcc": version(["gcc", "-dumpfullversion", "-dumpversion"]),
        "ninja": version(["ninja", "--version"]),
        "gh": (version(["gh", "--version"], "gh version ") or "").split(" ", 1)[0] or None,
    }
    errors: list[str] = []
    if platform.system() != "Linux" or platform.machine() not in ("x86_64", "AMD64"):
        errors.append(f"runner must be Linux x86_64, got {platform.system()} {platform.machine()}")
    for name, required in expected.items():
        if observed.get(name) != required:
            errors.append(f"{name}: expected {required}, got {observed.get(name) or 'unavailable'}")

    workflow_path = ROOT / ".github" / "workflows" / "os-images.yml"
    workflow = workflow_path.read_text(encoding="utf-8")
    action_names = {
        "checkout": "actions/checkout",
        "cache": "actions/cache",
        "upload_artifact": "actions/upload-artifact",
        "download_artifact": "actions/download-artifact",
    }
    for name, action in lock["actions"].items():
        line = f"uses: {action_names[name]}@{action['commit']} # {action['version']}"
        if line not in workflow:
            errors.append(f"missing or mismatched action pin: {line}")
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Toolchain lock verified:")
    for name in sorted(observed):
        print(f"  {name}={observed[name]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
