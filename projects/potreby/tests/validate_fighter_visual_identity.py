#!/usr/bin/env python3
"""Keep Potreby's 15 fighter visual identities attached to the canonical roster."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IDENTITY = ROOT / "data" / "fighter-visual-identity.v1.json"
ROSTER = ROOT / "data" / "fighters.v1.json"
ART_INDEX = ROOT / "data" / "fighter-art-index.v1.json"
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
    profile = load_json(IDENTITY)
    roster = load_json(ROSTER)
    art_index = load_json(ART_INDEX)
    fighters = profile.get("fighters", [])
    roster_fighters = roster.get("fighters", [])
    by_id = {fighter["id"]: fighter for fighter in roster_fighters}

    assert profile.get("schema") == "potreby.fighter-visual-identity.v1"
    assert profile.get("version") == 1
    assert [fighter["id"] for fighter in roster_fighters] == EXPECTED
    assert [fighter.get("id") for fighter in fighters] == EXPECTED
    assert [fighter.get("fighter_id") for fighter in fighters] == list(range(1, 16))
    assert art_index.get("portrait_order") == EXPECTED
    assert len(fighters) == 15

    signatures = set()
    accents = set()
    for fighter in fighters:
        fighter_id = fighter["id"]
        roster_entry = by_id[fighter_id]
        assert fighter["accent_argb"] == roster_entry["accent_argb"], (
            f"{fighter_id}: visual accent diverges from canonical gameplay accent"
        )
        assert len(fighter["signature"]) >= 4
        assert fighter["signature"] not in signatures, (
            f"{fighter_id}: duplicate identity marker {fighter['signature']}"
        )
        signatures.add(fighter["signature"])
        assert fighter["accent_argb"] not in accents, (
            f"{fighter_id}: duplicate canonical accent"
        )
        accents.add(fighter["accent_argb"])
        assert all(fighter.get(key, "").strip() for key in ("silhouette", "head", "costume"))
        assert len(fighter.get("lock", [])) >= 2
        assert len(fighter.get("avoid", [])) >= 2

    assert profile["policy"]["canonical_roster_only"] is True
    assert "not production sprite frame data" in profile["policy"]["asset_status"]
    assert "Shadow" in profile["policy"]["style_separation"]
    assert "Skech" in profile["policy"]["style_separation"]
    print("Potreby visual identity: PASS — 15 canonical fighters, unique markers and accents.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
