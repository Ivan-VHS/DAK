from __future__ import annotations

import unittest

from kaskad_k3.workbench import WorkbenchInputError, calculate


class WorkbenchWorkflowTests(unittest.TestCase):
    def test_add_workflow_returns_stable_result_and_exact_details(self):
        result = calculate("1k1", "999", "add")
        self.assertEqual(result["schema"], "kaskad.workbench-result.v1")
        self.assertTrue(result["ok"])
        self.assertEqual(result["summary"], "1k1 + 999 = 2k")
        self.assertIn("Result integer:2000", result["details"])
        self.assertIn("Round-trip: True", result["details"])

    def test_compare_uses_the_same_request_contract(self):
        result = calculate("1k", "999", "compare")
        self.assertEqual(result["operation"], "compare")
        self.assertEqual(result["summary"], "1k > 999")
        self.assertIn("Comparison: 1k > 999", result["details"])

    def test_invalid_input_has_stable_error_code(self):
        with self.assertRaises(WorkbenchInputError) as raised:
            calculate("not-k3", "1", "add")
        self.assertEqual(raised.exception.code, "K3-WB-E004")

    def test_oversized_and_unsupported_requests_are_rejected_before_calculation(self):
        with self.assertRaises(WorkbenchInputError) as oversized:
            calculate("1" * 121, "1", "add")
        self.assertEqual(oversized.exception.code, "K3-WB-E002")
        with self.assertRaises(WorkbenchInputError) as operation:
            calculate("1", "1", "divide")
        self.assertEqual(operation.exception.code, "K3-WB-E003")


if __name__ == "__main__":
    unittest.main()
