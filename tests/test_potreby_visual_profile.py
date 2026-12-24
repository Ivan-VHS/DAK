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
