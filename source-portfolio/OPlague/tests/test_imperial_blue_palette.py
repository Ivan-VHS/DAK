import json
import re
import unittest
from pathlib import Path

from ui_theme import contrast_ratio


ROOT = Path(__file__).resolve().parents[1]
COLORS = {
    "Imperial Blue": "#0A2463",
    "Strawberry Red": "#FB3640",
    "Charcoal": "#605F5E",
    "Cerulean": "#247BA0",
    "Alabaster Grey": "#E2E2E2",
}


class ImperialBluePaletteContractTests(unittest.TestCase):
    def test_machine_readable_palette_has_exact_five_colors(self):
        source = ROOT / "design-system" / "oplague-imperial-blue.v1.json"
        data = json.loads(source.read_text(encoding="utf-8"))
        actual = {entry["name"]: entry["hex"] for entry in data["palette"]}
        self.assertEqual(actual, COLORS)
        self.assertEqual(data["system"], "OPlague Imperial Blue")

    def test_semantic_text_pairs_meet_normal_text_contrast(self):
        self.assertGreaterEqual(contrast_ratio(COLORS["Imperial Blue"], COLORS["Alabaster Grey"]), 4.5)
        self.assertGreaterEqual(contrast_ratio(COLORS["Charcoal"], COLORS["Alabaster Grey"]), 4.5)
        self.assertLess(contrast_ratio(COLORS["Cerulean"], COLORS["Alabaster Grey"]), 4.5)
        self.assertLess(contrast_ratio(COLORS["Strawberry Red"], COLORS["Alabaster Grey"]), 4.5)

    def test_control_center_and_native_desktop_use_only_palette_hex_values(self):
        approved = set(COLORS.values())
        paths = (
            ROOT / "design-system" / "oplague-imperial-blue.v1.css",
            ROOT / "design-system" / "oplague-imperial-blue.v1.qss",
            ROOT / "apps" / "desktop" / "ui" / "app.slint",
        )
        for path in paths:
            source = path.read_text(encoding="utf-8")
            found = {value.upper() for value in re.findall(r"#[0-9A-Fa-f]{6}", source)}
            self.assertTrue(found, str(path))
            self.assertLessEqual(found, approved, f"{path}: {sorted(found - approved)}")


if __name__ == "__main__":
    unittest.main()
