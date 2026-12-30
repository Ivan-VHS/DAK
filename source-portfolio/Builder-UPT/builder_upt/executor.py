from __future__ import annotations
import hashlib
import json
import os
import shutil
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable
from .errors import BuildError, SafetyError
from .models import BuildPlan
from .safety import clean_environment, safe_output_root, validate_command, validate_relative_artifact

LogCallback = Callable[[str], None]

def default_cache_root() -> Path:
    if os.name == "nt":
        return Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
    return Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache"))

def run_plan(plan: BuildPlan, project: Path, *, output: Path | None = None,
             confirm: bool = False, log: LogCallback | None = None) -> dict[str, Any]:
    if confirm is not True:
        raise SafetyError("Build execution requires explicit confirmation")
    output_root = safe_output_root(default_cache_root(), project, output)
    output_root.mkdir(parents=True, exist_ok=True)
    events: list[dict[str, Any]] = []
    started = datetime.now(timezone.utc).isoformat()
    build_env = clean_environment()
    for step in plan.ordered_steps:
        validate_command(step.argv)
        line = "$ " + " ".join(step.argv)
        if log:
            log(line)
        begin = time.monotonic()
        try:
            completed = subprocess.run(
                list(step.argv), cwd=project, env=build_env,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, encoding="utf-8", errors="replace",
                timeout=step.timeout_seconds, check=False,
            )
        except subprocess.TimeoutExpired as exc:
            output_text = exc.stdout or ""
            if isinstance(output_text, bytes):
                output_text = output_text.decode("utf-8", errors="replace")
            events.append({"step_id": step.step_id, "status": "timeout", "duration_seconds": time.monotonic()-begin,
                           "output": output_text[-20000:]})
            raise BuildError(f"Step {step.step_id} timed out", details=events) from exc
        except OSError as exc:
            raise BuildError(f"Cannot launch {step.step_id}: {exc}", details=events) from exc
        output_text = completed.stdout or ""
        if log and output_text:
            for part in output_text.splitlines():
                log(part)
        event = {"step_id": step.step_id, "status": "success" if completed.returncode == 0 else "failed",
                 "exit_code": completed.returncode, "duration_seconds": round(time.monotonic()-begin, 3),
                 "output_tail": output_text[-20000:]}
        events.append(event)
        if completed.returncode != 0:
            raise BuildError(f"Step {step.step_id} failed with exit code {completed.returncode}", details=events)
    artifacts: list[dict[str, Any]] = []
    for step in plan.ordered_steps:
        for relative in step.expected_artifacts:
            artifact_path = validate_relative_artifact(output_root, relative)
            if not artifact_path.is_file():
                raise BuildError(f"Expected artifact is missing: {relative}", details=events)
            artifacts.append({"artifact_id": relative, "target_id": plan.target_id,
                              "path": str(artifact_path), "size": artifact_path.stat().st_size,
                              "digest": sha256_file(artifact_path), "status": "verified"})
    finished = datetime.now(timezone.utc).isoformat()
    receipt = {"schema": "builder-upt.build-receipt.v1", "project_id": plan.project_id,
               "target_id": plan.target_id, "plan_schema": plan.schema,
               "started_at": started, "finished_at": finished,
               "output_directory": str(output_root), "steps": events,
               "artifacts": artifacts, "status": "succeeded"}
    receipt_path = output_root / "builder-upt-receipt.json"
    temporary = receipt_path.with_suffix(".tmp")
    temporary.write_text(json.dumps(receipt, indent=2, ensure_ascii=False), encoding="utf-8")
    temporary.replace(receipt_path)
    return receipt

def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()
