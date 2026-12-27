from __future__ import annotations

import unittest
from fractions import Fraction

from kaskad_k3 import K3BatchError, evaluate_batch


class BatchEvaluatorTests(unittest.TestCase):
    def test_batch_composes_exact_arithmetic_and_metric_operations(self) -> None:
        results = evaluate_batch([
            {"op": "add", "args": ["1k", "2"]},
            {"op": "parse", "args": ["1k2"]},
            {"op": "residue", "args": [1002003, 2]},
            {"op": "distance", "args": [1000, 0]},
            {"op": "unit", "args": [7]},
        ])
        self.assertEqual(results[0], "1k2")
        self.assertEqual(results[1], 1002)
        self.assertEqual(results[2], 2003)
        self.assertEqual(results[3], Fraction(1, 1000))
        self.assertTrue(results[4])

    def test_empty_batch_is_a_valid_empty_result(self) -> None:
        self.assertEqual(evaluate_batch([]), ())

    def test_batch_reports_the_failing_operation_index(self) -> None:
        with self.assertRaises(K3BatchError) as raised:
            evaluate_batch([
                {"op": "add", "args": ["1", "2"]},
                {"op": "parse", "args": ["not-k3"]},
                {"op": "multiply", "args": ["2", "3"]},
            ])
        self.assertEqual(raised.exception.index, 1)
        self.assertEqual(raised.exception.operation, "parse")

    def test_batch_rejects_unknown_operations_and_wrong_shapes(self) -> None:
        invalid = (
            [{"op": "nope", "args": []}],
            [{"op": "add", "args": ["1"]}],
            [{"op": "add", "args": ["1", "2"], "extra": True}],
            ["not-an-operation"],
        )
        for batch in invalid:
            with self.subTest(batch=batch):
                with self.assertRaises((K3BatchError, TypeError)):
                    evaluate_batch(batch)

    def test_batch_limit_is_bounded(self) -> None:
        with self.assertRaisesRegex(ValueError, "operation limit"):
            evaluate_batch([{"op": "unit", "args": [1]}] * 4097)


if __name__ == "__main__":
    unittest.main()
