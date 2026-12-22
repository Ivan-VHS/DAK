from __future__ import annotations

import json
import unittest
from pathlib import Path
from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
PROFILE = ROOT / "projects" / "potreby" / "data" / "hope-you-rise-adapter.v1.json"
SCHEMA = ROOT / "projects" / "potreby" / "schemas" / "hope-you-rise-adapter.v1.schema.json"


class PotrebyHopeYouRiseAdapterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.profile = json.loads(PROFILE.read_text(encoding="utf-8"))
        cls.schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_profile_matches_schema(self) -> None:
        self.assertEqual([], list(self.validator.iter_errors(self.profile)))

    def test_potreby_remains_offline_authority(self) -> None:
        self.assertTrue(self.profile["runtime"]["offline_only"])
        self.assertFalse(self.profile["runtime"]["network_required"])
        self.assertEqual("Potreby", self.profile["ownership"]["simulation_world"])
        self.assertEqual("Potreby", self.profile["ownership"]["combat_resolution"])
        self.assertEqual("HopeYouRise", self.profile["ownership"]["decision_policy"])

    def test_unimplemented_actions_are_downgraded(self) -> None:
        actions = self.profile["action_mapping"]
        self.assertEqual("world-left-only-no-invulnerability", actions["dodge_left"])
        self.assertEqual("disabled-in-current-adapter", actions["slide"])
        self.assertEqual("no-input-no-feint-state", actions["feint"])

    def test_nonhuman_callsigns_and_atlas_boundary(self) -> None:
        view = self.profile["presentation_mapping"]
        self.assertEqual(["AXIS-7", "LOOM-3"], view["public_fighter_ids"])
        self.assertEqual("semantic-mapping-only-atlases-not-built", view["asset_status"])
        self.assertIn("online-multiplayer", self.profile["explicitly_not_adopted"])


if __name__ == "__main__":
    unittest.main()
