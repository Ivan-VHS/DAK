#!/usr/bin/env python3
"""Validate Potreby's 100-style assignment and fighter motion profile."""
from __future__ import annotations
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROFILE = ROOT / "data" / "martial-arts-motion.v1.json"
ROSTER = ROOT / "data" / "fighters.v1.json"
EXPECTED = [
    "ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
    "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty",
]

def load_json(path: Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise SystemExit(f"cannot load {path}: {exc}") from exc

def main() -> int:
    profile = load_json(PROFILE)
    roster = load_json(ROSTER)
    roster_ids = [fighter["id"] for fighter in roster.get("fighters", [])]
    fighters = profile.get("fighters", [])
    styles = profile.get("styles", [])

    assert profile.get("schema") == "potreby.martial-arts-motion.v1"
    assert profile.get("version") == 1
    assert roster_ids == EXPECTED, f"canonical roster mismatch: {roster_ids}"
    assert [fighter.get("fighter_id") for fighter in fighters] == EXPECTED
    assert len(styles) == 100, f"expected 100 styles, got {len(styles)}"
    assert [style.get("id") for style in styles] == list(range(1, 101))

    by_id = {style["id"]: style for style in styles}
    assert len(by_id) == 100, "duplicate style IDs"
    assigned = []
    for fighter in fighters:
        fighter_id = fighter["fighter_id"]
        style_ids = fighter.get("style_ids", [])
        assert len(style_ids) in (6, 7), f"{fighter_id}: expected 6 or 7 styles"
        assert len(set(style_ids)) == len(style_ids), f"{fighter_id}: duplicate style"
        assert all(style_id in by_id for style_id in style_ids), f"{fighter_id}: unknown style"
        assert set(fighter.get("primary_style_ids", [])).issubset(style_ids)
        assert fighter.get("style_count") == len(style_ids)
        assert fighter.get("visual_authoring_status"), f"{fighter_id}: status missing"
        for style_id in style_ids:
            assert by_id[style_id]["assigned_fighter_id"] == fighter_id, (
                f"style {style_id} reverse assignment mismatch"
            )
        for clip_name, clip in fighter.get("animation_plan", {}).items():
            frames = clip.get("target_frames", 0)
            assert 1 <= frames <= profile["animation_contract"]["max_frames_per_clip"], (
                f"{fighter_id}/{clip_name}: invalid frame budget"
            )
        assigned.extend(style_ids)

    assert len(assigned) == 100
    assert sorted(assigned) == list(range(1, 101)), "a style is missing or assigned more than once"
    counts = {fighter["fighter_id"]: fighter["style_count"] for fighter in fighters}
    assert sum(counts.values()) == 100
    assert sum(1 for count in counts.values() if count == 6) == 5
    assert sum(1 for count in counts.values() if count == 7) == 10
    print("Potreby martial profile: PASS — 15 fighters, 100 unique styles, 6–7 styles each.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
