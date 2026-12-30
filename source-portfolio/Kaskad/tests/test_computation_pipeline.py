from __future__ import annotations

import hashlib
import unittest

from kaskad_k3.computation_pipeline import (
    ComputationPlan, ComputationPlanError, ComputationTask, InputArtifact,
    ResourceBudget, TaskResult, plan_payload, result_chain_payload, sha256_json,
    validate_plan, validate_result, validate_result_chain,
)


def make_plan(tasks=None) -> ComputationPlan:
    artifact = InputArtifact("sample.input", "a" * 64, "application/json",
                             "fixture://sample", 128)
    budget = ResourceBudget(100, 4096, 5.0, 512)
    if tasks is None:
        tasks = (
            ComputationTask("task.base", "exact_arithmetic", "k3.normalize",
                            (), ("sample.input",), {"value": "0007"}, budget),
            ComputationTask("task.check", "property_check", "k3.invariant",
                            ("task.base",), ("sample.input",), {"property": "normal"},
                            budget),
        )
    return ComputationPlan("plan.demo", "Check exact normalization", "2026-12-10T00:00:00Z",
                           (artifact,), tuple(tasks), "claim.example",
                           ("No theorem is inferred from successful execution.",), budget)


def result(task_id: str, output: object, *, steps: int = 5) -> TaskResult:
    return TaskResult(task_id, "computed", "2026-12-10T00:00:01Z",
                      "2026-12-10T00:00:02Z", output, sha256_json(output),
                      steps, 128, 0.25, "python-3.12/linux-x86_64")


class ComputationPlanTests(unittest.TestCase):
    def test_plan_is_valid_and_order_is_deterministic(self) -> None:
        report = validate_plan(make_plan())
        self.assertTrue(report.valid, report.errors)
        self.assertEqual(report.topological_order, ("task.base", "task.check"))
        self.assertEqual(len(report.plan_sha256 or ""), 64)

    def test_plan_hash_does_not_depend_on_input_tuple_order(self) -> None:
        first = make_plan()
        reversed_tasks = tuple(reversed(first.tasks))
        second = make_plan(reversed_tasks)
        self.assertEqual(validate_plan(first).plan_sha256,
                         validate_plan(second).plan_sha256)

    def test_missing_dependency_is_rejected(self) -> None:
        task = ComputationTask("task.base", "exact_arithmetic", "normalize",
                               ("task.missing",), (), {}, ResourceBudget())
        report = validate_plan(make_plan((task,)))
        self.assertFalse(report.valid)
        self.assertTrue(any("unknown dependency" in error for error in report.errors))

    def test_dependency_cycle_is_rejected(self) -> None:
        a = ComputationTask("task.alpha", "exact_arithmetic", "a",
                            ("task.beta",), (), {}, ResourceBudget())
        b = ComputationTask("task.beta", "exact_arithmetic", "b",
                            ("task.alpha",), (), {}, ResourceBudget())
        report = validate_plan(make_plan((a, b)))
        self.assertFalse(report.valid)
        self.assertTrue(any("cycle" in error for error in report.errors))

    def test_unknown_input_reference_is_rejected(self) -> None:
        task = ComputationTask("task.only", "property_check", "check", (),
                                ("missing.input",), {}, ResourceBudget())
        report = validate_plan(make_plan((task,)))
        self.assertTrue(any("unknown input" in error for error in report.errors))

    def test_task_budget_cannot_exceed_plan(self) -> None:
        too_large = ResourceBudget(101, 4096, 5.0, 512)
        task = ComputationTask("task.only", "property_check", "check", (), (), {}, too_large)
        report = validate_plan(make_plan((task,)))
        self.assertTrue(any("step budget" in error for error in report.errors))

    def test_unknown_task_kind_is_rejected(self) -> None:
        with self.assertRaises(ComputationPlanError):
            ComputationTask("task.unknown", "magic", "run", (), (), {}, ResourceBudget())

    def test_budget_rejects_nan(self) -> None:
        with self.assertRaises(ComputationPlanError):
            ResourceBudget(max_wall_seconds=float("nan"))

    def test_boolean_is_not_an_integer_budget(self) -> None:
        with self.assertRaises(ComputationPlanError):
            ResourceBudget(max_steps=True)

    def test_non_finite_task_parameters_are_rejected_at_construction(self) -> None:
        with self.assertRaises(ComputationPlanError):
            ComputationTask("task.nan", "property_check", "check", (), (),
                            {"value": float("nan")}, ResourceBudget())

    def test_task_result_must_match_output_hash(self) -> None:
        with self.assertRaises(ComputationPlanError):
            TaskResult("task.base", "computed", "t1", "t2", {"value": 1},
                       "0" * 64, 1, 1, 0.1, "env")

    def test_task_result_budget_is_enforced(self) -> None:
        task = make_plan().tasks[0]
        oversized = result(task.task_id, {"value": 1}, steps=101)
        errors = validate_result(task, oversized)
        self.assertIn("result exceeded step budget", errors)

    def test_result_chain_requires_all_task_results(self) -> None:
        plan = make_plan()
        errors = validate_result_chain(plan, (result("task.base", {"value": "7"}),))
        self.assertTrue(any("missing result" in error for error in errors))

    def test_results_follow_dependency_order(self) -> None:
        plan = make_plan()
        outputs = (result("task.base", {"normalized": "7"}),
                   result("task.check", {"holds": True}))
        self.assertEqual(validate_result_chain(plan, outputs), ())
        payload = result_chain_payload(plan, outputs)
        self.assertEqual([row["task_id"] for row in payload["results"]],
                         ["task.base", "task.check"])
        self.assertIn("do not upgrade", payload["evidence_boundary"])

    def test_descendant_cannot_compute_after_failed_dependency(self) -> None:
        plan = make_plan()
        failed = TaskResult("task.base", "failed", "t1", "t2", {"error": "stop"},
                            sha256_json({"error": "stop"}), 1, 1, 0.1, "env")
        computed = result("task.check", {"holds": True})
        errors = validate_result_chain(plan, (failed, computed))
        self.assertTrue(any("did not compute successfully" in item for item in errors))

    def test_result_chain_rejects_unknown_task(self) -> None:
        plan = make_plan()
        errors = validate_result_chain(plan, (result("task.ghost", {}),))
        self.assertTrue(any("unknown task" in item for item in errors))


if __name__ == "__main__":
    unittest.main()
