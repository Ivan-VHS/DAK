from __future__ import annotations

import json
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SHELL_STYLES = (
    "desktop/styles.css",
    "desktop/shell-ux.css",
    "desktop/newsroom/newsroom.css",
    "ecosystem/mora/styles.css",
    "mobile-dak/styles.css",
    "mobile-dak/shell-ux.css",
    "mobile-dak/blackline.html",
    "ecosystem/desktop-demo/mora-home.html",
    "portal/assets/portal.css",
)
VIEWPORT_DOCUMENTS = (
    "desktop/index.html",
    "mobile-dak/index.html",
    "ecosystem/mora/index.html",
    "mobile-dak/blackline.html",
    "ecosystem/desktop-demo/mora-home.html",
)
FONT_SIZE = re.compile(
    r"(?:font-size\s*:\s*|font\s*:\s*"
    r"(?:(?:normal|italic|oblique|bold|bolder|lighter|\d{3,4})\s+)*)"
    r"(\d+(?:\.\d*)?|\.\d+)(px|rem)\b",
    re.IGNORECASE,
)


class ShellTypographyTests(unittest.TestCase):
    def test_shell_text_never_uses_sub_readable_fixed_sizes(self) -> None:
        for relative in SHELL_STYLES:
            source = (ROOT / relative).read_text(encoding="utf-8")
            with self.subTest(file=relative):
                self.assertNotIn("NaNrem", source)
                for match in FONT_SIZE.finditer(source):
                    value = float(match.group(1))
                    unit = match.group(2).lower()
                    pixels = value if unit == "px" else value * 16.0
                    self.assertGreaterEqual(
                        pixels,
                        12.0,
                        f"{relative} has a fixed text size below 12 CSS px: {match.group(0)}",
                    )

    def test_shell_styles_do_not_require_remote_google_fonts(self) -> None:
        for relative in SHELL_STYLES:
            source = (ROOT / relative).read_text(encoding="utf-8")
            with self.subTest(file=relative):
                self.assertNotIn("fonts.googleapis.com", source)

    def test_all_shell_entry_points_declare_device_viewport(self) -> None:
        for relative in VIEWPORT_DOCUMENTS:
            source = (ROOT / relative).read_text(encoding="utf-8")
            with self.subTest(file=relative):
                self.assertIn('name="viewport"', source)
                self.assertIn("width=device-width", source)

    def test_user_scale_cannot_shrink_shell_below_normal_size(self) -> None:
        desktop = (ROOT / "desktop/shell-ux.js").read_text(encoding="utf-8")
        mobile = (ROOT / "mobile-dak/shell-ux.js").read_text(encoding="utf-8")
        self.assertIn("Math.max(1,Math.min(1.6,state.zoom))", desktop)
        self.assertIn("Math.max(1,Math.min(1.6,state.fontScale))", mobile)
        self.assertIn("p.zoom<1||p.zoom>1.6", desktop)
        self.assertIn("Math.max(1,Math.min(1.6,state.fontScale))", mobile)
        self.assertIn('range.min="100";range.max="160";', mobile)
        self.assertIn("p.fontScale<1||p.fontScale>1.6", mobile)

    def test_native_qt_fonts_are_bounded_and_readable(self) -> None:
        main = (ROOT / "desktop-native/src/main.cpp").read_text(encoding="utf-8")
        panels = (ROOT / "desktop-native/src/native_hardware_panels.cpp").read_text(encoding="utf-8")
        apps = (ROOT / "desktop-native/src/native_apps.cpp").read_text(encoding="utf-8")
        self.assertIn("qMax(10.5, interfaceFont.pointSizeF())", main)
        self.assertIn("font.setPointSize(20)", panels)
        self.assertIn("button->setMinimumHeight(44)", panels)
        self.assertIn("clockFont.setPixelSize(64)", apps)
        self.assertIn("resultFont.setPixelSize(48)", apps)
        self.assertNotIn("setPointSize(85)", panels)
        self.assertNotIn("font-size:210px", apps)
        self.assertNotIn("font-size:130px", apps)
        host = (ROOT / "tools/desktop-host/src/main.cpp").read_text(encoding="utf-8")
        mora = (ROOT / "mora/native/main.cpp").read_text(encoding="utf-8")
        self.assertIn("font-size: 9pt", host)
        self.assertNotIn("font-size: 8pt", host)
        self.assertIn("pointSizeF() < 10.5", host)
        self.assertIn("pointSizeF() < 10.5", mora)
        self.assertNotIn("font-size: 8pt", host)

    def test_theme_has_one_canonical_shape_block(self) -> None:
        path = ROOT / "tools/desktop-host/data/theme.json"
        source = path.read_text(encoding="utf-8")
        theme = json.loads(source)
        self.assertEqual(source.count('"shape":'), 1)
        self.assertEqual(
            theme["shape"],
            {"windowRadius": 8, "cardRadius": 8, "controlRadius": 6, "tightRadius": 6},
        )


if __name__ == "__main__":
    unittest.main()
