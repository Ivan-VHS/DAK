from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "projects" / "potreby" / "unpacked-source-v0.5.0"


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class PotrebyHostReleaseContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.project = read_json(HOST / "project.json")
        cls.roster = read_json(HOST / "data" / "fighters.v1.json")
        cls.arenas = read_json(HOST / "data" / "arenas.v1.json")
        cls.cmake = (HOST / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.source = (HOST / "source" / "main.cpp").read_text(encoding="utf-8")
        cls.readme = (HOST / "README.md").read_text(encoding="utf-8")
        cls.module_project = read_json(ROOT / "projects" / "potreby" / "project.json")
        cls.game_manifest = read_json(ROOT / "projects" / "potreby" / "potreby.game.v1.json")

    def test_host_version_is_one_contract(self) -> None:
        cmake_version = re.search(r"project\(Potreby VERSION ([0-9]+\.[0-9]+\.[0-9]+)", self.cmake)
        source_version = re.search(r'#define POTREBY_VERSION "([0-9]+\.[0-9]+\.[0-9]+)"', self.source)
        window_version = re.search(r'XStoreName\(d,w,"Potreby ([0-9]+\.[0-9]+\.[0-9]+)', self.source)
        self.assertIsNotNone(cmake_version)
        self.assertIsNotNone(source_version)
        self.assertIsNotNone(window_version)
        assert cmake_version is not None and source_version is not None and window_version is not None
        expected = self.project["version"]
        self.assertEqual(cmake_version.group(1), expected)
        self.assertEqual(source_version.group(1), expected)
        self.assertEqual(window_version.group(1), expected)

    def test_dak_manifest_separates_native_host_from_two_fighter_core(self) -> None:
        self.assertEqual(self.module_project["product"], "DAK")
        self.assertEqual(self.module_project["roster"], ["ivan", "mora"])
        self.assertEqual(self.module_project["native_host"]["version"], self.project["version"])
        self.assertEqual(self.module_project["native_host"]["playable_fighters"], 30)
        self.assertEqual(self.game_manifest["gameplay"]["fighters"], [
            fighter["display_name_en"] for fighter in self.roster["fighters"]
        ])
        self.assertEqual(self.game_manifest["release_readiness"]["status"], "blocked")
        self.assertEqual(self.game_manifest["dak"]["app_manifest"], "os/app.manifest.v1.json")

    def test_all_thirty_stable_fighter_ids_are_represented(self) -> None:
        fighters = self.roster["fighters"]
        ids = [fighter["id"] for fighter in fighters]
        self.assertEqual(self.project["roster"], ids)
        self.assertEqual(len(ids), 30)
        self.assertEqual([fighter["fighter_id"] for fighter in fighters], list(range(1, 31)))
        self.assertEqual(len(set(ids)), 30)
        self.assertIn("std::array<Fighter,30> FIGHTERS", self.source)

    def test_nine_arenas_and_portrait_assets_are_present(self) -> None:
        arenas = self.arenas["arenas"]
        self.assertEqual(len(arenas), self.project["stage_count"])
        self.assertEqual(len({arena["id"] for arena in arenas}), 9)
        artwork = self.project["artwork"]
        self.assertTrue((HOST / artwork["portrait_atlas"]).is_file())
        self.assertTrue((HOST / artwork["portrait_index"]).is_file())
        self.assertEqual(artwork["portrait_count"], 14)

    def test_missing_full_body_art_is_not_claimed_as_shipped(self) -> None:
        artwork = self.project["artwork"]
        expected_atlases = artwork["full_body_atlases"]
        existing = [path for path in expected_atlases if (HOST / path).is_file()]
        self.assertEqual(existing, [])
        self.assertEqual(artwork["full_body_atlas_status"], "missing_from_repository")
        self.assertEqual(artwork["full_body_index_status"], "missing_from_repository")
        self.assertEqual(artwork["full_body_sprite_count"], 0)
        self.assertEqual(artwork["full_body_sprite_metadata_count"], 30)
        self.assertEqual(artwork["full_body_sprite_fallback"], "procedural")
        self.assertFalse(self.project["content_policy"]["final_sprite_assets_claimed"])

    def test_installed_asset_resolution_and_out_of_tree_build_are_contractual(self) -> None:
        self.assertIn('RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"', self.cmake)
        self.assertIn('directory/"../share/potreby/fighters"', self.source)
        self.assertIn('findFighterAsset("fighters_atlas.png")', self.source)
        self.assertIn('"--asset-audit"', self.source)
        self.assertIn("POTREBY_ENABLE_SANITIZERS", self.cmake)
        self.assertIn("cmake --install build/potreby", self.readme)

    def test_docs_state_real_release_limitations(self) -> None:
        self.assertIn("30 бойцами", self.readme)
        self.assertIn("Production release остаётся заблокирован", self.readme)
        self.assertIn("full-body", self.readme.lower())


if __name__ == "__main__":
    unittest.main()
