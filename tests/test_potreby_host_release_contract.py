from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects" / "potreby"
HOST = PROJECT / "unpacked-source-v0.5.0"


def load(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class PotrebyUnifiedReleaseContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.project = load(PROJECT / "project.json")
        cls.native_project = load(HOST / "project.json")
        cls.roster = load(PROJECT / "data/fighters.v1.json")
        cls.arsenal = load(PROJECT / "data/arsenal.v1.json")
        cls.game = load(PROJECT / "potreby.game.v1.json")
        cls.native_source = (HOST / "source/main.cpp").read_text(encoding="utf-8")
        cls.native_cmake = (HOST / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.root_cmake = (PROJECT / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.qt_host = (PROJECT / "host/qt/hyr_main.cpp").read_text(encoding="utf-8")
        cls.browser = (ROOT / "apps/potreby/preview/playable-arena.html").read_text(encoding="utf-8")
        cls.mora = (ROOT / "ecosystem/mora/app.js").read_text(encoding="utf-8")
        cls.mora_catalog = load(ROOT / "mora/apps.json")
        cls.manifest = load(PROJECT / "os/app.manifest.v1.json")

    def test_single_product_has_a_clear_fifteen_plus_fifteen_roster_boundary(self) -> None:
        self.assertEqual(len(self.roster["fighters"]), 15)
        self.assertEqual([item["id"] for item in self.roster["fighters"]], self.project["playable_roster"])
        self.assertEqual(self.project["selectable_fighter_count"], 15)
        self.assertEqual(self.project["reserve_fighter_count"], 15)
        self.assertEqual(len(self.native_project["playable_roster"]), 15)
        self.assertEqual(len(self.native_project["reserve_archive"]), 15)
        self.assertIn("std::array<Fighter,30> FIGHTERS", self.native_source)
        self.assertIn("PLAYABLE_FIGHTER_COUNT=15", self.native_source)
        self.assertIn("index=(index+delta+PLAYABLE_FIGHTER_COUNT)%PLAYABLE_FIGHTER_COUNT;", self.native_source)

    def test_forty_techniques_are_inherited_by_the_full_primary_roster(self) -> None:
        self.assertEqual(len(self.arsenal["techniques"]), 40)
        for fighter in self.roster["fighters"]:
            techniques = fighter["technique_inheritance"]["techniques"]
            self.assertEqual(len(techniques), 40)
            self.assertEqual(len({item["technique_id"] for item in techniques}), 40)

    def test_browser_host_has_assets_and_is_reachable_from_mora(self) -> None:
        atlas_dir = PROJECT / "assets/fighters"
        atlases = sorted(atlas_dir.glob("*.svg"))
        self.assertEqual(len(atlases), 15)
        self.assertIn("playable-arena.html", self.game["runtimes"]["browser"]["entrypoint"])
        self.assertIn("embedded: true", self.mora)
        self.assertIn('embeddedPageMarkup("potreby-game")', self.mora)
        app = next(item for item in self.mora_catalog["built_in_apps"] if item["id"] == "potreby")
        self.assertEqual(app["browser_entrypoint"], "apps/potreby/preview/playable-arena.html")
        self.assertEqual(app["execution_surface"], "embedded-game")

    def test_nine_browser_arenas_and_twenty_two_native_arenas_are_distinguished(self) -> None:
        base = load(PROJECT / "data/arenas.v1.json")
        self.assertEqual(len(base["arenas"]), 9)
        self.assertEqual(self.project["stage_count"], 22)
        self.assertEqual(self.native_project["stage_count"], 22)
        self.assertIn("ARENAS.size()!=22", self.native_source)
        self.assertTrue((PROJECT / "data/final-ray-zone.v1.json").is_file())
        self.assertTrue((PROJECT / "data/arena-campaign.v1.json").is_file())

    def test_release_versions_and_native_package_contract(self) -> None:
        self.assertIn('project(Potreby VERSION 0.7.0', self.native_cmake)
        self.assertIn('#define POTREBY_VERSION "0.7.0"', self.native_source)
        self.assertIn("install(TARGETS potreby", self.native_cmake)
        self.assertFalse(self.native_project["content_policy"]["audio_modules"])

    def test_audio_modules_are_absent(self) -> None:
        self.assertNotIn("AudioContext", self.browser)
        self.assertNotIn("sound-button", self.browser)
        self.assertNotIn("QSoundEffect", self.qt_host)
        self.assertNotIn("Qt6::Multimedia", self.root_cmake)
        self.assertNotIn("AUDIO_PROFILE", self.root_cmake)
        self.assertNotIn("audio.events", json.dumps(self.manifest))
        self.assertFalse((PROJECT / "data/audio.v1.json").exists())

    def test_online_and_cross_host_claims_remain_honest(self) -> None:
        self.assertFalse(self.game["content_policy"]["online_pvp"])
        self.assertFalse(self.game["runtimes"]["reaper_c17"]["authoritative_for_browser_or_native"])
        self.assertEqual(self.game["release_readiness"]["status"], "blocked")


if __name__ == "__main__":
    unittest.main()
