from __future__ import annotations

import json
import unittest
from pathlib import Path

import jsonschema


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]


class ApprovalContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(
            (REPOSITORY_ROOT / "schemas" / "approval-workflow.v1.schema.json").read_text(encoding="utf-8")
        )

    def test_canonical_rule_fixture_matches_schema(self) -> None:
        fixture = json.loads(
            (REPOSITORY_ROOT / "tests" / "fixtures" / "approval-workflow-v1.json").read_text(encoding="utf-8")
        )
        jsonschema.validate(fixture, self.schema)
        self.assertEqual(fixture["schema"], "dak.approval-rules.v1")

    def test_financial_contract_contains_no_binary_float_values(self) -> None:
        money = json.loads(
            (REPOSITORY_ROOT / "tests" / "fixtures" / "approval-money-v1.json").read_text(encoding="utf-8")
        )

        def inspect(value: object) -> None:
            if isinstance(value, float):
                self.fail("approval money fixtures must not contain float/double values")
            if isinstance(value, dict):
                for child in value.values():
                    inspect(child)
            elif isinstance(value, list):
                for child in value:
                    inspect(child)

        inspect(money)

    def test_currency_and_scale_are_explicit_in_schema(self) -> None:
        money_schema = self.schema["$defs"]["money"]
        self.assertEqual(money_schema["required"], ["amount_minor", "scale", "currency"])
        self.assertEqual(self.schema["$defs"]["currency"]["pattern"], "^[A-Z]{3}$")
        self.assertEqual(self.schema["$defs"]["scale"]["maximum"], 12)

    def test_protected_decision_actions_are_versioned(self) -> None:
        self.assertEqual(
            self.schema["$defs"]["decision"]["properties"]["action"]["enum"],
            ["APPROVE", "REJECT", "REQUEST_CHANGES", "DELEGATE"],
        )


if __name__ == "__main__":
    unittest.main()
