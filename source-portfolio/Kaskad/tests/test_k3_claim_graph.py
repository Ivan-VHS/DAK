from __future__ import annotations

import unittest

from scripts.validate_k3_claim_graph import validate_claim_graph


class ClaimGraphTests(unittest.TestCase):
    def test_valid_dag(self) -> None:
        errors, claims, edges = validate_claim_graph(
            {
                "claims": [
                    {"id": "A", "dependencies": []},
                    {"id": "B", "dependencies": ["A"]},
                    {"id": "C", "dependencies": ["A", "B"]},
                ]
            }
        )
        self.assertEqual(errors, [])
        self.assertEqual(claims, 3)
        self.assertEqual(edges, 3)

    def test_unknown_reference_is_rejected(self) -> None:
        errors, _, _ = validate_claim_graph(
            {"claims": [{"id": "A", "dependencies": ["MISSING"]}]}
        )
        self.assertTrue(any("unknown claim MISSING" in error for error in errors))

    def test_duplicate_ids_are_rejected(self) -> None:
        errors, _, _ = validate_claim_graph(
            {"claims": [{"id": "A", "dependencies": []}, {"id": "A", "dependencies": []}]}
        )
        self.assertTrue(any("duplicate claim id: A" in error for error in errors))

    def test_self_dependency_is_rejected(self) -> None:
        errors, _, _ = validate_claim_graph(
            {"claims": [{"id": "A", "dependencies": ["A"]}]}
        )
        self.assertTrue(any("A depends on itself" in error for error in errors))

    def test_dependency_cycle_is_rejected(self) -> None:
        errors, _, _ = validate_claim_graph(
            {
                "claims": [
                    {"id": "A", "dependencies": ["B"]},
                    {"id": "B", "dependencies": ["A"]},
                ]
            }
        )
        self.assertTrue(any("dependency cycle detected" in error for error in errors))

    def test_repeated_dependency_is_rejected(self) -> None:
        errors, _, _ = validate_claim_graph(
            {"claims": [{"id": "A", "dependencies": []}, {"id": "B", "dependencies": ["A", "A"]}]}
        )
        self.assertTrue(any("repeats dependency A" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
