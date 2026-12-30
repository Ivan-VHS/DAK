import unittest

from tools.validate_workbench_capabilities import load_catalog


class WorkbenchCapabilityTests(unittest.TestCase):
    def test_catalogue_contains_ninety_six_stable_capabilities(self):
        catalog = load_catalog()
        ids = [item["id"] for item in catalog["capabilities"]]
        self.assertEqual(len(ids), 96)
        self.assertEqual(len(ids), len(set(ids)))

    def test_old_product_labels_are_not_active_catalogue_entries(self):
        catalog = load_catalog()
        ids = {item["id"] for item in catalog["capabilities"]}
        names = {item["name"] for item in catalog["capabilities"]}
        self.assertNotIn("hex-diff", ids)
        self.assertNotIn("ToolNG", names)
        self.assertNotIn("Kloz", names)

    def test_file_comparison_is_embedded_in_workbench(self):
        catalog = load_catalog()
        item = next(x for x in catalog["capabilities"] if x["id"] == "file-content-comparison")
        self.assertEqual(item["suite"], "file-integrity")
        self.assertEqual(item["owner"], "Ivan-VHS/Pytyliki")
        self.assertEqual(item["maturity"], "partial")
        self.assertTrue(item["enabled"])

    def test_host_memory_and_swap_telemetry_are_mapped_to_memory_insights(self):
        catalog = load_catalog()
        for capability_id in ("memory-pressure-summary", "swap-pressure-monitor"):
            item = next(x for x in catalog["capabilities"] if x["id"] == capability_id)
            self.assertEqual(item["suite"], "memory-insights")
            self.assertEqual(item["owner"], "Ivan-VHS/Pytyliki")
            self.assertEqual(item["maturity"], "partial")
            self.assertIn("tools/memory_insights.py", item["evidence"])

    def test_empty_file_review_is_source_backed(self):
        catalog = load_catalog()
        item = next(x for x in catalog["capabilities"] if x["id"] == "empty-file-review")
        self.assertEqual(item["maturity"], "partial")
        self.assertTrue(item["enabled"])
        self.assertIn("tests/test_file_integrity.c", item["evidence"])

    def test_file_format_and_text_marker_inspection_are_available(self):
        catalog = load_catalog()
        for capability_id in ("file-format-inspector", "line-ending-review", "encoding-marker-review"):
            item = next(x for x in catalog["capabilities"] if x["id"] == capability_id)
            self.assertEqual(item["maturity"], "partial")
            self.assertTrue(item["enabled"])
            self.assertIn("src/file_integrity.c", item["evidence"])

    def test_supplemental_inspection_and_archive_capabilities_remain_disabled(self):
        catalog = load_catalog()
        nested = [
            sub
            for parent in catalog["capabilities"]
            for sub in parent.get("subcapabilities", [])
        ]
        self.assertEqual(catalog["summary"]["additional_subcapabilities"], 4)
        self.assertEqual(len(nested), 4)
        self.assertTrue(all(not item["enabled"] for item in nested))
        self.assertTrue(all(item["maturity"] == "planned" for item in nested))

    def test_unimplemented_capabilities_are_not_executable(self):
        catalog = load_catalog()
        for item in catalog["capabilities"]:
            if item["maturity"] == "planned":
                self.assertFalse(item["enabled"])
                self.assertEqual(item["implementation_status"], "not_implemented")


if __name__ == "__main__":
    unittest.main()
