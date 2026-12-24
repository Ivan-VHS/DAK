from __future__ import annotations

import json
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]

class PotrebyVisualProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads((ROOT / "schemas/dak.potreby-visual-profile.v1.schema.json").read_text(encoding="utf-8"))
        cls.profile = json.loads((ROOT / "apps/potreby/visual/profile.v1.json").read_text(encoding="utf-8"))
        cls.roster = json.loads((ROOT / "apps/potreby/data/roster.v1.json").read_text(encoding="utf-8"))
        cls.creature_schema = json.loads((ROOT / "schemas/potreby.creature-identities.v1.schema.json").read_text(encoding="utf-8"))
        cls.creatures = json.loads((ROOT / "apps/potreby/data/creature-identities.v1.json").read_text(encoding="utf-8"))
        cls.expanded_standard = json.loads((ROOT / "projects/potreby/visual/standard.v2.json").read_text(encoding="utf-8"))
        cls.potreby_assets = json.loads((ROOT / "projects/potreby/assets/assets.v1.json").read_text(encoding="utf-8"))
        cls.validator = Draft202012Validator(cls.schema)
        cls.creature_validator = Draft202012Validator(cls.creature_schema)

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

    def test_roster_contains_only_ivan_and_mora(self) -> None:
        self.assertEqual(["ivan", "mora"], [fighter["id"] for fighter in self.roster["fighters"]])
        self.assertEqual(["AXIS-7", "LOOM-3"], [fighter["public_callsign"] for fighter in self.roster["fighters"]])
        self.assertTrue(all(fighter["asset_state"] == "vector-source-ready-atlas-not-built" for fighter in self.roster["fighters"]))
        self.assertFalse(self.roster["screenshot_policy"]["show_internal_roster_names"])

    def test_creature_profiles_are_distinct_and_fully_nonhuman(self) -> None:
        self.assertEqual([], list(self.creature_validator.iter_errors(self.creatures)))
        self.assertEqual(["ivan", "mora"], [fighter["id"] for fighter in self.creatures["fighters"]])
        for fighter in self.creatures["fighters"]:
            self.assertEqual("none", fighter["face"])
            self.assertEqual("none", fighter["head"])
            self.assertEqual("none", fighter["limbs"])
            self.assertEqual("none", fighter["torso"])
            self.assertFalse(fighter["photographic_texture"])
            self.assertFalse(fighter["real_person_likeness"])
            self.assertFalse(fighter["human_anatomy"])

    def test_profile_requires_nonhuman_visual_guards(self) -> None:
        self.assertEqual([], list(self.validator.iter_errors(self.profile)))
        invalid = json.loads(json.dumps(self.profile))
        invalid["nonhuman_visual_guards"]["no_head"] = False
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_vector_art_sources_are_standalone_geometry_not_photographs(self) -> None:
        for filename in ("ivan-axis-7.svg", "mora-loom-3.svg"):
            path = ROOT / "apps/potreby/art" / filename
            root = ET.parse(path).getroot()
            self.assertTrue(root.tag.endswith("svg"))
            self.assertFalse(any(element.tag.endswith("image") for element in root.iter()))
            self.assertFalse(any(element.tag.endswith("script") for element in root.iter()))
            self.assertFalse(any("href" in element.attrib or "{http://www.w3.org/1999/xlink}href" in element.attrib for element in root.iter()))
            visible_source = path.read_text(encoding="utf-8")
            self.assertNotIn("Ivan", visible_source)
            self.assertNotIn("Mora", visible_source)

    def test_expanded_registry_contains_all_one_hundred_release_blocking_rules(self) -> None:
        registry = self.expanded_standard
        self.assertEqual("potreby.visual-rule-registry.v2", registry["schema"])
        self.assertEqual(2, registry["version"])
        self.assertEqual(100, registry["total_rules"])
        rules = registry["rules"]
        self.assertEqual(list(range(1, 101)), [rule["id"] for rule in rules])
        for rule in rules:
            self.assertTrue(rule["release_blocking"])
            self.assertTrue(rule["source_rule"].strip())
            self.assertGreaterEqual(len(rule["implementation"]), 80)
            self.assertGreaterEqual(len(rule["acceptance"]), 2)
            self.assertIn("automated_contract", rule["verification"])
            self.assertIn("rendered_visual_review", rule["verification"])
        for rule_id in ("2", "20", "29", "52", "61"):
            self.assertIn(rule_id, registry["human_specific_overrides"])

    def test_expanded_contract_matches_active_potreby_asset_profile(self) -> None:
        invariants = self.expanded_standard["global_invariants"]
        self.assertEqual({"width": 320, "height": 180}, invariants["logical_canvas"])
        self.assertEqual(3, invariants["integer_scale"])
        self.assertEqual({"width": 960, "height": 540}, invariants["output_canvas"])
        self.assertEqual(60, invariants["logic_fps"])
        self.assertEqual("feet_center", invariants["pivot"])
        self.assertEqual(self.profile["logical_canvas"], invariants["logical_canvas"])
        self.assertEqual(self.profile["integer_scale"], invariants["integer_scale"])
        self.assertEqual(self.profile["fighter"]["pivot"], invariants["pivot"])
        self.assertEqual(self.potreby_assets["grid"]["pivot"], invariants["pivot"])
        self.assertEqual(invariants["atlas_padding_px"]["min"], self.potreby_assets["grid"]["atlas_padding_min_px"])
        self.assertEqual(invariants["atlas_padding_px"]["max"], self.potreby_assets["grid"]["atlas_padding_max_px"])
        self.assertEqual(invariants["palette_colors"]["min"], self.potreby_assets["grid"]["palette_colors_min"])
        self.assertEqual(invariants["palette_colors"]["max"], self.potreby_assets["grid"]["palette_colors_max"])

    def test_lineup_preview_uses_public_callsigns_only(self) -> None:
        lineup = (ROOT / "apps/potreby/art/lineup.v1.svg").read_text(encoding="utf-8")
        self.assertIn("AXIS-7", lineup)
        self.assertIn("LOOM-3", lineup)
        self.assertNotIn(">Ivan<", lineup)
        self.assertNotIn(">Mora<", lineup)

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
