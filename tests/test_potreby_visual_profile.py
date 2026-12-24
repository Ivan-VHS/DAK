from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]


class PotrebyVisualProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(
            (ROOT / "schemas/dak.potreby-visual-profile.v1.schema.json").read_text(encoding="utf-8")
        )
        cls.profile = json.loads(
            (ROOT / "apps/potreby/visual/profile.v1.json").read_text(encoding="utf-8")
        )
        cls.roster = json.loads(
            (ROOT / "apps/potreby/data/roster.v1.json").read_text(encoding="utf-8")
        )
        cls.manifest = json.loads(
            (ROOT / "apps/potreby/manifest.v1.json").read_text(encoding="utf-8")
        )
        cls.validator = Draft202012Validator(cls.schema)

    def test_visual_profile_matches_schema(self) -> None:
        self.assertEqual([], list(self.validator.iter_errors(self.profile)))

    def test_profile_rejects_bilinear_filter(self) -> None:
        invalid = json.loads(json.dumps(self.profile))
        invalid["rendering"]["filter"] = "bilinear"
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_profile_rejects_vfx_occlusion_over_three_frames(self) -> None:
        invalid = json.loads(json.dumps(self.profile))
        invalid["vfx"]["max_fighter_occlusion_frames"] = 4
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_roster_keeps_only_canonical_fighter_records(self) -> None:
        self.assertEqual(["ivan", "mora"], [fighter["id"] for fighter in self.roster["fighters"]])
        self.assertEqual([1, 2], [fighter["fighter_id"] for fighter in self.roster["fighters"]])
        self.assertTrue(
            all(fighter["asset_state"] == "production-art-pending" for fighter in self.roster["fighters"])
        )
        for fighter in self.roster["fighters"]:
            self.assertNotIn("public_callsign", fighter)
            self.assertNotIn("sprite_svg", fighter)

    def test_manifest_has_no_orphaned_art_bindings(self) -> None:
        self.assertEqual(self.manifest["fighters"], [fighter["id"] for fighter in self.roster["fighters"]])
        self.assertNotIn("vector_art_sources", self.manifest)
        self.assertEqual(self.manifest["asset_pipeline_status"], "production-fighter-art-pending")

    def test_art_registry_is_empty_until_production_assets_are_approved(self) -> None:
        self.assertFalse((ROOT / "apps/potreby/art").exists())
        self.assertIsNone(self.roster["fighters"][0]["sprite_atlas"])
        self.assertIsNone(self.roster["fighters"][1]["sprite_atlas"])

    def test_source_standard_preserves_all_one_hundred_rules(self) -> None:
        standard = (ROOT / "apps/potreby/visual/standard.v1.ru.md").read_text(encoding="utf-8")
        numbers = []
        for line in standard.splitlines():
            stripped = line.lstrip()
            if stripped[:1].isdigit() and ". " in stripped:
                candidate = stripped.split(". ", 1)[0]
                if candidate.isdigit():
                    numbers.append(int(candidate))
        self.assertEqual(list(range(1, 101)), numbers)


if __name__ == "__main__":
    unittest.main()
