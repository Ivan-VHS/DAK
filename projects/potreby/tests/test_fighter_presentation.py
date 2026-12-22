#!/usr/bin/env python3
"""Validate the Potreby fighter presentation contract without external packages."""

from __future__ import annotations

import json
import re
import sys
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
    if atlas.get("frame_width_px") != 128 or atlas.get("frame_height_px") != 128:
        fail("logical frame size must be 128x128")
    if atlas.get("pivot") != "feet_center":
        fail("atlas pivot must be feet_center")
    if atlas.get("sampler") != "nearest":
        fail("pixel-art sampler must be nearest")
    if atlas.get("transparent_background_required") is not True:
        fail("transparent RGBA background is mandatory")
    if (atlas.get("padding_min_px"), atlas.get("padding_max_px")) != (2, 4):
        fail("atlas padding must remain in the 2–4 px range")
    if (atlas.get("palette_colors_min"), atlas.get("palette_colors_max")) != (16, 32):
        fail("fighter palette budget must remain 16–32 colors")

    frame_counts = atlas.get("key_pose_sets")
    clips = profile.get("animation", {}).get("clips")
    if not isinstance(frame_counts, dict) or not isinstance(clips, list):
        fail("animation frame counts and clip list are required")
    clip_counts = {clip.get("id"): clip.get("frames") for clip in clips}
    if clip_counts != frame_counts:
        fail("atlas frame budget and animation clip list disagree")
    if sum(frame_counts.values()) != atlas.get("frames_per_fighter"):
        fail("frames_per_fighter does not match the clip budget")
    if atlas.get("frames_per_fighter") != 104:
        fail("the locked per-fighter animation budget is 104 frames")
    if atlas.get("total_frames_for_roster") != 1560:
        fail("the locked 15-fighter total must be 1,560 frames")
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
        "unique_palettes=15 unique_specials=15"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
