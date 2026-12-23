#!/usr/bin/env python3
"""Verify the locked runner toolchain and emit executable checksum evidence."""
from __future__ import annotations

import argparse
import hashlib
import json
import platform
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def digest_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def version(command: list[str], prefix: str = "") -> str | None:
    try:
        result = subprocess.run(command, check=True, capture_output=True, text=True)
    except (OSError, subprocess.CalledProcessError):
        return None
    lines = (result.stdout or result.stderr).strip().splitlines()
    return lines[0].removeprefix(prefix).strip() if lines else None


def executable_evidence(name: str, command: list[str]) -> dict[str, str] | None:
    executable = Path(sys.executable) if name == "python" else Path(shutil.which(command[0]) or "")
    if not executable.is_file():
        return None
    resolved = executable.resolve()
    return {"path": str(resolved), "sha256": digest_file(resolved)}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-evidence", type=Path)
    args = parser.parse_args(argv)
    lock_path = ROOT / "devices" / "toolchain.lock.json"
    try:
        lock = json.loads(lock_path.read_text(encoding="utf-8"))
        expected = lock["tools"]
    except (OSError, json.JSONDecodeError, KeyError, TypeError) as exc:
        print(f"ERROR: invalid toolchain lock: {exc}", file=sys.stderr)
        return 2

    commands = {
        "python": [sys.executable, "--version"],
        "cmake": ["cmake", "--version"],
        "gcc": ["gcc", "-dumpfullversion", "-dumpversion"],
        "ninja": ["ninja", "--version"],
        "gh": ["gh", "--version"],
    }
    observed = {
        "python": platform.python_version(),
        "cmake": version(commands["cmake"], "cmake version "),
        "gcc": version(commands["gcc"]),
        "ninja": version(commands["ninja"]),
        "gh": (version(commands["gh"], "gh version ") or "").split(" ", 1)[0] or None,
    }
    binaries = {name: executable_evidence(name, command) for name, command in commands.items()}
    errors: list[str] = []
    if platform.system() != "Linux" or platform.machine() not in ("x86_64", "AMD64"):
        errors.append(f"runner must be Linux x86_64, got {platform.system()} {platform.machine()}")
    for name, required in expected.items():
        if observed.get(name) != required:
            errors.append(f"{name}: expected {required}, got {observed.get(name) or 'unavailable'}")
        if binaries.get(name) is None:
            errors.append(f"{name}: executable could not be resolved for SHA-256 evidence")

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

    evidence = {
        "schema": "dak.os-runner-toolchain-evidence.v1",
        "platform": {"system": platform.system(), "machine": platform.machine(), "release": platform.release()},
        "runner": lock["runner"],
        "toolchain_lock_sha256": digest_file(lock_path),
        "tools": {
            name: {"version": observed[name], **binaries[name]}
            for name in sorted(observed)
        },
        "actions": lock["actions"],
    }
    if args.write_evidence:
        args.write_evidence.parent.mkdir(parents=True, exist_ok=True)
        args.write_evidence.write_text(json.dumps(evidence, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print("Toolchain lock and executable SHA-256 evidence verified:")
    for name in sorted(observed):
        print(f"  {name}={observed[name]} sha256={binaries[name]['sha256']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
