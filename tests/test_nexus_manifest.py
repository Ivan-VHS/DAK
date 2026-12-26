"""Regression tests for the Mora Nexus federation manifest."""
from __future__ import annotations
import copy
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from validate_nexus import load_manifest, validate


class MoraNexusManifestTests(unittest.TestCase):
    def setUp(self) -> None:
        self.manifest = load_manifest()

    def test_repository_manifest_is_valid(self) -> None:
        self.assertEqual(validate(self.manifest), [])

    def test_duplicate_project_id_is_rejected(self) -> None:
        data = copy.deepcopy(self.manifest)
        data["projects"][1]["id"] = data["projects"][0]["id"]
        self.assertTrue(any("duplicate project id" in error for error in validate(data)))

    def test_unknown_connection_target_is_rejected(self) -> None:
        data = copy.deepcopy(self.manifest)
        data["connections"][0]["to"] = "missing-project"
        self.assertTrue(any("unknown project" in error for error in validate(data)))

    def test_duplicate_layout_cell_is_rejected(self) -> None:
        data = copy.deepcopy(self.manifest)
        data["projects"][1]["layout"] = copy.deepcopy(data["projects"][0]["layout"])
        self.assertTrue(any("duplicate graph layout cell" in error for error in validate(data)))

    def test_unknown_state_is_rejected(self) -> None:
        data = copy.deepcopy(self.manifest)
        data["connections"][0]["state"] = "live"
        self.assertTrue(any(".state is unsupported" in error for error in validate(data)))

    def test_duplicate_repository_is_rejected(self) -> None:
        data = copy.deepcopy(self.manifest)
        data["projects"][1]["repository"] = data["projects"][0]["repository"]
        self.assertTrue(any("duplicate repository entry" in error for error in validate(data)))


if __name__ == "__main__":
    unittest.main()
