import pytest
from builder_upt.errors import PlanError
from builder_upt.planner import build_plan, resolve_order


def steps():
    return [
        {"step_id": "configure", "dependencies": [], "toolchain": "cmake", "argv": ["cmake", "-S", "."]},
        {"step_id": "compile", "dependencies": ["configure"], "toolchain": "cmake", "argv": ["cmake", "--build", "."]},
        {"step_id": "package", "dependencies": ["compile"], "toolchain": "zip", "argv": ["python", "-m", "zipfile"]},
    ]

def test_dependency_first_order():
    assert resolve_order(steps()) == ["configure", "compile", "package"]

def test_missing_dependency_is_rejected():
    broken = steps()
    broken[0]["dependencies"] = ["missing"]
    with pytest.raises(PlanError, match="unresolved build dependencies"):
        resolve_order(broken)

def test_cycle_is_rejected():
    cycle = [
        {"step_id": "a", "dependencies": ["b"], "argv": ["a"]},
        {"step_id": "b", "dependencies": ["a"], "argv": ["b"]},
    ]
    with pytest.raises(PlanError, match="cycle"):
        resolve_order(cycle)

def test_duplicate_ids_are_rejected():
    duplicate = steps() + [dict(steps()[0])]
    with pytest.raises(PlanError, match="duplicate"):
        resolve_order(duplicate)

def test_plan_is_only_a_plan():
    plan = build_plan("demo", {"target_id": "linux-x64", "maturity": "verified"}, steps())
    assert plan.execution == "plan_only"
    assert plan.commands_executed is False
    assert plan.ordered_steps[-1].step_id == "package"

def test_experimental_target_is_blocked():
    with pytest.raises(PlanError):
        build_plan("demo", {"target_id": "preview", "maturity": "experimental"}, steps())
