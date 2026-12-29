"""Read-only composition of Kaskad's canonical research evidence services.

The workspace combines three existing authorities without merging their
meaning: the hash-chained research ledger, deterministic computation receipts,
and the independently maintained mathematical review frontier.
"""
from __future__ import annotations

from collections.abc import Mapping, Sequence
from typing import Any

from .computation_pipeline import (
    ComputationPlan,
    TaskResult,
    result_chain_payload,
    sha256_json,
)
from .research_ledger import ResearchLedger
from .review_frontier import build_review_frontier


WORKSPACE_SCHEMA = "kaskad.research-workspace.v1"


class ResearchWorkspaceError(ValueError):
    """Invalid or unverifiable input to a research workspace snapshot."""


def build_research_workspace(
    ledger: ResearchLedger,
    plan: ComputationPlan,
    results: Sequence[TaskResult],
    claim_registry: Mapping[str, Any],
) -> dict[str, Any]:
    """Return one deterministic, read-only view over research and computation.

    A valid computation remains computational evidence only. The review
    frontier remains a planning projection, not a proof checker or status
    promotion mechanism. The input ledger and claim registry are never mutated.
    """
    if not isinstance(ledger, ResearchLedger):
        raise ResearchWorkspaceError("ledger must be a ResearchLedger")
    if not ledger.verify_chain():
        raise ResearchWorkspaceError("research ledger event chain is invalid")

    ledger_snapshot = ledger.snapshot()
    computation = result_chain_payload(plan, results)
    review = build_review_frontier(claim_registry)

    workspace: dict[str, Any] = {
        "schema": WORKSPACE_SCHEMA,
        "research_ledger": ledger_snapshot,
        "computation": computation,
        "review_frontier": review,
        "semantics": {
            "computation_is_not_proof": True,
            "review_frontier_is_planning_only": True,
            "hypothesis_status_is_not_auto_promoted": True,
            "claim_registry_is_read_only": True,
        },
    }
    workspace["workspace_sha256"] = sha256_json(workspace)
    return workspace


__all__ = ["WORKSPACE_SCHEMA", "ResearchWorkspaceError", "build_research_workspace"]
