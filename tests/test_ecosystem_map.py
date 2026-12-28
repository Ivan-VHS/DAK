from __future__ import annotations

import copy
import unittest
from pathlib import Path

from tools.validate_ecosystem_map import load_object, validate_data, validate_files

ROOT = Path(__file__).resolve().parents[1]


class EcosystemMapTests(unittest.TestCase):
    def test_repository_map_matches_federation_registry(self) -> None:
        errors = validate_files(ROOT)
        self.assertEqual(errors, [])

    def test_unknown_group_member_is_rejected(self) -> None:
        ecosystem = load_object(ROOT / "federation/ecosystem-map.v1.json")
        federation = load_object(ROOT / "federation/repositories.v4.json")
        broken = copy.deepcopy(ecosystem)
        broken["groups"][0]["members"].append("missing-project")

        errors = validate_data(broken, federation)
        self.assertTrue(any("unknown repository" in error for error in errors))

    def test_federation_path_mismatch_is_rejected(self) -> None:
        ecosystem = load_object(ROOT / "federation/ecosystem-map.v1.json")
        federation = load_object(ROOT / "federation/repositories.v4.json")
        broken = copy.deepcopy(ecosystem)
        pytyliki = next(item for item in broken["repositories"] if item["id"] == "pytyliki")
        pytyliki["federation_path"] = "source-portfolio/wrong-path"

        errors = validate_data(broken, federation)
        self.assertTrue(any("federation_path does not match" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
