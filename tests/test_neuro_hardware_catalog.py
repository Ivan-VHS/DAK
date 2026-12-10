import copy
import json
import unittest
from pathlib import Path

from tools.validate_neuro_hardware_catalog import CATALOG_PATH, validate_catalog


class NeuroHardwareCatalogTests(unittest.TestCase):
    def setUp(self):
        self.catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))

    def test_canonical_catalog_is_valid(self):
        self.assertEqual(validate_catalog(self.catalog), [])

    def test_duplicate_function_id_is_rejected(self):
        changed = copy.deepcopy(self.catalog)
        changed["functions"][1]["id"] = changed["functions"][0]["id"]
        self.assertIn(
            "function identifiers must be unique",
            validate_catalog(changed),
        )

    def test_privileged_or_electrical_effects_are_rejected(self):
        changed = copy.deepcopy(self.catalog)
        changed["effect_policy"]["clock_write"] = True
        changed["effect_policy"]["cross_rail_power_transfer"] = True
        errors = validate_catalog(changed)
        self.assertIn("effect clock_write must remain disabled", errors)
        self.assertIn("effect cross_rail_power_transfer must remain disabled", errors)

    def test_missing_native_binding_is_rejected_for_native_status(self):
        changed = copy.deepcopy(self.catalog)
        changed["functions"][0]["native"] = None
        self.assertTrue(
            any("native binding is required" in error for error in validate_catalog(changed))
        )


if __name__ == "__main__":
    unittest.main()
