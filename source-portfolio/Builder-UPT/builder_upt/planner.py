from __future__ import annotations
from typing import Any
from .errors import PlanError
from .models import BuildPlan, BuildStep

def resolve_order(steps: list[dict[str, Any]]) -> list[str]:
    identifiers: list[str] = []
    duplicates: list[str] = []
    for step in steps:
        sid = step["step_id"]
        if sid in identifiers:
            duplicates.append(sid)
        else:
            identifiers.append(sid)
    if duplicates:
        raise PlanError("BUILDER-E001 duplicate step identifiers", details=duplicates)
    known = set(identifiers)
    missing = [[s["step_id"], dep] for s in steps for dep in s.get("dependencies", []) if dep not in known]
    if missing:
        raise PlanError("BUILDER-E006 unresolved build dependencies", details=missing)
    remaining = set(identifiers)
    ordered: list[str] = []
    while remaining:
        selected = next((s["step_id"] for s in steps if s["step_id"] in remaining and
                         all(dep not in remaining for dep in s.get("dependencies", []))), None)
        if selected is None:
            raise PlanError("BUILDER-E002 dependency cycle or unresolved edge", details=ordered)
        ordered.append(selected)
        remaining.remove(selected)
    return ordered

def build_plan(project_id: str, target: dict[str, Any], steps: list[dict[str, Any]]) -> BuildPlan:
    if not project_id:
        raise PlanError("BUILDER-E003 project_id is required")
    target_id = target.get("target_id", "")
    if not target_id:
        raise PlanError("BUILDER-E004 target_id is required")
    maturity = target.get("maturity", "partial")
    if maturity not in {"verified", "partial"}:
        raise PlanError("Target is not eligible for normal build", details=maturity)
    if not steps:
        raise PlanError("BUILDER-E005 no build steps supplied")
    order = resolve_order(steps)
    by_id = {step["step_id"]: step for step in steps}
    ordered_steps = tuple(BuildStep(
        step_id=sid,
        dependencies=tuple(by_id[sid].get("dependencies", [])),
        toolchain=by_id[sid].get("toolchain", ""),
        argv=tuple(by_id[sid]["argv"]),
        expected_artifacts=tuple(by_id[sid].get("expected_artifacts", [])),
        timeout_seconds=by_id[sid].get("timeout_seconds", 1800),
    ) for sid in order)
    return BuildPlan("builder-upt.build-plan.v1", project_id, target_id, maturity, ordered_steps)
