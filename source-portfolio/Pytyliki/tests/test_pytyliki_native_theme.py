"""Regression tests for the native Pytyliki appearance adapter."""
from __future__ import annotations

import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "desktop"))

from native_theme import PALETTES, contrast_ratio, palette_contrast_issues, palette_for


class NativeThemeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        token_path = ROOT / "design-system" / "ivhs-color-system-v1.json"
        cls.tokens = json.loads(token_path.read_text(encoding="utf-8"))["semantic"]

    def test_native_palettes_match_the_canonical_semantic_tokens(self) -> None:
        token_names = {
            "page": "page",
            "surface": "surface",
            "raised": "surfaceRaised",
            "active": "surfaceActive",
            "text": "text",
            "secondary": "textSecondary",
            "muted": "textMuted",
            "border": "border",
            "accent": "accent",
            "hover": "accentHover",
            "focus": "focus",
            "selection": "selection",
            "warning": "warning",
        }
        for native_name, source_name in token_names.items():
            self.assertEqual(PALETTES["dark"][native_name], self.tokens["dark"][source_name])
            self.assertEqual(PALETTES["paper"][native_name], self.tokens["light"][source_name])

    def test_both_palettes_pass_accessible_contrast_checks(self) -> None:
        for palette in PALETTES.values():
            self.assertEqual(palette_contrast_issues(palette), [])
            self.assertGreaterEqual(
                contrast_ratio(palette["accent_ink"], palette["accent"]),
                4.5,
            )
            self.assertGreaterEqual(
                contrast_ratio(palette["selection_text"], palette["selection"]),
                4.5,
            )

    def test_palette_selection_is_normalized_and_rejects_unknown_modes(self) -> None:
        self.assertEqual(palette_for("DARK"), palette_for("dark"))
        self.assertEqual(palette_for("PAPER"), palette_for("paper"))
        with self.assertRaises(ValueError):
            palette_for("neon")

    def test_workbench_loads_preferences_before_applying_native_styles(self) -> None:
        source = (ROOT / "desktop" / "pytyliki_desktop.py").read_text(encoding="utf-8")
        self.assertIn("self._ui_preferences = _load_ui_preferences()", source)
        self.assertIn(
            'self._font_size = int(self._ui_preferences.get("font_size", 10))',
            source,
        )
        self.assertIn(
            'palette = palette_for(str(self._ui_preferences.get("theme", "dark")))',
            source,
        )
        self.assertIn('"*Text.background": palette["surface"]', source)
        self.assertIn('rowheight=44', source)


if __name__ == "__main__":
    unittest.main()
