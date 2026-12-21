#!/usr/bin/env python3
"""Validate the Duck userland vertical-slice maturity contract and its evidence paths."""

from __future__ import annotations

import copy
import json
import sys
from pathlib import Path, PurePosixPath
from typing import Any

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / ".architecture" / "duck-userland-vertical-slice.v1.json"
SCHEMA_PATH = ROOT / ".architecture" / "duck-userland-vertical-slice.v1.schema.json"
STAGE_ORDER = [
    "limine-boot",
    "kernel-bootstrap",
    "dabi64-kernel-boundary",
    "user-mode-process",
    "mora-kernel-session",
    "system-app-launch",
]
SUCCESS_STATUS = {
    "kernel_dabi64_dispatcher_verified": ("dabi64-kernel-boundary", {"kernel_dispatcher_verified", "native_user_mode_tested", "duck_native_session", "duck_native_app_launch"}),
    "ring3_entry_verified": ("user-mode-process", {"native_user_mode_tested", "duck_native_session", "duck_native_app_launch"}),
    "elf64_loader_verified": ("user-mode-process", {"native_user_mode_tested", "duck_native_session", "duck_native_app_launch"}),
    "mora_kernel_session_verified": ("mora-kernel-session", {"duck_native_session", "duck_native_app_launch"}),
    "system_app_duck_launch_verified": ("system-app-launch", {"duck_native_app_launch"}),
}


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"{path}: {exc}") from exc
    if not isinstance(value, dict):
        raise ValueError(f"{path}: top-level value must be an object")
    return value


def validate_data(data: dict[str, Any], schema: dict[str, Any], root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    validator = Draft202012Validator(schema)
    for error in sorted(validator.iter_errors(data), key=lambda item: list(map(str, item.path))):
        location = ".".join(str(part) for part in error.path) or "$"
        errors.append(f"{location}: {error.message}")

    stages = data.get("stages")
    if not isinstance(stages, list):
        return errors

    positions = {stage.get("id"): index for index, stage in enumerate(stages) if isinstance(stage, dict)}
    ids = [stage.get("id") for stage in stages if isinstance(stage, dict)]
    if ids != STAGE_ORDER:
        errors.append("stages must follow the six canonical vertical-slice gates in dependency order")

    root_resolved = root.resolve()
    for index, stage in enumerate(stages):
        if not isinstance(stage, dict):
            continue
        stage_id = stage.get("id")
        if stage.get("order") != index + 1:
            errors.append(f"{stage_id}: order must match its canonical position")
        for dependency in stage.get("depends_on", []):
            if dependency not in positions:
                errors.append(f"{stage_id}: unknown dependency {dependency}")
            elif positions[dependency] >= index:
                errors.append(f"{stage_id}: dependency {dependency} must appear before this stage")

        for item in stage.get("current_evidence", []):
            if not isinstance(item, dict):
                continue
            raw_path = item.get("path")
            if not isinstance(raw_path, str) or not raw_path.strip():
                errors.append(f"{stage_id}: evidence path must be non-empty")
                continue
            relative = PurePosixPath(raw_path)
            if relative.is_absolute() or ".." in relative.parts or "\\" in raw_path:
                errors.append(f"{stage_id}: unsafe evidence path {raw_path}")
                continue
            target = (root / Path(*relative.parts)).resolve()
            try:
                target.relative_to(root_resolved)
            except ValueError:
                errors.append(f"{stage_id}: evidence path escapes repository: {raw_path}")
                continue
            if not target.exists():
                errors.append(f"{stage_id}: evidence path does not exist: {raw_path}")

    global_state = data.get("global_state", {})
    stage_by_id = {stage.get("id"): stage for stage in stages if isinstance(stage, dict)}
    for flag, (stage_id, allowed_statuses) in SUCCESS_STATUS.items():
        stage = stage_by_id.get(stage_id, {})
        claimed = stage.get("status") in allowed_statuses
        verified = global_state.get(flag) is True
        if verified and not claimed:
            errors.append(f"global_state.{flag} is true but {stage_id} is not promoted with matching evidence status")
        if claimed and not verified:
            errors.append(f"{stage_id} claims a verified native state while global_state.{flag} is false")

    all_flags = all(global_state.get(flag) is True for flag in SUCCESS_STATUS)
    if global_state.get("vertical_slice_complete") is True and not all_flags:
        errors.append("vertical_slice_complete requires every native vertical-slice evidence flag")
    if global_state.get("vertical_slice_complete") is True:
        final_stage = stage_by_id.get("system-app-launch", {})
        if final_stage.get("status") != "duck_native_app_launch":
            errors.append("vertical_slice_complete requires a Duck-native system application launch")
    if global_state.get("vertical_slice_complete") is False and stage_by_id.get("system-app-launch", {}).get("status") == "duck_native_app_launch":
        errors.append("system-app-launch cannot be promoted while vertical_slice_complete is false")

    return errors


def validate_repository(root: Path = ROOT) -> list[str]:
    try:
        data = read_json(root / ".architecture" / "duck-userland-vertical-slice.v1.json")
        schema = read_json(root / ".architecture" / "duck-userland-vertical-slice.v1.schema.json")
    except ValueError as exc:
        return [str(exc)]
    if schema.get("$schema") != "https://json-schema.org/draft/2020-12/schema":
        return ["schema must use JSON Schema draft 2020-12"]
    return validate_data(data, schema, root)


def main() -> int:
    errors = validate_repository()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("Duck userland vertical slice: ordered evidence valid; native process and app-launch gates remain honestly pending.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
