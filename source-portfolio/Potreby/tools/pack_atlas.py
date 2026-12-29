#!/usr/bin/env python3
"""Pack approved transparent PNG animation frames into a deterministic 8K atlas.

Expected layout:
  assets/frames/fighter-01/idle/0001.png
  assets/frames/fighter-01/idle/0002.png
  assets/frames/fighter-01/attack_hand_light/0001.png

Pillow is required: python -m pip install Pillow
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from pathlib import Path
from typing import Any

try:
    from PIL import Image
except ImportError as exc:  # pragma: no cover - environment dependent
    raise SystemExit("Missing Pillow. Install it with: python -m pip install Pillow") from exc

ROOT = Path(__file__).resolve().parents[1]
ROSTER_PATH = ROOT / "content" / "roster.json"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Pack Potreby fighter frames into an 8K RGBA atlas.")
    parser.add_argument("--input", type=Path, default=ROOT / "assets" / "frames")
    parser.add_argument("--output", type=Path, default=ROOT / "assets" / "sprites" / "potreby-atlas-8k.png")
    parser.add_argument("--manifest", type=Path, default=ROOT / "content" / "potreby.atlas.json")
    parser.add_argument("--size", type=int, default=8192)
    parser.add_argument("--cell-width", type=int, default=128)
    parser.add_argument("--cell-height", type=int, default=192)
    parser.add_argument("--padding", type=int, default=4)
    parser.add_argument("--fps", type=float, default=10.0)
    parser.add_argument("--require-all", action="store_true", help="Fail unless every required animation exists for all 15 fighters.")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.size <= 0 or args.cell_width <= 0 or args.cell_height <= 0 or args.padding < 0:
        print("Atlas dimensions and cells must be positive; padding cannot be negative.", file=sys.stderr)
        return 2

    roster = json.loads(ROSTER_PATH.read_text(encoding="utf-8"))
    character_ids = [entry["id"] for entry in roster["characters"]]
    required_animations = roster["requiredAnimations"]
    cell_w = args.cell_width + args.padding * 2
    cell_h = args.cell_height + args.padding * 2
    columns = args.size // cell_w
    rows = args.size // cell_h
    capacity = columns * rows
    if columns == 0 or rows == 0:
        print("Cell plus padding does not fit inside the atlas.", file=sys.stderr)
        return 2

    records: list[dict[str, Any]] = []
    missing: list[str] = []
    for character_id in character_ids:
        for animation_id in required_animations:
            folder = args.input / character_id / animation_id
            frames = sorted(folder.glob("*.png")) if folder.exists() else []
            if not frames:
                missing.append(f"{character_id}/{animation_id}")
            for frame_path in frames:
                records.append({"character": character_id, "animation": animation_id, "path": frame_path})

    if args.require_all and missing:
        print(f"Missing {len(missing)} animation folders (first 20):", file=sys.stderr)
        for item in missing[:20]:
            print(f"  - {item}", file=sys.stderr)
        return 2

    if not records:
        print(f"No PNG frames found under {args.input}.", file=sys.stderr)
        return 2
    if len(records) > capacity:
        print(f"Atlas capacity exceeded: {len(records)} frames requested, {capacity} cells available.", file=sys.stderr)
        print(f"Increase --size or reduce cell dimensions/padding.", file=sys.stderr)
        return 2

    atlas = Image.new("RGBA", (args.size, args.size), (0, 0, 0, 0))
    frame_map: dict[str, dict[str, Any]] = {}
    animation_map: dict[tuple[str, str], list[str]] = {}
    one_shots = {"jump_start", "jump_land", "attack_hand_light", "attack_hand_medium", "attack_hand_heavy",
                 "attack_leg_light", "attack_leg_medium", "attack_leg_heavy", "defense_high", "defense_low",
                 "parry", "combo_01", "combo_02", "combo_03", "ultimate", "fall", "knockdown", "lose",
                 "getup", "hit_light", "hit_heavy", "hit_launch", "hit_combo", "combo_react", "taunt_01",
                 "taunt_02", "mock", "greet"}

    for index, record in enumerate(records):
        source = Image.open(record["path"]).convert("RGBA")
        if source.width > args.cell_width or source.height > args.cell_height:
            print(f"Frame too large ({source.width}x{source.height}): {record['path']}", file=sys.stderr)
            return 2
        col = index % columns
        row = index // columns
        cell_x = col * cell_w
        cell_y = row * cell_h
        x = cell_x + args.padding + (args.cell_width - source.width) // 2
        y = cell_y + args.padding + args.cell_height - source.height  # common bottom baseline
        if source.getbbox() is None:
            print(f"Fully transparent frame: {record['path']}", file=sys.stderr)
            return 2
        atlas.alpha_composite(source, (x, y))

        character_id = record["character"]
        animation_id = record["animation"]
        frame_stem = record["path"].stem
        frame_id = f"{character_id}/{animation_id}/{frame_stem}"
        if frame_id in frame_map:
            print(f"Duplicate frame id: {frame_id}", file=sys.stderr)
            return 2
        frame_map[frame_id] = {
            "x": x,
            "y": y,
            "w": source.width,
            "h": source.height,
            "pivotX": 0.5,
            "pivotY": 1.0
        }
        animation_map.setdefault((character_id, animation_id), []).append(frame_id)

    characters = []
    for character_id in character_ids:
        animations = {}
        for animation_id in required_animations:
            frame_ids = animation_map.get((character_id, animation_id), [])
            if frame_ids:
                animations[animation_id] = {
                    "frames": frame_ids,
                    "fps": args.fps,
                    "loop": animation_id not in one_shots
                }
        characters.append({"id": character_id, "animations": animations})

    image_parent = args.output.parent
    image_parent.mkdir(parents=True, exist_ok=True)
    args.manifest.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(args.output, format="PNG", optimize=True)

    # The manifest image path is relative to its own directory.
    image_ref = Path(os.path.relpath(args.output.resolve(), args.manifest.parent.resolve()))
    manifest = {
        "schemaVersion": 1,
        "image": image_ref.as_posix(),
        "width": args.size,
        "height": args.size,
        "frameContract": {
            "transparentBackground": True,
            "pivot": "center-bottom",
            "cellWidth": args.cell_width,
            "cellHeight": args.cell_height,
            "paddingPx": args.padding,
            "extrudePx": 0,
            "packedFrames": len(records)
        },
        "frames": frame_map,
        "characters": characters
    }
    args.manifest.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    print(f"Packed {len(records)} frames into {args.size}x{args.size} RGBA atlas.")
    print(f"Grid capacity: {columns}x{rows} ({capacity} frames).")
    print(f"Missing animation folders: {len(missing)}.")
    print(f"Atlas: {args.output}")
    print(f"Manifest: {args.manifest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
