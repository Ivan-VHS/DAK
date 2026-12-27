from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "desktop"))

from workbench_studio import evaluate_k3_operation
from kaskad_k3 import K3SyntaxError, parse_k3


class K3WorkbenchOperationTests(unittest.TestCase):
    def test_addition_carry_is_rendered_as_canonical_k3(self) -> None:
        result = evaluate_k3_operation("999", "1", "add")
        self.assertEqual(result.result_text, "1k")
        self.assertEqual(result.result_value, 1000)
        self.assertEqual(result.groups, (0, 1))
        self.assertEqual(result.depth, 2)
        self.assertEqual(result.valuation, 1)

    def test_subtraction_borrow_and_negative_result(self) -> None:
        result = evaluate_k3_operation("1", "2", "subtract")
        self.assertEqual(result.result_text, "-1")
        self.assertEqual(result.result_value, -1)
        self.assertEqual(result.groups, (1,))
        self.assertEqual(result.valuation, 0)

    def test_multiplication_preserves_zero_middle_group(self) -> None:
        result = evaluate_k3_operation("1k", "1k", "multiply")
        self.assertEqual(result.result_text, "1k0k")
        self.assertEqual(result.groups, (0, 0, 1))
        self.assertEqual(result.depth, 3)

    def test_compare_uses_exact_integer_order_and_profiles_difference(self) -> None:
        result = evaluate_k3_operation("999", "1k", "compare")
        self.assertEqual(result.comparison, -1)
        self.assertEqual(result.result_text, "999 < 1k")
        self.assertEqual(result.result_value, -1)
        self.assertEqual(result.groups, (1,))

    def test_negative_zero_valuation_is_defined_by_core(self) -> None:
        result = evaluate_k3_operation("5", "5", "subtract")
        self.assertEqual(result.result_value, 0)
        self.assertEqual(result.groups, (0,))
        self.assertEqual(result.depth, 1)

    def test_parser_rejects_noncanonical_operands(self) -> None:
        with self.assertRaises(K3SyntaxError):
            evaluate_k3_operation("01k2", "1", "add")

    def test_unknown_operation_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            evaluate_k3_operation("1", "1", "divide")

    def test_input_length_limit_is_reported(self) -> None:
        with self.assertRaises(ValueError):
            evaluate_k3_operation("1" * 121, "1", "add")


if __name__ == "__main__":
    unittest.main()
