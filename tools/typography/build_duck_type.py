#!/usr/bin/env python3
"""Build Duck's 30-family Cyrillic display type pack from OFL-licensed sources."""
from __future__ import annotations

import argparse
import json
import math
import re
import sys
from pathlib import Path
from typing import Callable, Iterable

from fontTools import subset
from fontTools.pens.basePen import BasePen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from fontTools.ttLib.tables._g_l_y_f import Glyph, GlyphCoordinates
from fontTools.ttLib.tables.ttProgram import Program

ROOT = Path(__file__).resolve().parents[2]
CATALOG = Path(__file__).with_name("catalog.v1.json")
DEFAULT_OUTPUT = ROOT / "build" / "duck-fonts"
SOURCES = {
    "lato-regular": "Lato-Regular.ttf",
    "lato-medium": "Lato-Medium.ttf",
    "lato-semibold": "Lato-Semibold.ttf",
    "lato-black": "Lato-Black.ttf",
    "lato-light": "Lato-Light.ttf",
    "lato-thin": "Lato-Thin.ttf",
    "lato-hairline": "Lato-Hairline.ttf",
    "lato-italic": "Lato-Italic.ttf",
    "noto-serif": "NotoSerif-Regular.ttf",
}
SOURCE_DIRS = (
    Path("/usr/share/fonts/truetype/lato"),
    Path("/usr/share/fonts/truetype/noto"),
)
REQUIRED_CYRILLIC = "АБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдежзийклмнопрстуфхцчшщъыьэюяЁёҐґІіЇїЄє"
UNICODE_RANGES = ((0x20, 0x7E), (0xA0, 0x24F), (0x400, 0x52F), (0x2000, 0x206F), (0x20A0, 0x20CF))


def find_source(name: str, source_dir: Path | None) -> Path:
    filename = SOURCES[name]
    candidates = ([source_dir / filename] if source_dir else [])
    candidates.extend(directory / filename for directory in SOURCE_DIRS)
    for path in candidates:
        if path.is_file():
            return path
    raise FileNotFoundError(
        f"Missing source font {filename}; install fonts-lato and fonts-noto-core "
        "or pass --source-dir with their font files."
    )


def requested_codepoints() -> set[int]:
    points: set[int] = set()
    for start, end in UNICODE_RANGES:
        points.update(range(start, end + 1))
    return points


def subset_source(source: Path) -> TTFont:
    font = TTFont(source)
    options = subset.Options()
    options.name_IDs = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 19, 20]
    options.name_legacy = True
    options.notdef_glyph = True
    options.notdef_outline = True
    options.recommended_glyphs = False
    options.layout_features = ["*", "kern", "liga", "clig", "calt"]
    subsetter = subset.Subsetter(options=options)
    subsetter.populate(unicodes=requested_codepoints())
    subsetter.subset(font)
    return font


class CoordinateWarpPen(BasePen):
    def __init__(self, out_pen: TTGlyphPen, warp: Callable[[float, float], tuple[float, float]]):
        super().__init__(None)
        self.out_pen = out_pen
        self.warp = warp

    def _moveTo(self, point):
        self.out_pen.moveTo(self.warp(*point))

    def _lineTo(self, point):
        self.out_pen.lineTo(self.warp(*point))

    def _curveToOne(self, p1, p2, p3):
        self.out_pen.curveTo(self.warp(*p1), self.warp(*p2), self.warp(*p3))

    def _qCurveToOne(self, p1, p2):
        self.out_pen.qCurveTo(self.warp(*p1), self.warp(*p2))

    def _closePath(self):
        self.out_pen.closePath()

    def _endPath(self):
        self.out_pen.endPath()


