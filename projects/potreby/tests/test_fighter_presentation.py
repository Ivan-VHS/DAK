#!/usr/bin/env python3
"""Validate the Potreby fighter presentation contract without external packages."""

from __future__ import annotations

import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ROSTER_PATH = ROOT / "data" / "fighters.v1.json"
PROFILE_PATH = ROOT / "data" / "fighter-presentation.v1.json"
ASSET_MANIFEST_PATH = ROOT / "assets" / "assets.v1.json"
HEX_COLOR = re.compile(r"^#[0-9A-Fa-f]{6}$")


def fail(message: str) -> None:
    print(f"POTREBY_FIGHTER_PRESENTATION:FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def load_json(path: Path) -> dict:
    try:
        with path.open("r", encoding="utf-8") as stream:
            value = json.load(stream)
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot read {path.name}: {exc}")
    if not isinstance(value, dict):
        fail(f"{path.name} must contain a JSON object")
    return value


def main() -> int:
    roster = load_json(ROSTER_PATH)
    profile = load_json(PROFILE_PATH)
    asset_manifest = load_json(ASSET_MANIFEST_PATH)

    if profile.get("schema") != "potreby.fighter-presentation.v1":
        fail("unexpected profile schema")
    if profile.get("version") != 1:
        fail("unsupported profile version")

    canonical = roster.get("fighters")
    visual = profile.get("fighters")
    if not isinstance(canonical, list) or not isinstance(visual, list):
        fail("canonical and visual fighter arrays are required")
    if roster.get("selectable_roster_count") != 15 or len(canonical) != 15:
        fail("canonical roster must contain exactly 15 fighters")
    if len(visual) != 15:
        fail("presentation profile must contain exactly 15 fighters")

    canonical_ids = [fighter.get("id") for fighter in canonical]
    visual_ids = [fighter.get("id") for fighter in visual]
    if canonical_ids != visual_ids:
        fail("visual fighter IDs/order do not match fighters.v1.json")

    sprite_entries = asset_manifest.get("sprites")
    palette_entries = asset_manifest.get("palettes")
    if asset_manifest.get("presentation_profile") != "data/fighter-presentation.v1.json":
        fail("asset manifest must point to the presentation profile")
    if not isinstance(sprite_entries, list) or len(sprite_entries) != 15:
        fail("asset manifest must expose 15 sprite keys")
    if [entry.get("fighter_id") for entry in sprite_entries] != canonical_ids:
        fail("asset-manifest sprite order does not match the canonical roster")
    expected_clip_counts = {"idle": 8, "walk": 8, "punch": 12, "kick": 12, "guard": 8, "hit": 8, "special": 8}
    for entry in sprite_entries:
        fighter_id = entry["fighter_id"]
        if entry.get("status") != "source_atlas_committed" or entry.get("renderer_status") != "not_consumed_by_qt_host":
            fail(f"{fighter_id}: vector source and live renderer readiness must remain separate")
        if entry.get("source") != f"assets/fighters/{fighter_id}.svg" or entry.get("format") != "svg":
            fail(f"{fighter_id}: SVG source path/format is invalid")
        if (entry.get("frame_width_px"), entry.get("frame_height_px"), entry.get("columns"), entry.get("rows"), entry.get("frame_count")) != (64, 64, 8, 8, 64):
            fail(f"{fighter_id}: source atlas must be 8x8 cells of 64x64")
        svg_path = ROOT / entry["source"]
        try:
            svg_root = ET.fromstring(svg_path.read_text(encoding="utf-8"))
        except (OSError, ET.ParseError) as exc:
            fail(f"{fighter_id}: cannot parse SVG atlas: {exc}")
        if svg_root.tag != "{http://www.w3.org/2000/svg}svg" or svg_root.attrib.get("viewBox") != "0 0 512 512":
            fail(f"{fighter_id}: SVG atlas must use a 512x512 viewBox")
        frame_groups = [node.attrib.get("id", "") for node in list(svg_root) if node.tag.endswith("}g")]
        expected_groups = [f"{clip}_{index}" for clip, count in expected_clip_counts.items() for index in range(count)]
        if frame_groups != expected_groups:
            fail(f"{fighter_id}: SVG frame group order/coverage is incomplete")
    if not isinstance(palette_entries, list) or len(palette_entries) != 15:
        fail("asset manifest must expose 15 palette references")
    if [entry.get("fighter_id") for entry in palette_entries] != canonical_ids:
        fail("asset-manifest palette order does not match the canonical roster")
    if any(entry.get("source") != "data/fighter-presentation.v1.json" or
           entry.get("status") != "concept_profile_only" for entry in palette_entries):
        fail("palette references must point to the locked concept profile, not claim raster readiness")

    aliases = [fighter.get("reference_alias") for fighter in visual]
    if any(not isinstance(alias, str) or not alias.strip() for alias in aliases):
        fail("every fighter needs a non-empty visual reference alias")
    if len(set(aliases)) != 15:
        fail("visual reference aliases must be unique")

    primary_colors = []
    fx_colors = []
    signature_names = []
    for fighter in visual:
        fighter_id = fighter["id"]
        palette = fighter.get("palette")
        if not isinstance(palette, dict):
            fail(f"{fighter_id}: palette is missing")
        for channel in ("primary", "secondary", "accent", "shadow", "fx"):
            value = palette.get(channel)
            if not isinstance(value, str) or not HEX_COLOR.fullmatch(value):
                fail(f"{fighter_id}: {channel} must be #RRGGBB")
        primary_colors.append(palette["primary"].lower())
        fx_colors.append(palette["fx"].lower())

        body = fighter.get("body")
        if not isinstance(body, dict):
            fail(f"{fighter_id}: body profile is missing")
        if body.get("rig") not in ("human_biped", "humanoid_mechanical"):
            fail(f"{fighter_id}: unsupported rig type")
        head_units = body.get("head_units")
        if not isinstance(head_units, (int, float)) or not 6.5 <= head_units <= 7.5:
            fail(f"{fighter_id}: head_units must remain in the stylized 6.5–7.5 range")

        attacks = fighter.get("attacks")
        if not isinstance(attacks, dict) or set(("light", "heavy", "kick")) - set(attacks):
            fail(f"{fighter_id}: light, heavy and kick styles are all required")

        special = fighter.get("special")
        if not isinstance(special, dict):
            fail(f"{fighter_id}: special move is missing")
        name = special.get("name")
        if not isinstance(name, str) or not name.strip():
            fail(f"{fighter_id}: special move name is required")
        signature_names.append(name.lower())
        if special.get("vfx", "").lower() != palette["fx"].lower():
            fail(f"{fighter_id}: signature VFX color must match palette.fx")

    if len(set(primary_colors)) != 15:
        fail("primary fighter colors must be unique")
    if len(set(fx_colors)) != 15:
        fail("signature VFX colors must be unique")
    if len(set(signature_names)) != 15:
        fail("signature move names must be unique")

    atlas = profile.get("atlas_spec", {})
    if (atlas.get("frame_width_px"), atlas.get("frame_height_px")) != (64, 64):
        fail("source frame size must be 64x64")
    if (atlas.get("atlas_page_width_px"), atlas.get("atlas_page_height_px")) != (512, 512):
        fail("source atlas page must be 512x512")
    if (atlas.get("columns"), atlas.get("rows"), atlas.get("frames_per_page")) != (8, 8, 64):
        fail("source atlas grid must be 8x8 with 64 frames per page")
    if atlas.get("pivot") != "feet_center":
        fail("atlas pivot must be feet_center")
    if atlas.get("sampler") != "nearest":
        fail("pixel-art sampler must be nearest")
    if atlas.get("transparent_background_required") is not True:
        fail("transparent RGBA background is mandatory")
    if (atlas.get("padding_min_px"), atlas.get("padding_max_px")) != (0, 0):
        fail("source SVG atlas uses zero explicit inter-cell padding")
    if (atlas.get("palette_colors_min"), atlas.get("palette_colors_max")) != (7, 10):
        fail("source SVG color range must match the reviewed atlases")

    frame_counts = atlas.get("key_pose_sets")
    clips = profile.get("animation", {}).get("clips")
    if not isinstance(frame_counts, dict) or not isinstance(clips, list):
        fail("animation frame counts and clip list are required")
    clip_counts = {clip.get("id"): clip.get("frames") for clip in clips}
    if clip_counts != frame_counts:
        fail("atlas frame budget and animation clip list disagree")
    if sum(frame_counts.values()) != atlas.get("frames_per_fighter"):
        fail("frames_per_fighter does not match the clip budget")
    if atlas.get("frames_per_fighter") != 64:
        fail("each committed source atlas must contain 64 frames")
    if atlas.get("total_frames_for_roster") != 960:
        fail("the 15 source atlases must contain 960 frames in total")
    if atlas.get("source_format") != "svg":
        fail("source atlas format must be SVG")
    expected_pages = (atlas["frames_per_fighter"] + atlas["frames_per_page"] - 1) // atlas["frames_per_page"]
    if atlas.get("pages_per_fighter") != expected_pages:
        fail("atlas page count does not cover every authored frame")

    authority = profile.get("authority", {})
    if authority.get("presentation_only") is not True:
        fail("presentation data must remain non-authoritative")
    if authority.get("visual_animation_must_not_change_combat_state") is not True:
        fail("animation must not alter deterministic combat state")
    if authority.get("combat_state_authority") != "projects/potreby/data/fighters.v1.json":
        fail("canonical combat-data ownership must remain unchanged")

    print(
        "POTREBY_FIGHTER_PRESENTATION:PASS "
        f"fighters={len(visual)} "
        f"frames_per_fighter={atlas['frames_per_fighter']} "
        f"total_frames={atlas['total_frames_for_roster']} "
        f"source_atlases={len(sprite_entries)} "
        "unique_palettes=15 unique_specials=15"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
