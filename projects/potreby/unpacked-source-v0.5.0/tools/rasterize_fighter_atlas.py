from __future__ import annotations

import argparse
import hashlib
import json
import sys
import xml.etree.ElementTree as ET
from io import BytesIO
from pathlib import Path

import cairosvg
from PIL import Image

EXPECTED = [
    "ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
    "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty",
]


def render_idle_frame(svg_path: Path) -> Image.Image:
    try:
        root = ET.parse(svg_path).getroot()
    except (ET.ParseError, OSError) as exc:
        raise RuntimeError(f"cannot parse fighter SVG {svg_path}: {exc}") from exc

    frame = next(
        (node for node in root.iter()
         if node.tag.endswith("}g") and node.attrib.get("id") == "idle_0"),
        None,
    )
    if frame is None:
        raise RuntimeError(f"{svg_path} does not contain the required idle_0 frame")

    # Keep only the authored idle frame and definitions; clip the source atlas to one 64x64 cell.
    for child in list(root):
        if child.tag.endswith("}g") and child.attrib.get("id") and child is not frame:
            root.remove(child)
    root.set("width", "256")
    root.set("height", "256")
    root.set("viewBox", "0 0 64 64")
    source = ET.tostring(root, encoding="utf-8", xml_declaration=True)

    try:
        png = cairosvg.svg2png(bytestring=source, output_width=256, output_height=256)
    except Exception as exc:
        raise RuntimeError(f"cannot rasterize fighter SVG {svg_path}: {exc}") from exc
    return Image.open(BytesIO(png)).convert("RGBA")


def build_atlas(svg_dir: Path, roster_path: Path, output: Path) -> None:
    roster = json.loads(roster_path.read_text(encoding="utf-8"))
    fighters = roster.get("fighters")
    if not isinstance(fighters, list):
        raise RuntimeError("fighters.v1.json has no fighters array")

    fighter_ids = [fighter.get("id") for fighter in fighters]
    if fighter_ids != EXPECTED:
        raise RuntimeError(
            "active roster does not match the 15-slot sprite contract: "
            + ", ".join(str(item) for item in fighter_ids)
        )

    sheet = Image.new("RGBA", (1280, 864), (0, 0, 0, 0))
    digests: set[str] = set()
    for slot, fighter_id in enumerate(fighter_ids):
        svg_path = svg_dir / f"{fighter_id}.svg"
        if not svg_path.is_file():
            raise RuntimeError(f"missing full-body fighter artwork: {svg_path}")
        tile = render_idle_frame(svg_path)
        alpha = tile.getchannel("A")
        if alpha.getbbox() is None:
            raise RuntimeError(f"fighter artwork is fully transparent: {fighter_id}")
        digest = hashlib.sha256(tile.tobytes()).hexdigest()
        if digest in digests:
            raise RuntimeError(f"duplicate full-body artwork detected: {fighter_id}")
        digests.add(digest)

        column, row = slot % 5, slot // 5
        cell = Image.new("RGBA", (256, 288), (0, 0, 0, 0))
        cell.alpha_composite(tile, (0, 16))
        sheet.alpha_composite(cell, (column * 256, row * 288))

    output.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(output, format="PNG", optimize=True)
    print(f"POTREBY_FIGHTER_ATLAS:PASS fighters={len(fighter_ids)} unique={len(digests)} output={output}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Build the native Potreby fighter atlas from 15 authored SVG sprite sheets.")
    parser.add_argument("--svg-dir", type=Path, required=True)
    parser.add_argument("--roster", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        build_atlas(args.svg_dir, args.roster, args.output)
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"POTREBY_FIGHTER_ATLAS:FAIL {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
