from __future__ import annotations

import json
import unittest
from pathlib import Path

from scripts.validate_lco_claims import validate_lco_claim_registry


ROOT = Path(__file__).resolve().parents[1]


class LcoContinuityClaimTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.registry = json.loads(
            (ROOT / "research" / "continuity" / "claims.v1.json").read_text(encoding="utf-8")
        )
        cls.canonical = (
            ROOT / "docs" / "LIFE_CONTINUITY_OBSERVATORY_V1.md"
        ).read_text(encoding="utf-8")

    def test_canonical_hypothesis_register_is_consistent(self) -> None:
        self.assertEqual(validate_lco_claim_registry(self.registry, self.canonical), [])

    def test_rejects_duplicate_hypothesis_ids(self) -> None:
        broken = json.loads(json.dumps(self.registry))
        broken["claims"][1]["id"] = broken["claims"][0]["id"]
        errors = validate_lco_claim_registry(broken, self.canonical)
        self.assertTrue(any("duplicate claim id" in error for error in errors))

    def test_rejects_hypothesis_promotion_without_review(self) -> None:
        broken = json.loads(json.dumps(self.registry))
        broken["claims"][0]["status"] = "proven"
        errors = validate_lco_claim_registry(broken, self.canonical)
        self.assertTrue(any("may only remain an open hypothesis" in error for error in errors))

    def test_requires_falsifiers_and_limitations(self) -> None:
        broken = json.loads(json.dumps(self.registry))
        broken["claims"][0]["falsifiers"] = []
        broken["claims"][0]["limitations"] = []
        errors = validate_lco_claim_registry(broken, self.canonical)
        self.assertTrue(any("falsifiers" in error for error in errors))
        self.assertTrue(any("limitations" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