class FlattenPen(BasePen):
    """Flatten quadratic/cubic outlines for small Boolean stencil operations."""

    def __init__(self, glyph_set, steps: int = 8):
        super().__init__(glyph_set)
        self.steps = steps
        self.contours: list[list[tuple[float, float]]] = []
        self.current: list[tuple[float, float]] = []

    def _finish(self):
        if len(self.current) >= 3:
            self.contours.append(self.current)
        self.current = []

    def _moveTo(self, point):
        self._finish()
        self.current = [tuple(point)]

    def _lineTo(self, point):
        self.current.append(tuple(point))

    def _curveToOne(self, p1, p2, p3):
        p0 = self._getCurrentPoint()
        for step in range(1, self.steps + 1):
            t = step / self.steps
            mt = 1.0 - t
            x = mt**3 * p0[0] + 3 * mt**2 * t * p1[0] + 3 * mt * t**2 * p2[0] + t**3 * p3[0]
            y = mt**3 * p0[1] + 3 * mt**2 * t * p1[1] + 3 * mt * t**2 * p2[1] + t**3 * p3[1]
            self.current.append((x, y))

    def _qCurveToOne(self, p1, p2):
        p0 = self._getCurrentPoint()
        for step in range(1, self.steps + 1):
            t = step / self.steps
            mt = 1.0 - t
            x = mt**2 * p0[0] + 2 * mt * t * p1[0] + t**2 * p2[0]
            y = mt**2 * p0[1] + 2 * mt * t * p1[1] + t**2 * p2[1]
            self.current.append((x, y))

    def _closePath(self):
        self._finish()

    def _endPath(self):
        self._finish()


def _round_point(x: float, y: float) -> tuple[int, int]:
    return int(round(x)), int(round(y))


def _safe_polygon_geometry(contours):
    try:
        from shapely.geometry import Polygon
    except ImportError as exc:  # pragma: no cover
        raise RuntimeError("Stencil families need the python3-shapely build dependency") from exc

    shape = None
    for contour in contours:
        if len(contour) < 4:
            continue
        polygon = Polygon(contour)
        if not polygon.is_valid:
            polygon = polygon.buffer(0)
        if polygon.is_empty:
            continue
        shape = polygon if shape is None else shape.symmetric_difference(polygon)
    return shape


def stencil_glyph(recording, glyph_set, mode: str, units_per_em: int, warp):
    from shapely.geometry import box
    from shapely.geometry.polygon import orient

    flattened = FlattenPen(glyph_set, steps=8)
    recording.replay(flattened)
    shape = _safe_polygon_geometry(flattened.contours)
    if shape is None or shape.is_empty:
        return None

    min_x, min_y, max_x, max_y = shape.bounds
    if mode == "stencil":
        cut_width = max(18, units_per_em * 0.018)
        gap_x = (min_x + max_x) * 0.48
        cutters = [box(gap_x - cut_width / 2, min_y - 100, gap_x + cut_width / 2, max_y + 100)]
        gap_y = min_y + (max_y - min_y) * 0.62
        cutters.append(box(min_x - 100, gap_y - cut_width / 2, max_x + 100, gap_y + cut_width / 2))
    else:
        cut_height = max(18, units_per_em * 0.016)
        gap_y = min_y + (max_y - min_y) * 0.52
        cutters = [box(min_x - 100, gap_y - cut_height / 2, max_x + 100, gap_y + cut_height / 2)]

    for cutter in cutters:
        shape = shape.difference(cutter)
    pen = TTGlyphPen(None)
    polygons = list(shape.geoms) if hasattr(shape, "geoms") else [shape]
    for polygon in polygons:
        if polygon.is_empty or polygon.area < 2:
            continue
        polygon = orient(polygon, sign=1.0)
        rings = [polygon.exterior, *polygon.interiors]
        for ring in rings:
            coords = [_round_point(*warp(x, y)) for x, y in ring.coords[:-1]]
            clean = []
            for point in coords:
                if not clean or point != clean[-1]:
                    clean.append(point)
            if len(clean) < 3:
                continue
            pen.moveTo(clean[0])
            for point in clean[1:]:
                pen.lineTo(point)
            pen.closePath()
    return pen.glyph()


