#!/usr/bin/env python3
"""Validate Potreby artwork inputs without mistaking procedural/interpolated art for final cels."""
from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path

ACTIONS = ("idle", "punch", "kick", "guard")
ARENA_LAYERS = ("background", "parallax_far", "parallax_mid", "foreground", "lighting")


def read_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def png_dimensions(path: Path) -> tuple[int, int]:
    data = path.read_bytes()[:24]
    if len(data) != 24 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise ValueError(f"invalid PNG/IHDR: {path}")
    return struct.unpack(">II", data[16:24])


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("package_root", type=Path)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--strict-release", action="store_true")
    args = parser.parse_args()

    root = args.package_root.resolve()
    report = {
        "schema": "potreby.artwork-validation.v1",
        "package_root": str(root),
        "fighter_count": 0,
        "character_png_count": 0,
        "action_atlas_count": 0,
        "arena_count": 0,
        "arena_layer_asset_count": 0,
        "hand_authored_cels": False,
        "checks": [],
        "missing": [],
        "warnings": [],
        "release_ready": False,
    }

    try:
        fighters = read_json(root / "data/fighters.v1.json")["fighters"]
        arenas = read_json(root / "data/arenas.v1.json")["arenas"]
        animation = read_json(root / "assets/fighters/animation-atlas.v1.json")
        roster = [fighter["id"] for fighter in fighters]
        animation_roster = animation.get("roster", [])
        report["fighter_count"] = len(fighters)
        report["arena_count"] = len(arenas)

        if len(roster) != 15 or len(set(roster)) != 15:
            report["missing"].append("canonical fighter roster must contain 15 unique IDs")
        if roster != animation_roster:
            report["missing"].append("animation atlas roster/order differs from fighters.v1.json")
        else:
            report["checks"].append("15-fighter roster and animation order match")

        character_dir = root / "assets/fighters/characters"
        characters = {path.stem for path in character_dir.glob("*.png")} if character_dir.exists() else set()
        report["character_png_count"] = len(characters)
        for missing in sorted(set(roster) - characters):
            report["missing"].append(f"character art PNG missing: {missing}.png")
        if characters == set(roster):
            report["checks"].append("all 15 standalone character PNGs are present")

        layout = animation.get("layout", {})
        columns = int(layout.get("columns", 0))
        rows = int(layout.get("rows", 0))
        cell = layout.get("cell", [0, 0])
        for action in ACTIONS:
            relative = animation.get("actions", {}).get(action)
            if not relative:
                report["missing"].append(f"animation manifest has no {action} atlas")
                continue
            path = root / "assets/fighters" / relative
            if not path.is_file():
                report["missing"].append(f"action atlas missing: {path.relative_to(root)}")
                continue
            width, height = png_dimensions(path)
            if width != columns * int(cell[0]) or height != rows * int(cell[1]):
                report["missing"].append(f"{action} atlas dimensions differ from declared {columns}x{rows} layout")
                continue
            report["action_atlas_count"] += 1
        if report["action_atlas_count"] == 4:
            report["checks"].append("four 5x3 full-body action atlases have correct dimensions")

        render_contract = animation.get("rendering", {})
        report["hand_authored_cels"] = bool(render_contract.get("hand_authored_cels", False))
        generation = str(render_contract.get("generated_sequences", "")).lower()
        if not report["hand_authored_cels"] or "interpolation" in generation:
            report["warnings"].append(
                "15 presentation steps are runtime interpolation over four action poses, not 15 individually hand-authored cels per move"
            )

        for arena in arenas:
            name = str(arena.get("name_en") or arena.get("name") or arena.get("id"))
            slug = name.lower().replace(" ", "-").replace("_", "-")
            directory = root / "assets/arenas" / slug
            for layer in ARENA_LAYERS:
                if any((directory / f"{layer}{suffix}").is_file() for suffix in (".png", ".webp")):
                    report["arena_layer_asset_count"] += 1
                else:
                    report["missing"].append(f"arena art layer missing: {slug}/{layer}")
        required_layers = len(arenas) * len(ARENA_LAYERS)
        if report["arena_layer_asset_count"] == required_layers:
            report["checks"].append("all arenas contain background/parallax/foreground/lighting layers")
        else:
            report["warnings"].append(
                "the nine stages still use the procedural X11 drawScene path; layered stage artwork is incomplete"
            )

        report["release_ready"] = (
            report["fighter_count"] == 15
            and report["character_png_count"] == 15
            and report["action_atlas_count"] == 4
            and report["arena_count"] == 9
            and report["arena_layer_asset_count"] == required_layers
            and report["hand_authored_cels"]
            and not report["missing"]
        )
    except (OSError, KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
        report["missing"].append(f"validation input error: {error}")

    output = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(output, encoding="utf-8")
    print(output, end="")
    if args.strict_release and not report["release_ready"]:
        return 1
    return 0 if not any(item.startswith("validation input error:") for item in report["missing"]) else 2


if __name__ == "__main__":
    raise SystemExit(main())
