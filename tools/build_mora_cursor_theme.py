#!/usr/bin/env python3
"""Build the DAK Alive animated Xcursor theme from its editable SVG sprite."""
from __future__ import annotations

import argparse
import copy
import json
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any

SVG_NS = "http://www.w3.org/2000/svg"
ET.register_namespace("", SVG_NS)

ANIMATION_TRANSFORMS = {
    "breathe": ["scale(0.96 0.96) translate(0.67 0.67)", "scale(1 1)", "scale(1.04 1.04) translate(-0.62 -0.62)", "scale(1 1)"],
    "rise": ["translate(0 1.1)", "translate(0 0)", "translate(0 -1.1)", "translate(0 0)"],
    "pulse": ["scale(0.96 0.96) translate(0.67 0.67)", "scale(1 1)", "scale(1.05 1.05) translate(-0.76 -0.76)", "scale(1 1)"],
    "rock": ["rotate(-3 16 16)", "rotate(-1 16 16)", "rotate(3 16 16)", "rotate(1 16 16)"],
    "orbit": ["rotate(0 16 16)", "rotate(90 16 16)", "rotate(180 16 16)", "rotate(270 16 16)"],
    "sway": ["rotate(-2 16 16)", "rotate(0 16 16)", "rotate(2 16 16)", "rotate(0 16 16)"],
    "grip": ["scale(0.97 0.97) translate(0.5 0.5)", "scale(1 1)", "scale(1.03 1.03) translate(-0.46 -0.46)", "scale(1 1)"],
    "spark": ["translate(0 0)", "translate(0 -0.7)", "translate(0 0)", "translate(0 0.7)"],
    "sweep": ["translate(-0.8 0)", "translate(0 0)", "translate(0.8 0)", "translate(0 0)"],
    "zoom": ["scale(0.97 0.97) translate(0.5 0.5)", "scale(1 1)", "scale(1.04 1.04) translate(-0.6 -0.6)", "scale(1 1)"],
}
ACCENT_OPACITY = {
    "breathe":[0.72,0.9,1.0,0.9], "rise":[0.72,0.92,1.0,0.9],
    "pulse":[0.62,0.84,1.0,0.84], "rock":[0.84,1.0,0.84,1.0],
    "orbit":[1.0,1.0,1.0,1.0], "sway":[0.75,1.0,0.75,1.0],
    "grip":[0.72,0.95,1.0,0.9], "spark":[0.55,0.9,1.0,0.65],
    "sweep":[0.72,0.92,1.0,0.82], "zoom":[0.68,0.9,1.0,0.84],
}


def local_name(tag: str) -> str:
    return tag.rsplit("}", 1)[-1]


def load_sources(source: Path) -> tuple[dict[str, Any], ET.Element, dict[str, ET.Element]]:
    manifest = json.loads((source / "manifest.json").read_text(encoding="utf-8"))
    if manifest.get("schema") != "dak.cursor-theme.v1":
        raise ValueError("unsupported cursor manifest schema")
    rows = manifest.get("cursors")
    if not isinstance(rows, list) or len(rows) != 20:
        raise ValueError("DAK Alive must define exactly 20 cursors")

    theme = manifest.get("theme")
    if not isinstance(theme, dict) or theme.get("size") != 32 or theme.get("frames") != 4:
        raise ValueError("DAK Alive requires a 32 px theme with four frames")

    component_pattern = re.compile(r"[a-z0-9][a-z0-9_-]{0,63}\Z")
    ids: set[str] = set()
    files: set[str] = set()
    for row in rows:
        if not isinstance(row, dict):
            raise ValueError("each cursor manifest entry must be an object")
        cursor_id, filename = row.get("id"), row.get("file")
        if not all(isinstance(value, str) and value.strip() for value in (
            cursor_id, filename, row.get("name"), row.get("description")
        )):
            raise ValueError("each cursor needs an id, filename, Russian name and description")
        if not component_pattern.fullmatch(cursor_id) or not component_pattern.fullmatch(filename):
            raise ValueError(f"unsafe cursor id or filename: {cursor_id!r}, {filename!r}")
        if not re.search(r"[А-Яа-яЁё]", row["name"]) or not re.search(r"[А-Яа-яЁё]", row["description"]):
            raise ValueError(f"cursor {cursor_id} must have Russian name and description")
        if cursor_id in ids or filename in files:
            raise ValueError(f"duplicate cursor id or filename: {cursor_id}")
        ids.add(cursor_id)
        files.add(filename)
        hotspot = row.get("hotspot")
        if not isinstance(hotspot, list) or len(hotspot) != 2 or any(
            isinstance(value, bool) or not isinstance(value, int) or value < 0 or value > 31
            for value in hotspot
        ):
            raise ValueError(f"invalid hotspot for {cursor_id}")
        motion, duration = row.get("motion"), row.get("duration_ms")
        if motion not in ANIMATION_TRANSFORMS:
            raise ValueError(f"unknown animation profile for {cursor_id}: {motion}")
        if isinstance(duration, bool) or not isinstance(duration, int) or not 50 <= duration <= 1000:
            raise ValueError(f"invalid frame delay for {cursor_id}")

    aliases: set[str] = set()
    for row in rows:
        row_aliases = row.get("aliases", [])
        if not isinstance(row_aliases, list):
            raise ValueError(f"aliases must be a list for {row['id']}")
        for alias in row_aliases:
            if not isinstance(alias, str) or not component_pattern.fullmatch(alias):
                raise ValueError(f"unsafe Xcursor alias: {alias!r}")
            if alias in aliases or alias in files:
                raise ValueError(f"duplicate or conflicting Xcursor alias: {alias}")
            aliases.add(alias)

    sprite = ET.parse(source / "cursors.svg").getroot()
    symbols = {
        item.get("id"): item for item in sprite.iter()
        if local_name(item.tag) == "symbol" and item.get("id")
    }
    if ids != set(symbols):
        raise ValueError(f"sprite/manifest mismatch; missing={sorted(ids-set(symbols))}, extra={sorted(set(symbols)-ids)}")
    for cursor_id, symbol in symbols.items():
        if not any(item.get("id") == "motion" for item in symbol.iter()):
            raise ValueError(f"{cursor_id} has no motion group")
        if not any(item.get("id") == "accent" for item in symbol.iter()):
            raise ValueError(f"{cursor_id} has no animated accent")
    return manifest, sprite, symbols


