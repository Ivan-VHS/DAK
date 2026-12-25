#!/usr/bin/env python3
"""Validate the 563-entry Duck userland catalogue and its Reaper source of truth."""

from __future__ import annotations

import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "catalogs" / "system-programs.v1.json"
PACKAGED_PATH = ROOT / "rootfs" / "usr" / "share" / "duck" / "system-programs.v1.json"
SCHEMA_PATH = ROOT / "schemas" / "system-programs.v1.schema.json"
SOURCE_PATH = ROOT / "DAK" / "userland" / "system_programs.rpr"
POLICY_PATH = ROOT / "distribution" / "system-programs-policy.v1.json"
BROKER_PATH = ROOT / "dak" / "system_programs" / "broker.py"
HOOK_PATH = ROOT / "packaging" / "live-build" / "0500-install-dak.hook.chroot"
BUILD_SCRIPT_PATH = ROOT / "tools" / "build-live-image.sh"

ROW = re.compile(
    r'^\s*\["(SYS-[0-9]{3})", "([^"]+)", "([^"]+)", "([^"]+)", '
    r'"([^"]+)", (true|false), "([^"]+)"\],\s*$',
    re.MULTILINE,
)


def read_json(path: Path) -> Any:
    return json.loads(path.read_text(encoding="utf-8"))


def source_programs() -> list[dict[str, Any]]:
    source_text = SOURCE_PATH.read_text(encoding="utf-8")
    records = []
    for match in ROW.finditer(source_text):
        program_id, name, category, capability, mode, privileged, summary = match.groups()
        records.append({
            "id": program_id,
            "name": name,
            "category": category,
            "capability": capability,
            "mode": mode,
            "privileged": privileged == "true",
            "summary": summary,
        })
    return records


def validate() -> list[str]:
    errors: list[str] = []
    try:
        catalog = read_json(CATALOG_PATH)
        packaged = read_json(PACKAGED_PATH)
        schema = read_json(SCHEMA_PATH)
        source = source_programs()
        policy = read_json(POLICY_PATH)
    except (OSError, json.JSONDecodeError) as exc:
        return [f"cannot load catalogue inputs: {exc}"]

    try:
        Draft202012Validator.check_schema(schema)
        errors.extend(
            f"catalogue schema: {error.message}"
            for error in Draft202012Validator(schema).iter_errors(catalog)
        )
    except Exception as exc:
        errors.append(f"invalid JSON Schema: {exc}")

    programs = catalog.get("programs", []) if isinstance(catalog, dict) else []
    if catalog != packaged:
        errors.append("rootfs package manifest differs from source catalogue")
    if catalog.get("count") != 563 or len(programs) != 563:
        errors.append(f"expected exactly 563 applets, got {len(programs)}")
    if len(source) != 563:
        errors.append(f"expected exactly 563 Reaper source rows, got {len(source)}")
    if source != programs:
        errors.append("Reaper descriptor rows and JSON catalogue differ")

    names = [item.get("name") for item in programs if isinstance(item, dict)]
    ids = [item.get("id") for item in programs if isinstance(item, dict)]
    if len(names) != len(set(names)):
        errors.append("program names are not unique")
    if len(ids) != len(set(ids)):
        errors.append("program IDs are not unique")
    expected_ids = [f"SYS-{index:03d}" for index in range(1, 564)]
    if ids != expected_ids:
        errors.append("IDs must be contiguous from SYS-001 through SYS-563")

    expected_counts = dict(Counter(item.get("category") for item in programs if isinstance(item, dict)))
    if catalog.get("category_counts") != expected_counts:
        errors.append("category_counts does not match the catalogue")

    native = {item.get("name") for item in programs if item.get("mode") == "reaper-native"}
    if native != {"true", "false", "help", "version"}:
        errors.append(f"unexpected builtin set: {sorted(native)}")
    if any(item.get("privileged") and item.get("mode") == "reaper-native" for item in programs):
        errors.append("privileged commands cannot be direct Reaper builtins")
    if not isinstance(policy, dict) or policy.get("schema") != "duck.system-programs-policy/v1":
        errors.append("default image policy schema is missing or invalid")
    else:
        privileged_commands = policy.get("privileged_commands", [])
        allowed_capabilities = policy.get("allowed_capabilities", [])
        if policy.get("allow_privileged") is not False or privileged_commands != []:
            errors.append("image policy must keep privileged commands disabled by default")
        expected_caps = sorted({item.get("capability") for item in programs if not item.get("privileged")})
        if sorted(allowed_capabilities) != expected_caps:
            errors.append("default policy capabilities do not match non-privileged catalogue entries")
    try:
        broker_text = BROKER_PATH.read_text(encoding="utf-8")
        hook_text = HOOK_PATH.read_text(encoding="utf-8")
        build_text = BUILD_SCRIPT_PATH.read_text(encoding="utf-8")
        pyproject_text = (ROOT / "pyproject.toml").read_text(encoding="utf-8")
        if "shell=False" not in broker_text or "subprocess.run(" not in broker_text:
            errors.append("host broker must use direct argv subprocess execution")
        if "duck-system" not in pyproject_text:
            errors.append("duck-system console entry point is missing from pyproject.toml")
        if "system-programs.v1.json" not in hook_text or "/usr/local/bin/duck-system" not in hook_text:
            errors.append("live rootfs hook does not install the catalogue and applet links")
        if "dak.list.chroot" not in build_text or "0500-install-dak.hook.chroot" not in build_text:
            errors.append("live image builder does not use the current DAK package list and hook")
        if "duckos.list.chroot" in build_text or "0500-install-duckos.hook.chroot" in build_text:
            errors.append("live image builder still references missing legacy DuckOS packaging files")
    except OSError as exc:
        errors.append(f"host broker or live image packaging input is missing: {exc}")
    return errors


def main() -> int:
    errors = validate()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Validated 563 Duck applets, Reaper/rootfs parity, host broker, least-privilege policy and live-image wiring.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
