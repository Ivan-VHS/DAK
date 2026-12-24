from __future__ import annotations

import io
import json
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

import cairosvg
from PIL import Image
from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
SVG_NS = "{http://www.w3.org/2000/svg}"


def local_name(element: ET.Element) -> str:
    return element.tag.rsplit("}", 1)[-1]


def element_by_id(root: ET.Element, element_id: str) -> ET.Element:
    for element in root.iter():
        if element.attrib.get("id") == element_id:
            return element
    raise AssertionError(f"Missing SVG element id: {element_id}")


def serialized(element: ET.Element) -> bytes:
    return ET.tostring(element, encoding="utf-8")


class PotrebyVisualProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads((ROOT / "schemas/dak.potreby-visual-profile.v1.schema.json").read_text(encoding="utf-8"))
        cls.profile = json.loads((ROOT / "apps/potreby/visual/profile.v1.json").read_text(encoding="utf-8"))
        cls.roster = json.loads((ROOT / "apps/potreby/data/roster.v1.json").read_text(encoding="utf-8"))
        cls.creature_schema = json.loads((ROOT / "schemas/potreby.creature-identities.v1.schema.json").read_text(encoding="utf-8"))
        cls.creatures = json.loads((ROOT / "apps/potreby/data/creature-identities.v1.json").read_text(encoding="utf-8"))
        cls.validator = Draft202012Validator(cls.schema)
        cls.creature_validator = Draft202012Validator(cls.creature_schema)
        cls.art_dir = ROOT / "apps/potreby/art"

    def test_visual_profile_matches_schema(self) -> None:
        self.assertEqual([], list(self.validator.iter_errors(self.profile)))

    def test_profile_rejects_bilinear_filter(self) -> None:
        invalid = json.loads(json.dumps(self.profile))
        invalid["rendering"]["filter"] = "bilinear"
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_profile_rejects_vfx_occlusion_over_three_frames(self) -> None:
        invalid = json.loads(json.dumps(self.profile))
        invalid["vfx"]["max_fighter_occlusion_frames"] = 4
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_roster_contains_only_ivan_and_mora(self) -> None:
        self.assertEqual(["ivan", "mora"], [fighter["id"] for fighter in self.roster["fighters"]])
        self.assertEqual(["AXIS-7", "LOOM-3"], [fighter["public_callsign"] for fighter in self.roster["fighters"]])
        self.assertTrue(all(fighter["asset_state"] == "vector-source-ready-atlas-not-built" for fighter in self.roster["fighters"]))
        self.assertFalse(self.roster["screenshot_policy"]["show_internal_roster_names"])

    def test_creature_profiles_are_distinct_and_fully_nonhuman(self) -> None:
        self.assertEqual([], list(self.creature_validator.iter_errors(self.creatures)))
        self.assertEqual(["ivan", "mora"], [fighter["id"] for fighter in self.creatures["fighters"]])
        for fighter in self.creatures["fighters"]:
            self.assertEqual("none", fighter["face"])
            self.assertEqual("none", fighter["head"])
            self.assertEqual("none", fighter["limbs"])
            self.assertEqual("none", fighter["torso"])
            self.assertFalse(fighter["photographic_texture"])
            self.assertFalse(fighter["real_person_likeness"])
            self.assertFalse(fighter["human_anatomy"])

    def test_profile_requires_nonhuman_visual_guards(self) -> None:
        self.assertEqual([], list(self.validator.iter_errors(self.profile)))
        invalid = json.loads(json.dumps(self.profile))
        invalid["nonhuman_visual_guards"]["no_head"] = False
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_svg_sources_are_safe_and_accessible(self) -> None:
        forbidden_tags = {"image", "script", "foreignObject", "filter", "animate", "animateTransform"}
        for filename in ("ivan-axis-7.svg", "mora-loom-3.svg", "lineup.v1.svg"):
            path = self.art_dir / filename
            root = ET.parse(path).getroot()
            self.assertEqual("svg", local_name(root))
            self.assertTrue(root.attrib.get("viewBox"))
            self.assertIsNotNone(root.find(f"{SVG_NS}title"))
            self.assertIsNotNone(root.find(f"{SVG_NS}desc"))

            ids = [element.attrib["id"] for element in root.iter() if "id" in element.attrib]
            self.assertEqual(len(ids), len(set(ids)), f"Duplicate SVG id in {filename}")

            for element in root.iter():
                self.assertNotIn(local_name(element), forbidden_tags, f"Forbidden SVG element in {filename}")
                self.assertNotIn("href", element.attrib, f"External or embedded reference in {filename}")
                self.assertNotIn("{http://www.w3.org/1999/xlink}href", element.attrib)

            source = path.read_text(encoding="utf-8")
            self.assertNotRegex(source, r"(?i)(feTurbulence|displacementMap|rgb.?split|glitch)")
            self.assertNotIn("Ivan", source)
            self.assertNotIn("Mora", source)

            palette = set()
            for element in root.iter():
                for role in ("fill", "stroke"):
                    value = element.attrib.get(role, "")
                    if re.fullmatch(r"#[0-9A-Fa-f]{6}", value):
                        palette.add(value.lower())
            if filename != "lineup.v1.svg":
                self.assertLessEqual(len(palette), 24, f"Palette budget exceeded in {filename}")

    def test_axis_and_loom_keep_the_declared_nonhuman_shape_modules(self) -> None:
        axis = ET.parse(self.art_dir / "ivan-axis-7.svg").getroot()
        loom = ET.parse(self.art_dir / "mora-loom-3.svg").getroot()
        axis_group = element_by_id(axis, "axis-7-plates")
        loom_group = element_by_id(loom, "loom-3-prisms")
        axis_modules = [item for item in axis_group if item.attrib.get("id", "").startswith("axis-7-plate-")]
        loom_modules = [item for item in loom_group if item.attrib.get("id", "").startswith("loom-3-prism-")]
        self.assertEqual(5, len(axis_modules))
        self.assertEqual(3, len(loom_modules))

    def test_fighter_source_art_renders_with_transparent_atlas_padding(self) -> None:
        scale = int(self.profile["integer_scale"])
        padding = int(self.profile["fighter"]["atlas_padding_px"]) * scale
        for filename in ("ivan-axis-7.svg", "mora-loom-3.svg"):
            with self.subTest(filename=filename):
                path = self.art_dir / filename
                root = ET.parse(path).getroot()
                _, _, view_width, view_height = (float(value) for value in root.attrib["viewBox"].split())
                png = cairosvg.svg2png(url=str(path), scale=scale)
                image = Image.open(io.BytesIO(png)).convert("RGBA")
                self.assertEqual((int(view_width * scale), int(view_height * scale)), image.size)

                alpha_bounds = image.getchannel("A").getbbox()
                self.assertIsNotNone(alpha_bounds, f"{filename} rendered empty")
                left, top, right, bottom = alpha_bounds
                self.assertGreaterEqual(left, padding, f"{filename} violates left atlas padding")
                self.assertGreaterEqual(top, padding, f"{filename} violates top atlas padding")
                self.assertGreaterEqual(image.width - right, padding, f"{filename} violates right atlas padding")
                self.assertGreaterEqual(image.height - bottom, padding, f"{filename} violates bottom atlas padding")
                alpha_min, alpha_max = image.getchannel("A").getextrema()
                self.assertEqual(0, alpha_min, f"{filename} must retain a transparent background")
                self.assertEqual(255, alpha_max, f"{filename} has no fully opaque shape pixels")

    def test_lineup_reuses_the_authoritative_fighter_geometry(self) -> None:
        axis = ET.parse(self.art_dir / "ivan-axis-7.svg").getroot()
        loom = ET.parse(self.art_dir / "mora-loom-3.svg").getroot()
        lineup = ET.parse(self.art_dir / "lineup.v1.svg").getroot()
        self.assertEqual(
            serialized(element_by_id(axis, "axis-7-artwork")),
            serialized(element_by_id(lineup, "axis-7-artwork")),
        )
        self.assertEqual(
            serialized(element_by_id(loom, "loom-3-artwork")),
            serialized(element_by_id(lineup, "loom-3-artwork")),
        )
        public_text = [element.text.strip() for element in lineup.iter() if local_name(element) == "text" and element.text]
        self.assertEqual(["AXIS-7", "LOOM-3"], public_text)

    def test_lineup_preview_renders_at_the_declared_3x_scale(self) -> None:
        path = self.art_dir / "lineup.v1.svg"
        root = ET.parse(path).getroot()
        _, _, view_width, view_height = (float(value) for value in root.attrib["viewBox"].split())
        image = Image.open(io.BytesIO(cairosvg.svg2png(url=str(path), scale=int(self.profile["integer_scale"]))))
        self.assertEqual((int(view_width * 3), int(view_height * 3)), image.size)
        self.assertIsNotNone(image.getbbox())

    def test_source_standard_preserves_all_one_hundred_rules(self) -> None:
        standard = (ROOT / "apps/potreby/visual/standard.v1.ru.md").read_text(encoding="utf-8")
        numbers = []
        for line in standard.splitlines():
            stripped = line.lstrip()
            if stripped[:1].isdigit() and ". " in stripped:
                candidate = stripped.split(". ", 1)[0]
                if candidate.isdigit():
                    numbers.append(int(candidate))
        self.assertEqual(list(range(1, 101)), numbers)


    def test_native_host_embeds_and_renders_approved_fighter_art(self) -> None:
        qrc_path = ROOT / "projects/potreby/host/qt/potreby_art.qrc"
        qrc_root = ET.parse(qrc_path).getroot()
        files = {
            element.attrib.get("alias"): (qrc_path.parent / (element.text or "").strip()).resolve()
            for element in qrc_root.iter()
            if local_name(element) == "file"
        }
        self.assertEqual({"ivan-axis-7.svg", "mora-loom-3.svg"}, set(files))
        self.assertTrue(all(path.is_file() for path in files.values()))

        cmake = (ROOT / "projects/potreby/CMakeLists.txt").read_text(encoding="utf-8")
        host = (ROOT / "projects/potreby/host/qt/hyr_main.cpp").read_text(encoding="utf-8")
        hyr_engine = (ROOT / "projects/potreby/src/hyr_engine.c").read_text(encoding="utf-8")
        native_workflow = (ROOT / ".github/workflows/potreby-native.yml").read_text(encoding="utf-8")

        self.assertIn("COMPONENTS Widgets Multimedia Svg REQUIRED", cmake)
        self.assertIn("host/qt/potreby_art.qrc", cmake)
        self.assertIn("Qt6::Svg", cmake)
        self.assertIn("QSvgRenderer", host)
        self.assertIn("draw_gameplay_art(painter, origin_x, origin_y, scale)", host)
        self.assertIn("game.art_draw_count() == 2", host)
        self.assertIn('QStringLiteral(":/potreby/art/ivan-axis-7.svg")', host)
        self.assertIn('QStringLiteral(":/potreby/art/mora-loom-3.svg")', host)
        self.assertIn('return QStringLiteral("AXIS-7")', host)
        self.assertIn('return QStringLiteral("LOOM-3")', host)
        self.assertIn('UINT32_C(0x00000000)', hyr_engine)
        self.assertIn("qt6-svg-dev", native_workflow)
        self.assertIn("constexpr size_t approved_fighter_count = 2U", host)
        self.assertIn("index < approved_fighter_count", host)
        self.assertIn("FIGHTER SELECT  ·  2 APPROVED FIGHTERS", host)
        self.assertIn("approved_axis->id, \"ivan\"", host)
        self.assertIn("approved_loom->id, \"mora\"", host)


if __name__ == "__main__":
    unittest.main()
