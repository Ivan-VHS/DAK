from __future__ import annotations

import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects/potreby"
NATIVE = PROJECT / "unpacked-source-v0.5.0"
SVG_DIR = PROJECT / "assets/fighters"
SCRIPT = ROOT / "tools/potreby/rasterize_fighter_atlas.py"
PLAYABLE = ["ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
            "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty"]


class PotrebyNativeFullbodyArtTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.roster = json.loads((NATIVE / "data/fighters.v1.json").read_text(encoding="utf-8"))
        cls.source = (NATIVE / "source/main.cpp").read_text(encoding="utf-8")
        cls.cmake = (NATIVE / "CMakeLists.txt").read_text(encoding="utf-8")
        cls.package = (PROJECT / "cmake/package.cmake").read_text(encoding="utf-8")
        cls.index = json.loads((NATIVE / "assets/fighters/fighter-fullbody-index.v1.json").read_text(encoding="utf-8"))

        cls.temp = tempfile.TemporaryDirectory(prefix="potreby-fighter-art-")
        cls.atlas = Path(cls.temp.name) / "fighter-sprite-atlas-1.png"
        result = subprocess.run(
            [sys.executable, str(SCRIPT), "--svg-dir", str(SVG_DIR),
             "--roster", str(NATIVE / "data/fighters.v1.json"), "--output", str(cls.atlas)],
            capture_output=True, text=True, check=False,
        )
        if result.returncode != 0:
            raise RuntimeError(f"fighter atlas generation failed: {result.stdout}\n{result.stderr}")

    @classmethod
    def tearDownClass(cls) -> None:
        cls.temp.cleanup()

    def test_exact_fifteen_unique_playable_ids(self) -> None:
        self.assertEqual([fighter["id"] for fighter in self.roster["fighters"]], PLAYABLE)
        self.assertEqual(self.index["schema"], "potreby.native-fullbody-atlas.v1")
        self.assertTrue(self.index["atlas"]["selectable"])
        self.assertEqual([x["fighter_id"] for x in self.index["atlas"]["fighters"]], PLAYABLE)
        self.assertEqual([x["slot"] for x in self.index["atlas"]["fighters"]], list(range(15)))
        self.assertEqual(self.index["roster_policy"]["selectable_fighter_count"], 15)

    def test_every_fighter_cell_is_transparent_and_visually_unique(self) -> None:
        self.assertTrue(self.atlas.is_file())
        with Image.open(self.atlas) as opened:
            self.assertEqual(opened.size, (1280, 864))
            sheet = opened.convert("RGBA")
        hashes: set[str] = set()
        for slot in range(15):
            with self.subTest(fighter=PLAYABLE[slot]):
                x, y = (slot % 5) * 256, (slot // 5) * 288
                tile = sheet.crop((x, y, x + 256, y + 288))
                alpha = tile.getchannel("A")
                self.assertEqual(alpha.getextrema(), (0, 255))
                bounds = alpha.getbbox()
                self.assertIsNotNone(bounds)
                self.assertGreater(bounds[3] - bounds[1], 100)
                self.assertGreater(sum(1 for value in alpha.getdata() if value), 4000)
                digest = hashlib.sha256(tile.tobytes()).hexdigest()
                self.assertNotIn(digest, hashes)
                hashes.add(digest)
        self.assertEqual(len(hashes), 15)

    def test_native_renderer_never_falls_back_to_geometric_figures(self) -> None:
        renderer = self.source.split("void drawFighterArt(", 1)[1].split("\n void drawFight()", 1)[0]
        self.assertIn("XPutImage", renderer)
        self.assertIn("XSetClipMask", renderer)
        self.assertNotIn("const Fighter&f=FIGHTERS[idx]", renderer)
        self.assertIn("Missing or invalid full-body fighter atlas", self.source)
        self.assertIn('std::string(argv[1])=="--asset-audit"', self.source)
        self.assertIn("idx>=PLAYABLE_FIGHTER_COUNT", renderer)

    def test_build_and_package_generate_the_native_atlas_from_svg_assets(self) -> None:
        for text in (self.cmake, self.package):
            self.assertIn("rasterize_fighter_atlas.py", text)
            self.assertIn("fighter-sprite-atlas-1.png", text)
        self.assertIn("potreby_fighter_art", self.cmake)


if __name__ == "__main__":
    unittest.main()