def transform_font(font: TTFont, style: dict) -> None:
    # Expand every composite before changing any component outline. Otherwise
    # a later accented glyph could inherit an already-warped base glyph.
    glyph_order = font.getGlyphOrder()
    for glyph_name in glyph_order:
        font["glyf"].glyphs[glyph_name].expand(font["glyf"])
    glyph_set = font.getGlyphSet()
    hmtx = font["hmtx"].metrics
    sx = float(style.get("x_scale", 1.0))
    sy = float(style.get("y_scale", 1.0))
    shear = float(style.get("shear", 0.0))
    wave = float(style.get("wave", 0.0))
    phase = float(style.get("phase", 0.0))
    snap = float(style.get("snap_grid", 0.0))
    spacing = int(style.get("letter_spacing", 0))
    mono = bool(style.get("mono", False))
    cut_mode = "stencil" if style.get("stencil") else "inline" if style.get("inline_cut") else ""
    units = int(font["head"].unitsPerEm)
    target_advance = max((metrics[0] for metrics in hmtx.values()), default=units) * sx + max(0, spacing)
    fixed_advance = int(round(target_advance)) if mono else 0

    for glyph_name in glyph_order:
        old_advance, old_lsb = hmtx[glyph_name]
        scaled_advance = int(round(old_advance * sx + spacing))
        new_advance = fixed_advance or max(1, scaled_advance)
        tx = (new_advance - old_advance * sx) / 2.0
        old_glyph = font["glyf"].glyphs[glyph_name]

        def warp(x: float, y: float) -> tuple[int, int]:
            new_x = sx * x + shear * (sy * y) + tx
            new_y = sy * y
            if wave:
                new_x += wave * math.sin(y / 155.0 + phase)
                new_y += wave * 0.42 * math.sin(x / 205.0 + phase)
            if snap:
                new_x = round(new_x / snap) * snap
                new_y = round(new_y / snap) * snap
            return _round_point(new_x, new_y)

        if cut_mode:
            recording = DecomposingRecordingPen(glyph_set)
            glyph_set[glyph_name].draw(recording)
            new_glyph = stencil_glyph(recording, glyph_set, cut_mode, units, warp)
            if new_glyph is None:
                pen = TTGlyphPen(None)
                recording.replay(CoordinateWarpPen(pen, warp))
                new_glyph = pen.glyph()
        else:
            coordinates, end_points, flags = old_glyph.getCoordinates(font["glyf"])
            new_glyph = Glyph()
            new_glyph.numberOfContours = len(end_points)
            new_glyph.coordinates = GlyphCoordinates([warp(x, y) for x, y in coordinates])
            new_glyph.endPtsOfContours = list(end_points)
            new_glyph.flags = list(flags)
            new_glyph.program = Program()
        font["glyf"].glyphs[glyph_name] = new_glyph
        lsb = int(round(old_lsb * sx + tx))
        hmtx[glyph_name] = (new_advance, lsb)

    os2 = font["OS/2"]
    os2.usWeightClass = max(100, min(1000, int(style.get("weight", 500))))
    os2.usWidthClass = max(1, min(9, int(style.get("width", 5))))
    os2.sxHeight = int(round(os2.sxHeight * sy)) if getattr(os2, "sxHeight", 0) else 0
    os2.sCapHeight = int(round(os2.sCapHeight * sy)) if getattr(os2, "sCapHeight", 0) else 0