def check_sources(source: Path) -> int:
    manifest, _, symbols = load_sources(source)
    print(f"DAK Alive: validated {len(symbols)} animated cursor definitions")
    print(f"Theme: {manifest['theme']['name']} · {manifest['theme']['size']} px · {manifest['theme']['frames']} frames")
    return len(symbols)


def make_frame_svg(sprite: ET.Element, symbol: ET.Element, animation: str, frame: int) -> bytes:
    root = ET.Element(f"{{{SVG_NS}}}svg", {"width":"32","height":"32","viewBox":"0 0 32 32"})
    for item in sprite:
        if local_name(item.tag) == "defs":
            root.append(copy.deepcopy(item))
    clone = copy.deepcopy(symbol)
    motion = next(item for item in clone.iter() if item.get("id") == "motion")
    accent = next(item for item in clone.iter() if item.get("id") == "accent")
    motion.set("transform", ANIMATION_TRANSFORMS[animation][frame])
    accent.set("opacity", str(ACCENT_OPACITY[animation][frame]))
    for child in clone:
        root.append(copy.deepcopy(child))
    return ET.tostring(root, encoding="utf-8", xml_declaration=True)


def build_theme(source: Path, output: Path) -> None:
    manifest, sprite, symbols = load_sources(source)
    try:
        import cairosvg
    except ImportError as error:
        raise RuntimeError("install python3-cairosvg before building the DAK Alive theme") from error
    generator = shutil.which("xcursorgen")
    if not generator:
        raise RuntimeError("xcursorgen is missing; install the xcursorgen package")

    output = output.expanduser()
    if output.is_symlink():
        raise RuntimeError("refusing to replace a symlink as the cursor theme destination")
    output = output.resolve()
    if output.exists() and not output.is_dir():
        raise RuntimeError("cursor theme destination is not a directory")
    cursor_dir = output / "cursors"
    if cursor_dir.is_symlink():
        raise RuntimeError("refusing to write through a symlinked cursor directory")
    cursor_dir.mkdir(parents=True, exist_ok=True)
    frame_count = int(manifest["theme"].get("frames", 4))
    if frame_count != 4:
        raise ValueError("DAK Alive currently requires exactly four animation frames")

    with tempfile.TemporaryDirectory(prefix="dak-alive-cursors-") as temporary:
        temp = Path(temporary)
        for row in manifest["cursors"]:
            config_lines = []
            for frame in range(frame_count):
                png = temp / f"{row['id']}-{frame}.png"
                cairosvg.svg2png(
                    bytestring=make_frame_svg(sprite, symbols[row["id"]], row["motion"], frame),
                    write_to=str(png), output_width=32, output_height=32
                )
                xhot, yhot = row["hotspot"]
                config_lines.append(f"32 {xhot} {yhot} {png} {row['duration_ms']}")
            config = temp / f"{row['id']}.conf"
            config.write_text("\n".join(config_lines) + "\n", encoding="utf-8")
            destination = cursor_dir / row["file"]
            if destination.is_symlink():
                raise RuntimeError(f"refusing to overwrite symlinked cursor file: {destination.name}")
            if destination.exists() and not destination.is_file():
                raise RuntimeError(f"cursor output is not a regular file: {destination.name}")
            result = subprocess.run(
                [generator, str(config), str(destination)],
                check=False, capture_output=True, text=True, timeout=20
            )
            if result.returncode:
                raise RuntimeError(f"xcursorgen failed for {row['id']}: {result.stderr.strip() or result.stdout.strip()}")
            destination.chmod(0o644)

    for row in manifest["cursors"]:
        for alias in row.get("aliases", []):
            alias_path = cursor_dir / alias
            if alias_path.exists() or alias_path.is_symlink():
                alias_path.unlink()
            alias_path.symlink_to(row["file"])

    theme = manifest["theme"]
    (output / "index.theme").write_text(
        "[Icon Theme]\n"
        f"Name={theme['name']}\n"
        f"Comment={theme['description']}\n"
        "Inherits=Adwaita\n"
        "Directories=cursors\n\n"
        "[cursors]\n"
        f"Size={theme['size']}\n"
        "Type=Threshold\nThreshold=0\n",
        encoding="utf-8"
    )
    print(f"Installed {len(manifest['cursors'])} animated cursors to {output}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Build the DAK Alive animated Xcursor theme")
    parser.add_argument("--source", type=Path, default=Path(__file__).resolve().parents[1] / "mora" / "cursors")
    parser.add_argument("--output", type=Path, help="Xcursor theme output, normally /usr/share/icons/DAK-Alive")
    parser.add_argument("--check", action="store_true", help="validate manifest and SVG without building")
    args = parser.parse_args()
    try:
        if args.check:
            check_sources(args.source)
            return 0
        if args.output is None:
            parser.error("--output is required unless --check is used")
        build_theme(args.source, args.output)
        return 0
    except (OSError, ValueError, json.JSONDecodeError, ET.ParseError, RuntimeError, subprocess.TimeoutExpired) as error:
        print(f"DAK Alive cursor build failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
