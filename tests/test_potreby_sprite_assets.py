from __future__ import annotations

import hashlib
import json
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects" / "potreby"
ROSTER = json.loads((PROJECT / "data/fighters.v1.json").read_text(encoding="utf-8"))
ASSETS = json.loads((PROJECT / "assets/assets.v1.json").read_text(encoding="utf-8"))

EXPECTED_IDS = [
    "ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
    "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty",
]
CLIPS = {
    "idle": list(range(0, 8)),
    "walk": list(range(8, 16)),
    "punch": list(range(16, 28)),
    "kick": list(range(28, 40)),
    "guard": list(range(40, 48)),
    "hit": list(range(48, 56)),
    "special": list(range(56, 64)),
}


class PotrebySpriteAssetTests(unittest.TestCase):
    def test_fifteen_atlases_expand_fourfold_and_are_individual(self) -> None:
        sprites = ASSETS["sprites"]
        self.assertEqual(len(sprites), 15)
        self.assertEqual([item["fighter_id"] for item in sprites], EXPECTED_IDS)
        self.assertEqual(ASSETS["animation_contract"]["total_frames"], 960)
        self.assertEqual(ASSETS["animation_contract"]["multiplier"], 4)
        hashes: set[str] = set()
        style_profiles: set[tuple[str, ...]] = set()

        for sprite in sprites:
            with self.subTest(fighter=sprite["fighter_id"]):
                atlas_path = PROJECT / "assets" / sprite["atlas"]
                self.assertTrue(atlas_path.is_file(), atlas_path)
                raw = atlas_path.read_bytes()
                self.assertGreater(len(raw), 1000)
                hashes.add(hashlib.sha256(raw).hexdigest())
                root = ET.fromstring(raw)
                self.assertEqual(root.tag, "{http://www.w3.org/2000/svg}svg")
                self.assertEqual(root.attrib.get("viewBox"), "0 0 512 512")
                self.assertEqual(sprite["status"], "ready")
                self.assertEqual(sprite["frame"], {
                    "width_px": 64, "height_px": 64, "columns": 8, "rows": 8,
                    "frame_count": 64, "pivot_x_px": 32, "pivot_y_px": 57,
                })
                frame_groups = [node for node in root.iter() if node.tag.endswith("}g") and node.attrib.get("id")]
                element_ids = {node.attrib["id"] for node in frame_groups}
                self.assertEqual(len(frame_groups), 64)
                frame_signatures = {
                    "".join(ET.tostring(child, encoding="unicode") for child in list(node))
                    for node in frame_groups
                }
                self.assertEqual(len(frame_signatures), 64)
                all_frames = []
                for clip, expected_frames in CLIPS.items():
                    clip_data = sprite["animations"][clip]
                    self.assertEqual(clip_data["frames"], expected_frames)
                    self.assertEqual(len(clip_data["ticks"]), len(expected_frames))
                    self.assertTrue(all(1 <= ticks <= 30 for ticks in clip_data["ticks"]))
                    all_frames.extend(clip_data["frames"])
                    for frame in range(len(expected_frames)):
                        self.assertIn(f"{clip}_{frame}", element_ids)
                self.assertEqual(sorted(all_frames), list(range(64)))
                colors = set()
                for node in root.iter():
                    for attr in ("fill", "stroke"):
                        value = node.attrib.get(attr, "")
                        if value.startswith("#"):
                            colors.add(value.upper())
                self.assertLessEqual(len(colors), 24)
                style_profiles.add(tuple(sprite["animation_style"][key] for key in
                    ("punch","kick","guard","locomotion","hit_reaction","special")))
        self.assertEqual(len(hashes), 15)
        self.assertEqual(len(style_profiles), 15)

    def test_roster_keys_and_asset_keys_match_exactly(self) -> None:
        roster_keys = {fighter["sprite_key"] for fighter in ROSTER["fighters"]}
        asset_keys = {sprite["key"] for sprite in ASSETS["sprites"]}
        self.assertEqual(roster_keys, asset_keys)
        self.assertEqual(len(roster_keys), 15)

    def test_every_fighter_has_seven_clips_and_unique_style(self) -> None:
        self.assertEqual(len(ASSETS["sprites"]), 15)
        for sprite in ASSETS["sprites"]:
            self.assertEqual(set(sprite["animations"]), set(CLIPS))
            self.assertEqual(sprite["expanded"]["multiplier"], 4)

    def test_release_package_includes_the_full_fighter_atlas_directory(self) -> None:
        package_script = (PROJECT / "cmake" / "package.cmake").read_text(encoding="utf-8")
        cmake_script = (PROJECT / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("POTREBY_ROOT", package_script)
        self.assertIn("assets/fighters/", package_script)
        self.assertIn('file(COPY "${ASSET_MANIFEST}" DESTINATION "${STAGING_DIR}/assets")', package_script)
        self.assertIn("install(DIRECTORY assets/fighters/", cmake_script)
        self.assertIn("install(FILES assets/assets.v1.json", cmake_script)

    def test_art_keeps_collision_geometry_outside_svg(self) -> None:
        for sprite in ASSETS["sprites"]:
            source = (PROJECT / "assets" / sprite["atlas"]).read_text(encoding="utf-8")
            self.assertNotIn("hitbox", source.lower())
            self.assertNotIn("hurtbox", source.lower())


if __name__ == "__main__":
    unittest.main()
