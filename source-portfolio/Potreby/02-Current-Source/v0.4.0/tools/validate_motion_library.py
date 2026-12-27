#!/usr/bin/env python3
"""Validate the Potreby 29-fighter deterministic motion library contract."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path


def fail(message: str) -> int:
    print(f"[FAIL] {message}", file=sys.stderr)
    return 1


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--roster", type=Path, required=True)
    args = parser.parse_args()

    try:
        manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
        roster = json.loads(args.roster.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return fail(f"cannot read motion inputs: {exc}")

    if manifest.get("schema") != "potreby.fighter-motion-library.v1":
        return fail("unexpected motion manifest schema")
    if manifest.get("runtime") != "deterministic-60hz-skeletal-pose-frames":
        return fail("runtime contract must declare deterministic frame sampling")
    if manifest.get("fighter_count") != 29 or manifest.get("roster_capacity") != 30:
        return fail("roster contract must declare 29 fighters and 30 slots")
    if manifest.get("reserved_slot") != 30:
        return fail("slot 30 must remain reserved")

    expected_fighters = roster.get("original_fighters", []) + roster.get("added_fighters", [])
    fighters = manifest.get("profiles", [])
    if len(expected_fighters) != 29 or len(fighters) != 29:
        return fail("both roster and motion library must contain exactly 29 fighters")

    expected_by_id = {fighter.get("id"): fighter for fighter in expected_fighters}
    seen_ids: set[str] = set()
    seen_names: set[str] = set()
    global_clips = manifest.get("clips", [])
    clip_names = [clip.get("name") for clip in global_clips]
    if len(clip_names) != 33 or len(set(clip_names)) != len(clip_names):
        return fail("motion contract must contain 33 unique clip definitions")
    if not {"punch_right_hand", "punch_left_hand", "kick_right_leg", "kick_left_leg"}.issubset(clip_names):
        return fail("right/left hand and leg clips must remain separate")

    clip_lookup = {clip["name"]: clip for clip in global_clips}
    for fighter in fighters:
        fighter_id = fighter.get("id")
        name = fighter.get("name")
        if fighter_id not in expected_by_id or fighter_id in seen_ids:
            return fail(f"unknown or duplicate fighter ID: {fighter_id}")
        expected = expected_by_id[fighter_id]
        if name != expected.get("name"):
            return fail(f"display name mismatch for {fighter_id}")
        if name in seen_names:
            return fail(f"duplicate display name: {name}")
        seen_ids.add(fighter_id)
        seen_names.add(name)

        slot = fighter.get("slot")
        if slot != expected.get("slot", expected.get("fighter_id")):
            return fail(f"slot mismatch for {name}: {slot}")

        profile = fighter.get("motion_profile", {})
        required_profile = (
            "stride", "reach", "kick_lift", "forward_lean",
            "idle_bob", "cadence", "guard_height", "weight",
        )
        for key in required_profile:
            value = profile.get(key)
            if not isinstance(value, (int, float)) or not 0.2 <= value <= 2.0:
                return fail(f"invalid {key} motion profile for {name}")

        clips = fighter.get("clips", [])
        if len(clips) != len(global_clips):
            return fail(f"{name} does not declare all 33 motion clips")
        fighter_clip_names = [clip.get("name") for clip in clips]
        if fighter_clip_names != clip_names:
            return fail(f"{name} clip order differs from the global contract")
        for clip in clips:
            global_clip = clip_lookup.get(clip.get("name"))
            if global_clip is None or clip.get("frame_count") != global_clip.get("frame_count"):
                return fail(f"frame count mismatch in {name}/{clip.get('name')}")
            if not 4 <= int(clip.get("frame_count", 0)) <= 16:
                return fail(f"invalid frame count in {name}/{clip.get('name')}")
            if clip.get("source") != "runtime-skeletal":
                return fail(f"unexpected frame source for {name}/{clip.get('name')}")

    if seen_ids != set(expected_by_id):
        return fail("motion manifest is missing one or more roster IDs")

    policy = manifest.get("clip_policy", {})
    if policy.get("authored_png_sheets") is not False:
        return fail("manifest must not claim unauthored PNG sheets")
    if policy.get("right_left_limbs") != "separate clip IDs and independently tracked attack-side state":
        return fail("independent anatomical side policy is missing")

    print("Potreby motion manifest valid: 29 fighters x 33 clips = 957 clip tracks.")
    print("Right/left hand and leg sequences are distinct; slot 30 remains reserved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
