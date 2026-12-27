from __future__ import annotations

import importlib.util
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("_oplague_root_ui_theme", ROOT / "ui_theme.py")
ui_theme = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(ui_theme)

PALETTES = ui_theme.PALETTES
MINIMUM_INTERACTIVE_TARGET_PX = ui_theme.MINIMUM_INTERACTIVE_TARGET_PX
VISUAL_SPACING_SCALE_PX = ui_theme.VISUAL_SPACING_SCALE_PX
_save_preferred_theme = ui_theme._save_preferred_theme
contrast_ratio = ui_theme.contrast_ratio
load_preferred_theme = ui_theme.load_preferred_theme
palette_contrast_issues = ui_theme.palette_contrast_issues
palette_for = ui_theme.palette_for
spacing_px = ui_theme.spacing_px


class OPlagueThemeTests(unittest.TestCase):
    def test_supported_modes_are_dark_and_light_with_legacy_dak_alias(self):
        self.assertEqual(set(PALETTES), {"dark", "light", "dak"})
        self.assertEqual(PALETTES["dak"]["brand"], PALETTES["dark"]["brand"])
        self.assertEqual(PALETTES["dak"]["surface"], PALETTES["dark"]["surface"])
        self.assertEqual(palette_for("dak"), palette_for("dark"))
        self.assertEqual(palette_for("amber"), palette_for("dark"))

    def test_dark_palette_uses_the_2027_matte_signal_system(self):
        palette = palette_for("dark")
        self.assertEqual(palette["bg"], "#050505")
        self.assertEqual(palette["surface"], "#141414")
        self.assertEqual(palette["elevated"], "#1F1F1F")
        self.assertEqual(palette["fg"], "#FFFFFF")
        self.assertEqual(palette["secondary"], "#E4E4E4")
        self.assertEqual(palette["muted"], "#B8B8B8")
        self.assertEqual(palette["brand"], "#FFD600")
        self.assertEqual(palette["brand_hover"], "#FFE66E")
        self.assertEqual(palette["border"], "#3A3A3A")
        self.assertEqual(palette["selection"], "#514400")
        self.assertEqual(palette["mode"], "dark")

    def test_light_palette_uses_warm_paper_and_contrast_safe_ochre(self):
        palette = palette_for("light")
        self.assertEqual(palette["bg"], "#F6F5F2")
        self.assertEqual(palette["surface"], "#FFFFFF")
        self.assertEqual(palette["elevated"], "#EEEDE9")
        self.assertEqual(palette["fg"], "#080808")
        self.assertEqual(palette["brand"], "#D6A900")
        self.assertEqual(palette["mode"], "light")
        self.assertGreaterEqual(contrast_ratio(palette["on_brand"], palette["brand"]), 4.5)

    def test_all_palettes_pass_text_focus_and_status_contrast_checks(self):
        for name, palette in PALETTES.items():
            with self.subTest(palette=name):
                self.assertEqual(palette_contrast_issues(palette), [])
                self.assertGreaterEqual(contrast_ratio(palette["focus"], palette["bg"]), 3.0)
                self.assertGreaterEqual(contrast_ratio(palette["muted"], palette["bg"]), 4.5)
                self.assertGreaterEqual(contrast_ratio(palette["on_brand"], palette["brand"]), 4.5)
                self.assertGreaterEqual(
                    contrast_ratio(palette["on_brand_secondary"], palette["brand_secondary"]), 4.5
                )

    def test_semantic_status_hues_are_muted_and_separate_from_brand(self):
        palette = palette_for("dark")
        self.assertEqual(palette["success"], "#8EAA82")
        self.assertEqual(palette["warning"], "#E3C36A")
        self.assertEqual(palette["error"], "#D1847B")
        self.assertEqual(palette["info"], "#9CB6C7")
        self.assertNotEqual(palette["success"], palette["brand"])
        self.assertNotEqual(palette["error"], palette["brand"])

    def test_legacy_names_normalize_to_the_supported_modes(self):
        self.assertEqual(palette_for("DAK"), palette_for("dark"))
        self.assertEqual(palette_for("amber"), palette_for("dark"))
        self.assertEqual(palette_for("night"), palette_for("dark"))
        self.assertEqual(palette_for("dawn"), palette_for("light"))
        self.assertEqual(palette_for("sunset"), palette_for("light"))
        self.assertEqual(palette_for("system", system_dark=True), palette_for("dark"))
        self.assertEqual(palette_for("system", system_dark=False), palette_for("light"))
        with self.assertRaisesRegex(ValueError, "MORA Light or MORA Dark"):
            palette_for("neon")

    def test_preferred_theme_is_read_from_environment_before_saved_settings(self):
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "ui-settings.json"
            target.write_text(json.dumps({"version": 1, "mode": "light"}), encoding="utf-8")
            with patch.object(ui_theme, "_settings_path", return_value=target):
                with patch.dict(os.environ, {"MORA_THEME_MODE": "dark", "OPLAGUE_UI_THEME": ""}):
                    self.assertEqual(load_preferred_theme(), "dark")
                with patch.dict(os.environ, {"MORA_THEME_MODE": "", "OPLAGUE_UI_THEME": "light"}):
                    self.assertEqual(load_preferred_theme(), "light")
                with patch.dict(os.environ, {"MORA_THEME_MODE": "", "OPLAGUE_UI_THEME": ""}):
                    self.assertEqual(load_preferred_theme(), "light")

    def test_saved_theme_names_are_migrated_without_forcing_light_to_dark(self):
        expected = {
            "system": "dark",
            "light": "light",
            "dark": "dark",
            "amber": "dark",
            "dak": "dark",
        }
        for legacy, canonical in expected.items():
            with self.subTest(legacy=legacy), tempfile.TemporaryDirectory() as folder:
                target = Path(folder) / "ui-settings.json"
                with patch.object(ui_theme, "_settings_path", return_value=target):
                    with patch.object(ui_theme, "_system_dark", return_value=True):
                        _save_preferred_theme(legacy)
                    stored = json.loads(target.read_text(encoding="utf-8"))
                self.assertEqual(stored["mode"], canonical)

    def test_atomic_theme_write_preserves_previous_settings_on_replace_failure(self):
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "ui-settings.json"
            original = json.dumps({"version": 1, "mode": "light"}) + chr(10)
            target.write_text(original, encoding="utf-8")
            with patch.object(ui_theme, "_settings_path", return_value=target):
                with patch.object(ui_theme.os, "replace", side_effect=OSError("simulated replace failure")):
                    _save_preferred_theme("dark")
            self.assertEqual(target.read_text(encoding="utf-8"), original)
            self.assertEqual(sorted(item.name for item in Path(folder).iterdir()), ["ui-settings.json"])

    def test_theme_saver_rejects_unknown_mode(self):
        with self.assertRaisesRegex(ValueError, "system"):
            _save_preferred_theme("neon")

    def test_spacing_and_hit_targets_follow_the_shared_contract(self):
        self.assertEqual(MINIMUM_INTERACTIVE_TARGET_PX, 44)
        self.assertEqual(VISUAL_SPACING_SCALE_PX, (4, 8, 12, 16, 24, 32, 48))
        self.assertEqual(spacing_px(3), 16)
        self.assertEqual(spacing_px(99), 48)
        with self.assertRaises(ValueError):
            spacing_px(-1)

    def test_native_backdrop_uses_a_portable_opaque_fallback(self):
        self.assertEqual(ui_theme.native_backdrop_policy("win32"), "mica")
        self.assertEqual(ui_theme.native_backdrop_policy("linux"), "opaque")
        self.assertEqual(ui_theme.native_backdrop_policy("darwin"), "opaque")

    def test_native_slint_window_inherits_and_switches_mora_appearance(self):
        slint = (ROOT / "ui" / "app.slint").read_text(encoding="utf-8")
        rust = (ROOT / "apps" / "desktop" / "src" / "main.rs").read_text(encoding="utf-8")
        self.assertIn("in-out property <bool> dark-mode: true;", slint)
        self.assertIn('label: root.dark-mode ? "MORA Dark" : "MORA Light";', slint)
        self.assertIn("accessible-role: button;", slint)
        self.assertIn('window.set_dark_mode(appearance != "light");', rust)
        self.assertIn('std::env::var("MORA_THEME_MODE")', rust)
        self.assertIn("min-width: 960px;", slint)
        action_button = slint.split("component ActionButton", 1)[1].split("component StatCard", 1)[0]
        self.assertIn("height: 44px;", action_button)
        self.assertIn("font-size: 16px;", action_button)

    def test_primary_tk_workbench_inherits_mora_mode_and_exposes_toggle(self):
        source = (ROOT / "oplage_app.py").read_text(encoding="utf-8")
        self.assertIn('os.environ.get("MORA_THEME_MODE", "dark")', source)
        self.assertIn('text=f"MORA {self._theme_mode.title()}"', source)
        self.assertIn("def toggle_visual_theme(self)", source)
        self.assertNotIn('apply_ui_theme(self, "dak")', source)


if __name__ == "__main__":
    unittest.main()
