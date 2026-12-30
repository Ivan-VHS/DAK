from __future__ import annotations

import json
import unittest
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

    def test_retired_fighters_are_absent_from_active_game_content(self) -> None:
        retired = {"ivan", "mora"}
        roster = json.loads((ROOT / "projects/potreby/data/fighters.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(13, roster["selectable_roster_count"])
        self.assertEqual(13, len(roster["fighters"]))
        self.assertFalse(retired.intersection(fighter["id"] for fighter in roster["fighters"]))

        for filename in ("fighter-art-index.v1.json", "fighter-sprite-index.v1.json"):
            data = json.loads((ROOT / "projects/potreby/data" / filename).read_text(encoding="utf-8"))
            self.assertFalse(
                retired.intersection(
                    fighter.get("id", fighter.get("fighter_id"))
                    for fighter in data["fighters"]
                )
            )

        self.assertFalse((ROOT / "projects/potreby/data/audio.v1.json").exists())
        self.assertFalse((ROOT / "projects/potreby/docs/ROSTER_AUDIO_V1.md").exists())
        self.assertTrue((ROOT / "projects/potreby/docs/ROSTER_V1.md").exists())

        asset_manifest = json.loads((ROOT / "projects/potreby/assets/assets.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(13, len(asset_manifest["roster_order"]))
        self.assertEqual(13, len(asset_manifest["sprites"]))
        self.assertFalse(retired.intersection(asset_manifest["roster_order"]))
        self.assertNotIn("voice_bank", asset_manifest)
        self.assertNotIn("voice_profiles", asset_manifest)

        fighter_data = json.loads((ROOT / "projects/potreby/data/fighters.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(13, len(fighter_data["fighters"]))
        for fighter in fighter_data["fighters"]:
            self.assertNotIn("voice_key", fighter)

        host_text = (ROOT / "projects/potreby/host/qt/hyr_main.cpp").read_text(encoding="utf-8")
        self.assertNotIn("QSoundEffect", host_text)
        self.assertNotIn("play_voice_transition", host_text)

        native_cmake = (ROOT / "projects/potreby/CMakeLists.txt").read_text(encoding="utf-8")
        package_cmake = (ROOT / "projects/potreby/cmake/package.cmake").read_text(encoding="utf-8")
        native_workflow = (ROOT / ".github/workflows/potreby-native.yml").read_text(encoding="utf-8")
        self.assertNotIn("Qt6::Multimedia", native_cmake)
        self.assertNotIn("AUDIO_PROFILE", package_cmake)
        self.assertNotIn("AUDIO_BANK", package_cmake)
        self.assertNotIn("qt6-multimedia-dev", native_workflow)

        for path in (
            ROOT / "apps/potreby/art/ivan-axis-7.svg",
            ROOT / "apps/potreby/art/mora-loom-3.svg",
            ROOT / "apps/potreby/art/lineup.v1.svg",
            ROOT / "apps/potreby/art/README.md",
            ROOT / "apps/potreby/data/roster.v1.json",
            ROOT / "apps/potreby/data/creature-identities.v1.json",
            ROOT / "apps/potreby/visual/nonhuman-art-direction.v1.md",
            ROOT / "schemas/potreby.creature-identities.v1.schema.json",
            ROOT / "projects/potreby/host/qt/potreby_art.qrc",
            ROOT / "projects/potreby/data/fighters/ivan",
            ROOT / "projects/potreby/data/fighters/mora",
        ):
            self.assertFalse(path.exists(), f"Retired fighter asset still exists: {path.relative_to(ROOT)}")

        manifest = json.loads((ROOT / "apps/potreby/manifest.v1.json").read_text(encoding="utf-8"))
        for key in ("roster", "fighters", "creature_identities", "vector_art_sources"):
            self.assertNotIn(key, manifest)

        for source in (
            ROOT / "projects/potreby/src/combat.c",
            ROOT / "projects/potreby/src/round_director.c",
            ROOT / "projects/potreby/src/hyr_engine.c",
            ROOT / "projects/potreby/host/qt/hyr_main.cpp",
            ROOT / "projects/potreby/policy/combat_policy.rpr",
            ROOT / "projects/potreby/policy/combat_policy_tests.rpr",
        ):
            text = source.read_text(encoding="utf-8").lower()
            for identifier in retired:
                self.assertNotIn(identifier, text, f"{identifier} still referenced in {source.relative_to(ROOT)}")
            self.assertNotIn("axis-7", text)
            self.assertNotIn("loom-3", text)

        hyr_engine = (ROOT / "projects/potreby/src/hyr_engine.c").read_text(encoding="utf-8")
        self.assertIn("UINT32_C(0x00000000)", hyr_engine)
        host = (ROOT / "projects/potreby/host/qt/hyr_main.cpp").read_text(encoding="utf-8")
        self.assertNotIn("QSvgRenderer", host)


if __name__ == "__main__":
    unittest.main()
