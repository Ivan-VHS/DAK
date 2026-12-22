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
    "idle": (0, 1, 2, 3),
    "punch": (4, 5, 6, 7),
    "kick": (8, 9, 10, 11),
    "guard": (12, 13, 14, 15),
}


class PotrebySpriteAssetTests(unittest.TestCase):
    def test_fifteen_atlases_exist_and_are_individual(self) -> None:
        sprites = ASSETS["sprites"]
        self.assertEqual(len(sprites), 15)
        self.assertEqual([item["fighter_id"] for item in sprites], EXPECTED_IDS)
        hashes: set[str] = set()
        style_profiles: set[tuple[str, str, str]] = set()

        for sprite in sprites:
            with self.subTest(fighter=sprite["fighter_id"]):
                atlas_path = PROJECT / "assets" / sprite["atlas"]
                self.assertTrue(atlas_path.is_file(), atlas_path)
                raw = atlas_path.read_bytes()
                self.assertGreater(len(raw), 1000)
                hashes.add(hashlib.sha256(raw).hexdigest())
                root = ET.fromstring(raw)
                self.assertEqual(root.tag, "{http://www.w3.org/2000/svg}svg")
                self.assertEqual(root.attrib.get("viewBox"), "0 0 256 256")
                self.assertEqual(sprite["status"], "ready")
                self.assertEqual(sprite["frame"], {
                    "width_px": 64, "height_px": 64, "columns": 4, "rows": 4,
                    "frame_count": 16, "pivot_x_px": 32, "pivot_y_px": 57,
                })

                element_ids = {node.attrib["id"] for node in root.iter() if "id" in node.attrib}
                for clip, expected_frames in CLIPS.items():
                    clip_data = sprite["animations"][clip]
                    self.assertEqual(tuple(clip_data["frames"]), expected_frames)
                    self.assertEqual(len(clip_data["ticks"]), 4)
                    self.assertTrue(all(1 <= ticks <= 30 for ticks in clip_data["ticks"]))
                    for frame in range(4):
                        self.assertIn(f"{clip}_{frame}", element_ids)

                colors = set()
                for node in root.iter():
                    for attr in ("fill", "stroke"):
                        value = node.attrib.get(attr, "")
                        if value.startswith("#"):
                            colors.add(value.upper())
                self.assertLessEqual(len(colors), 24)
                style_profiles.add((
                    sprite["animation_style"]["punch"],
                    sprite["animation_style"]["kick"],
                    sprite["animation_style"]["guard"],
                ))

        self.assertEqual(len(hashes), 15)
        self.assertEqual(len(style_profiles), 15)

    def test_roster_keys_and_asset_keys_match_exactly(self) -> None:
        roster_keys = {fighter["sprite_key"] for fighter in ROSTER["fighters"]}
        asset_keys = {sprite["key"] for sprite in ASSETS["sprites"]}
        self.assertEqual(roster_keys, asset_keys)
        self.assertEqual(len(roster_keys), 15)

    def test_art_keeps_collision_geometry_outside_svg(self) -> None:
        for sprite in ASSETS["sprites"]:
            path = PROJECT / "assets" / sprite["atlas"]
            source = path.read_text(encoding="utf-8")
            self.assertNotIn("hitbox", source.lower())
            self.assertNotIn("hurtbox", source.lower())


if __name__ == "__main__":
    unittest.main()
