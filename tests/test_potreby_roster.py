from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects" / "potreby"
ROSTER = json.loads((PROJECT / "data/fighters.v1.json").read_text(encoding="utf-8"))
ROSTER_SCHEMA = json.loads((PROJECT / "schemas/fighters.v1.schema.json").read_text(encoding="utf-8"))
ARSENAL = json.loads((PROJECT / "data/arsenal.v1.json").read_text(encoding="utf-8"))
ARSENAL_SCHEMA = json.loads((PROJECT / "schemas/arsenal.v1.schema.json").read_text(encoding="utf-8"))
SOURCE = (PROJECT / "src/combat.c").read_text(encoding="utf-8")
HEADER = (PROJECT / "include/potreby/combat.h").read_text(encoding="utf-8")

EXPECTED = ["ivan","mora","kurt","vita","r01","blop","shadow","skech","vera","leya","marta","nika","boris","max","shcherbaty"]


class PotrebyRosterTests(unittest.TestCase):
    def test_schemas(self) -> None:
        Draft202012Validator.check_schema(ROSTER_SCHEMA)
        Draft202012Validator(ROSTER_SCHEMA).validate(ROSTER)
        Draft202012Validator.check_schema(ARSENAL_SCHEMA)
        Draft202012Validator(ARSENAL_SCHEMA).validate(ARSENAL)

    def test_exactly_fifteen_selectable_fighters(self) -> None:
        self.assertEqual(len(ROSTER["fighters"]), 15)
        self.assertEqual([f["id"] for f in ROSTER["fighters"]], EXPECTED)
        self.assertEqual([f["fighter_id"] for f in ROSTER["fighters"]], list(range(1,16)))
        self.assertEqual(ROSTER["roster_policy"]["playable_fighter_count"], 15)
        self.assertFalse(ROSTER["roster_policy"]["separate_source_slots"])
        self.assertFalse(ROSTER["roster_policy"]["pair_combinations"])

    def test_all_fifteen_inherit_all_forty_techniques(self) -> None:
        expected = {x["id"] for x in ARSENAL["techniques"]}
        self.assertEqual(len(expected), 40)
        self.assertEqual(len(ARSENAL["sources"]), 40)
        for fighter in ROSTER["fighters"]:
            with self.subTest(fighter=fighter["id"]):
                inherited = fighter["technique_inheritance"]
                self.assertEqual(inherited["source_profile_count"], 40)
                self.assertEqual(inherited["coverage"], "all-40")
                self.assertEqual(len(inherited["techniques"]), 40)
                self.assertEqual({x["technique_id"] for x in inherited["techniques"]}, expected)

    def test_final_roster_has_no_duo_or_partner_fields(self) -> None:
        forbidden = {"fusion","partner","pair","duo","source_character_ids","linked_fighter_ids"}
        for fighter in ROSTER["fighters"]:
            self.assertFalse(forbidden.intersection(fighter))

    def test_native_registry_exposes_roster_separately_from_match_slots(self) -> None:
        self.assertIn("#define POTREBY_ROSTER_COUNT 15U", HEADER)
        self.assertIn("#define POTREBY_FIGHTER_COUNT 2U", HEADER)
        self.assertIn("size_t potreby_fighter_count(void);", HEADER)
        self.assertIn("potreby_fighter_at(size_t index)", SOURCE)

    def test_compiled_c_profiles_match_json(self) -> None:
        for fighter in ROSTER["fighters"]:
            with self.subTest(fighter=fighter["id"]):
                start = SOURCE.index(f"static const PotrebyFighterDefinition fighter_{fighter['id']} = {{")
                end = SOURCE.index("\n};", start)
                block = SOURCE[start:end]
                expected_header = (
                    f'"{fighter["id"]}", "{fighter["name"]}", '
                    f'{fighter["max_health"]}U, {fighter["walk_speed_px_per_frame"]}U, '
                    f'UINT32_C(0x{fighter["accent_argb"]})'
                )
                self.assertIn(expected_header, block)
                self.assertEqual(block.count("        {"), 3)
                for move in fighter["moves"]:
                    hitbox = move["hitbox"]
                    expected_move = (
                        f'{{{move["startup_frames"]}U, {move["active_frames"]}U, '
                        f'{move["recovery_frames"]}U, {move["damage"]}U, '
                        f'{move["hitstun_frames"]}U, {move["blockstun_frames"]}U, '
                        f'{move["hitstop_frames"]}U, {move["chip_percent"]}U, 0U, '
                        f'{move["pushback_px"]}, '
                        f'{{{hitbox["x"]}, {hitbox["y"]}, {hitbox["width"]}, {hitbox["height"]}}}}}'
                    )
                    self.assertIn(expected_move, block)


if __name__ == "__main__":
    unittest.main()
