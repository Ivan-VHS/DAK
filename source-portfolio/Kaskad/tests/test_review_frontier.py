from __future__ import annotations

import unittest

from kaskad_k3 import build_proof_frontier, build_review_frontier
from kaskad_k3.proof_frontier import build_proof_frontier as legacy_module_entry


CLAIM_STATUSES = [
    "definition",
    "proof_written_pending_independent_review",
    "open_hypothesis",
    "catalogue_integrity_verified_by_ci",
]


def claim_registry():
    return {
        "status_vocabulary": list(CLAIM_STATUSES),
        "claims": [
            {"id": "A", "kind": "definition", "evidence_status": "definition", "dependencies": []},
            {
                "id": "B", "kind": "theorem",
                "evidence_status": "proof_written_pending_independent_review",
                "dependencies": ["A"],
            },
            {
                "id": "C", "kind": "theorem",
                "evidence_status": "open_hypothesis",
                "dependencies": ["B"],
            },
            {
                "id": "D", "kind": "hypothesis",
                "evidence_status": "open_hypothesis",
                "dependencies": ["A"],
            },
        ],
    }


class ReviewFrontierTests(unittest.TestCase):
    def test_legacy_names_remain_compatible(self):
        self.assertIs(build_proof_frontier, build_review_frontier)
        self.assertIs(legacy_module_entry, build_review_frontier)

    def test_claims_with_closed_dependencies_enter_review_frontier(self):
        report = build_review_frontier(claim_registry())

        self.assertEqual(report["schema"], "kaskad.proof-frontier.v1")
        self.assertEqual([item["id"] for item in report["frontier"]], ["B", "D"])
        self.assertEqual(
            report["frontier"][0]["next_action"],
            "request_independent_review",
        )
        self.assertEqual(
            report["frontier"][1]["next_action"],
            "specify_discriminating_obligations",
        )

    def test_unresolved_dependencies_remain_blocked(self):
        report = build_review_frontier(claim_registry())

        self.assertEqual([item["id"] for item in report["blocked"]], ["C"])
        self.assertEqual(report["blocked"][0]["unresolved_dependencies"], ["B"])

    def test_statuses_are_preserved_and_input_is_not_mutated(self):
        source = claim_registry()
        before = repr(source)

        report = build_review_frontier(source)

        self.assertEqual(repr(source), before)
        self.assertEqual(
            report["frontier"][0]["evidence_status"],
            "proof_written_pending_independent_review",
        )
        self.assertEqual(
            report["frontier"][0]["status_preserved"],
            "proof_written_pending_independent_review",
        )
        self.assertIn("does not prove claims", report["semantics"])

    def test_unknown_dependency_duplicate_id_and_cycle_are_rejected(self):
        value = claim_registry()
        value["claims"][1]["dependencies"] = ["MISSING"]
        with self.assertRaisesRegex(ValueError, "unknown claim"):
            build_review_frontier(value)

        value = claim_registry()
        value["claims"].append(dict(value["claims"][0]))
        with self.assertRaisesRegex(ValueError, "duplicate claim id"):
            build_review_frontier(value)

        value = claim_registry()
        value["claims"][1]["dependencies"] = ["C"]
        value["claims"][2]["dependencies"] = ["B"]
        with self.assertRaisesRegex(ValueError, "cycle"):
            build_review_frontier(value)

    def test_unknown_status_and_repeated_dependency_are_rejected(self):
        value = claim_registry()
        value["claims"][1]["evidence_status"] = "proved_by_magic"
        with self.assertRaisesRegex(ValueError, "unknown evidence status"):
            build_review_frontier(value)

        value = claim_registry()
        value["claims"][1]["dependencies"] = ["A", "A"]
        with self.assertRaisesRegex(ValueError, "repeats"):
            build_review_frontier(value)


if __name__ == "__main__":
    unittest.main()
