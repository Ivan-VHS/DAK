from __future__ import annotations
import json
from pathlib import Path
from typing import Any
from .errors import ManifestError

SCHEMA = "builder-upt.project.v1"

def load_manifest(path: Path) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ManifestError(f"Cannot read project manifest: {exc}") from exc
    validate_manifest(data)
    return data

def validate_manifest(data: Any) -> None:
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        raise ManifestError(f"Manifest schema must be {SCHEMA}")
    if not isinstance(data.get("name"), str) or not data["name"].strip():
        raise ManifestError("Project name is required")
    targets = data.get("targets")
    if not isinstance(targets, list) or not targets:
        raise ManifestError("At least one target is required")
    ids: set[str] = set()
    for target in targets:
        if not isinstance(target, dict):
            raise ManifestError("Target entries must be objects")
        target_id = target.get("target_id")
        if not isinstance(target_id, str) or not target_id or target_id in ids:
            raise ManifestError("Target IDs must be non-empty and unique")
        ids.add(target_id)
        maturity = target.get("maturity", "partial")
        if maturity not in {"verified", "partial", "experimental"}:
            raise ManifestError(f"Unsupported target maturity: {maturity}")
        steps = target.get("steps")
        if not isinstance(steps, list) or not steps:
            raise ManifestError(f"Target {target_id} must declare build steps")
        step_ids: set[str] = set()
        for step in steps:
            if not isinstance(step, dict):
                raise ManifestError("Build steps must be objects")
            sid = step.get("step_id")
            if not isinstance(sid, str) or not sid or sid in step_ids:
                raise ManifestError(f"Step IDs must be unique in target {target_id}")
            step_ids.add(sid)
            argv = step.get("argv")
            if not isinstance(argv, list) or not argv or not all(isinstance(x, str) and x for x in argv):
                raise ManifestError(f"Step {sid} must have a non-empty argv string array")
            dependencies = step.get("dependencies", [])
            if not isinstance(dependencies, list) or not all(isinstance(x, str) and x for x in dependencies):
                raise ManifestError(f"Step {sid} dependencies must be a string array")
            artifacts = step.get("expected_artifacts", [])
            if not isinstance(artifacts, list) or not all(isinstance(x, str) and x for x in artifacts):
                raise ManifestError(f"Step {sid} expected_artifacts must be a string array")
            timeout = step.get("timeout_seconds", 1800)
            if not isinstance(timeout, int) or timeout < 1 or timeout > 86400:
                raise ManifestError(f"Invalid timeout for step {sid}")
