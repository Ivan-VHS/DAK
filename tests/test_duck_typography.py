from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TYPOGRAPHY = ROOT / "tools" / "typography"
CATALOG_PATH = TYPOGRAPHY / "catalog.v1.json"
OUTPUT = ROOT / "build" / "duck-fonts"
REQUIRED_CYRILLIC = "АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдежзийклмнопрстуфхцчшщъыьэюяЁёҐґІіЇїЄє"


class DuckTypographyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
        cls.families = cls.catalog["families"]

    def test_catalog_has_thirty_unique_families(self) -> None:
        self.assertEqual(len(self.families), 30)
        self.assertEqual(len({item["id"] for item in self.families}), 30)
        self.assertEqual(len({item["family"] for item in self.families}), 30)

    def test_catalog_declares_required_cyrillic_coverage(self) -> None:
        self.assertIn("U+0400-U+052F", self.catalog["unicode_ranges"])
        self.assertIn("Ukrainian Cyrillic", self.catalog["coverage"])
        self.assertIn("Russian Cyrillic", self.catalog["coverage"])

    def test_design_parameters_are_bounded(self) -> None:
        for item in self.families:
            with self.subTest(family=item["family"]):
                self.assertGreaterEqual(item["x_scale"], 0.5)
                self.assertLessEqual(item["x_scale"], 1.5)
                self.assertGreaterEqual(item["y_scale"], 0.5)
                self.assertLessEqual(item["y_scale"], 1.5)
                self.assertGreaterEqual(item["weight"], 100)
                self.assertLessEqual(item["weight"], 1000)
                self.assertGreaterEqual(item["width"], 1)
                self.assertLessEqual(item["width"], 9)
                self.assertTrue(item["description"])

    def test_live_build_uses_existing_package_list_and_hook(self) -> None:
        script = (ROOT / "tools" / "build-live-image.sh").read_text(encoding="utf-8")
        self.assertIn("packaging/live-build/dak.list.chroot", script)
        self.assertIn("packaging/live-build/0500-install-dak.hook.chroot", script)
        self.assertIn("usr/share/dak/source", script)
        self.assertNotIn("duckos.list.chroot", script)
        self.assertNotIn("0500-install-duckos.hook.chroot", script)

    def test_mora_selector_lists_all_catalogue_families(self) -> None:
        script = (ROOT / "desktop" / "duck-typography.js").read_text(encoding="utf-8")
        for item in self.families:
            with self.subTest(style=item["id"]):
                self.assertIn(f'"{item["id"]}"', script)
                self.assertIn(item["family"], script)

    def test_generated_fonts_have_required_cyrillic_coverage(self) -> None:
        if not OUTPUT.is_dir():
            self.skipTest("font files are generated during the Duck image build")
        try:
            from fontTools.ttLib import TTFont
        except ImportError:
            self.skipTest("fontTools is not installed on this test host")
        for item in self.families:
            path = OUTPUT / f'{item["id"]}.ttf'
            with self.subTest(style=item["id"]):
                self.assertTrue(path.is_file())
                self.assertGreater(path.stat().st_size, 8_000)
                font = TTFont(path, recalcBBoxes=True, recalcTimestamp=False)
                cmap = set().union(*(table.cmap for table in font["cmap"].tables if table.isUnicode()))
                missing = [char for char in REQUIRED_CYRILLIC if ord(char) not in cmap]
                self.assertEqual(missing, [])
                names = {
                    record.toUnicode() for record in font["name"].names
                    if record.nameID in (1, 16)
                }
                self.assertIn(item["family"], names)
                font.close()


if __name__ == "__main__":
    unittest.main()