def set_font_names(font: TTFont, family: str, source: str, style: dict) -> None:
    name = font["name"]
    weight = int(style.get("weight", 500))
    italic = source.endswith("italic") or abs(float(style.get("shear", 0.0))) >= 0.05
    subfamily = ("Bold Italic" if weight >= 700 else "Italic") if italic else ("Bold" if weight >= 700 else "Regular")
    ps_name = re.sub(r"[^A-Za-z0-9-]", "", family.replace(" ", "-"))
    records = {
        1: family, 2: subfamily, 4: family, 6: ps_name,
        16: family, 17: subfamily, 8: "Ivan-VHS",
        9: "Ivan-VHS Typography",
        10: f"{family}. {source} OFL-derived design for Duck.",
        11: "https://github.com/Ivan-VHS/DAK",
        13: "Licensed under the SIL Open Font License, Version 1.1.",
        14: "https://openfontlicense.org/open-font-license-official-text/",
    }
    for name_id, value in records.items():
        name.names = [record for record in name.names if record.nameID != name_id]
        name.setName(value, name_id, 3, 1, 0x409)
        name.setName(value, name_id, 1, 0, 0)
    os2 = font["OS/2"]
    os2.achVendID = "IVHS"
    os2.fsSelection &= ~(0x01 | 0x20 | 0x40)
    if italic:
        os2.fsSelection |= 0x01
    if weight >= 700:
        os2.fsSelection |= 0x20
    if not italic and weight < 700:
        os2.fsSelection |= 0x40
    font["head"].macStyle = (0x01 if weight >= 700 else 0) | (0x02 if italic else 0)
    if italic:
        font["post"].italicAngle = float(font["post"].italicAngle) - math.degrees(math.atan(float(style.get("shear", 0.0))))


def build_family(style: dict, output: Path, source_dir: Path | None) -> Path:
    source_path = find_source(style["source"], source_dir)
    font = subset_source(source_path)
    transform_font(font, style)
    set_font_names(font, style["family"], style["source"], style)
    output_path = output / f"{style['id']}.ttf"
    font.save(output_path)
    validate_font(output_path, style["family"])
    return output_path


def validate_font(path: Path, expected_family: str) -> None:
    font = TTFont(path, recalcBBoxes=True, recalcTimestamp=False)
    cmap = set().union(*(table.cmap for table in font["cmap"].tables if table.isUnicode()))
    required = set(map(ord, REQUIRED_CYRILLIC))
    missing = sorted(required - cmap)
    if missing:
        raise RuntimeError(f"{path.name} is missing Cyrillic codepoints: {missing[:12]}")
    family_names = {record.toUnicode() for record in font["name"].names if record.nameID in (1, 16)}
    if expected_family not in family_names:
        raise RuntimeError(f"{path.name} does not identify as {expected_family!r}")
    if path.stat().st_size < 8_000:
        raise RuntimeError(f"{path.name} is unexpectedly small ({path.stat().st_size} bytes)")
    font.close()


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT, help="directory for generated TTF files")
    parser.add_argument("--source-dir", type=Path, help="directory containing the source TTF files")
    parser.add_argument("--catalog", type=Path, default=CATALOG, help="font catalogue JSON")
    args = parser.parse_args(argv)

    catalog = json.loads(args.catalog.read_text(encoding="utf-8"))
    styles = catalog.get("families", [])
    if len(styles) != 30:
        raise SystemExit(f"Expected exactly 30 font definitions, found {len(styles)}")
    ids = [style.get("id") for style in styles]
    families = [style.get("family") for style in styles]
    if len(set(ids)) != len(ids) or len(set(families)) != len(families):
        raise SystemExit("Font IDs and family names must be unique")

    args.output.mkdir(parents=True, exist_ok=True)
    results = []
    for index, style in enumerate(styles, 1):
        path = build_family(style, args.output, args.source_dir)
        results.append({"id": style["id"], "family": style["family"], "file": path.name, "bytes": path.stat().st_size})
        print(f"[{index:02d}/30] {style['family']}: {path.stat().st_size:,} bytes")

    (args.output / "catalog.v1.json").write_text(
        json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )
    total = sum(item["bytes"] for item in results)
    print(f"Built {len(results)} Cyrillic-capable Duck font faces ({total:,} bytes).")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        print(f"duck-type: error: {error}", file=sys.stderr)
        raise SystemExit(1)
