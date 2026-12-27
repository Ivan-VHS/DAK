from __future__ import annotations

import copy
import unittest

from kaskad_k3.computation_pipeline import (
    ComputationPlan,
    ComputationTask,
    InputArtifact,
    ResourceBudget,
    TaskResult,
    sha256_json,
)
from kaskad_k3.research_ledger import ResearchLedger
from kaskad_k3.research_workspace import (
    ResearchWorkspaceError,
    build_research_workspace,
)


def make_plan_and_results():
    artifact = InputArtifact(
        "sample.input",
        "a" * 64,
        "application/json",
        "fixture://sample",
        128,
    )
    budget = ResourceBudget(100, 4096, 5.0, 512)
    task = ComputationTask(
        "task.normalize",
        "exact_arithmetic",
        "k3.normalize",
        (),
        ("sample.input",),
        {"value": "0007"},
        budget,
    )
    plan = ComputationPlan(
        "plan.workspace",
        "Validate one exact normalization",
        "2026-12-10T00:00:00Z",
        (artifact,),
        (task,),
        "claim.workspace",
        ("A successful computation is not a proof.",),
        budget,
    )
    output = {"normalized": "7"}
    result = TaskResult(
        "task.normalize",
        "computed",
        "2026-12-10T00:00:01Z",
        "2026-12-10T00:00:02Z",
        output,
        sha256_json(output),
        4,
        128,
        0.25,
        "python-3.12/linux-x86_64",
    )
    return plan, (result,)


def claim_registry():
    return {
        "status_vocabulary": [
            "definition",
            "proof_written_pending_independent_review",
            "open_hypothesis",
            "catalogue_integrity_verified_by_ci",
        ],
        "claims": [
            {
                "id": "claim.workspace",
                "kind": "theorem",
                "evidence_status": "proof_written_pending_independent_review",
                "dependencies": [],
            }
        ],
    }


class ResearchWorkspaceTests(unittest.TestCase):
    def make_ledger(self):
        ledger = ResearchLedger()
        ledger.add_hypothesis(
            "hypothesis.workspace",
            "A candidate statement used by the workspace fixture.",
            "fixture-only",
            created_at_utc="2026-12-10T00:00:00Z",
        )
        return ledger

    def test_workspace_composes_three_sources_without_promoting_claims(self):
        ledger = self.make_ledger()
        registry = claim_registry()
        original_registry = copy.deepcopy(registry)
        plan, results = make_plan_and_results()

        workspace = build_research_workspace(ledger, plan, results, registry)

        self.assertEqual(workspace["schema"], "kaskad.research-workspace.v1")
        self.assertTrue(workspace["semantics"]["computation_is_not_proof"])
        self.assertTrue(workspace["semantics"]["review_frontier_is_planning_only"])
        self.assertEqual(
            workspace["research_ledger"]["hypotheses"][0]["status"],
            "proposed",
        )
        self.assertEqual(
            workspace["review_frontier"]["frontier"][0]["evidence_status"],
            "proof_written_pending_independent_review",
        )
        self.assertEqual(registry, original_registry)
        self.assertTrue(ledger.verify_chain())
        self.assertEqual(len(workspace["workspace_sha256"]), 64)

    def test_workspace_snapshot_is_deterministic(self):
        ledger = self.make_ledger()
        plan, results = make_plan_and_results()
        first = build_research_workspace(ledger, plan, results, claim_registry())
        second = build_research_workspace(ledger, plan, results, claim_registry())
        self.assertEqual(first, second)

    def test_invalid_ledger_chain_is_rejected(self):
        ledger = self.make_ledger()
        ledger.events[0]["payload"]["status"] = "reviewed"
        plan, results = make_plan_and_results()
        with self.assertRaisesRegex(ResearchWorkspaceError, "event chain"):
            build_research_workspace(ledger, plan, results, claim_registry())


if __name__ == "__main__":
    unittest.main()
