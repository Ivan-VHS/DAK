from __future__ import annotations
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

@dataclass(frozen=True)
class Toolchain:
    name: str
    executable: str | None
    version: str | None = None
    available: bool = False

@dataclass(frozen=True)
class Project:
    root: Path
    name: str
    kind: str
    manifest: Path | None = None
    metadata: dict[str, Any] = field(default_factory=dict)

@dataclass(frozen=True)
class BuildStep:
    step_id: str
    dependencies: tuple[str, ...]
    toolchain: str
    argv: tuple[str, ...]
    expected_artifacts: tuple[str, ...] = ()
    timeout_seconds: int = 1800

@dataclass(frozen=True)
class BuildPlan:
    schema: str
    project_id: str
    target_id: str
    target_maturity: str
    ordered_steps: tuple[BuildStep, ...]
    execution: str = "plan_only"
    commands_executed: bool = False

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema": self.schema,
            "project_id": self.project_id,
            "target_id": self.target_id,
            "target_maturity": self.target_maturity,
            "ordered_steps": [
                {"step_id": s.step_id, "dependencies": list(s.dependencies),
                 "toolchain": s.toolchain, "argv": list(s.argv),
                 "expected_artifacts": list(s.expected_artifacts),
                 "timeout_seconds": s.timeout_seconds, "execution": "not_started"}
                for s in self.ordered_steps
            ],
            "execution": self.execution,
            "commands_executed": self.commands_executed,
        }
