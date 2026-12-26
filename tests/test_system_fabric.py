"""Regression tests for the Mora System Fabric contract."""

import copy
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.validate_system_fabric import MANIFEST, validate_fabric


class SystemFabricValidationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.document = json.loads(MANIFEST.read_text(encoding="utf-8"))

    def test_repository_manifest_is_valid(self):
        summary = validate_fabric(self.document, ROOT)
        self.assertEqual(summary["spine_nodes"], 6)
        self.assertEqual(summary["edges"], 5)
        self.assertGreaterEqual(summary["workbenches"], 4)

    def test_duplicate_spine_node_is_rejected(self):
        document = copy.deepcopy(self.document)
        document["spine"][1]["id"] = document["spine"][0]["id"]
        with self.assertRaisesRegex(ValueError, "duplicate spine id"):
            validate_fabric(document, ROOT)

    def test_unknown_edge_endpoint_is_rejected(self):
        document = copy.deepcopy(self.document)
        document["edges"][0]["to"] = "not-a-stage"
        with self.assertRaisesRegex(ValueError, "unknown or identical endpoint"):
            validate_fabric(document, ROOT)

    def test_path_traversal_is_rejected(self):
        document = copy.deepcopy(self.document)
        document["spine"][0]["path"] = "../README.md"
        with self.assertRaisesRegex(ValueError, "unsafe path segment"):
            validate_fabric(document, ROOT)

    def test_native_session_claim_cannot_be_inferred(self):
        document = copy.deepcopy(self.document)
        document["runtime_posture"] = "native-session"
        with self.assertRaisesRegex(ValueError, "must not overstate"):
            validate_fabric(document, ROOT)


if __name__ == "__main__":
    unittest.main()
