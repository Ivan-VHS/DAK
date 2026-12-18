from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
ROSTER_PATH = ROOT / "projects" / "potreby" / "data" / "fighters.v1.json"
SCHEMA_PATH = ROOT / "projects" / "potreby" / "schemas" / "fighters.v1.schema.json"
SOURCE_PATH = ROOT / "projects" / "potreby" / "src" / "combat.c"

MOVE_PATTERN = re.compile(
    r"\{\s*(\d+)U,\s*(\d+)U,\s*(\d+)U,\s*(\d+)U,\s*"
    r"(\d+)U,\s*(\d+)U,\s*(\d+)U,\s*(\d+)U,\s*(\d+)U,\s*(-?\d+),\s*"
    r"\{\s*(-?\d+),\s*(-?\d+),\s*(\d+),\s*(\d+)\s*\}\s*\}"
)


class PotrebyRosterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.roster = json.loads(ROSTER_PATH.read_text(encoding="utf-8"))
        cls.source = SOURCE_PATH.read_text(encoding="utf-8")
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_roster_matches_strict_v1_schema(self) -> None:
        self.validator.validate(self.roster)

    def test_roster_is_exactly_ivan_and_mora(self) -> None:
        self.assertEqual([fighter["id"] for fighter in self.roster["fighters"]], ["ivan", "mora"])
        self.assertEqual([fighter["name"] for fighter in self.roster["fighters"]], ["Ivan", "Mora"])
        self.assertEqual(self.roster["match_profile"]["frame_rate_hz"], 60)
        self.assertEqual(self.roster["match_profile"]["input_buffer_capacity"], 16)
        self.assertEqual(self.roster["match_profile"]["input_buffer_window_frames"], 12)

    def test_json_profiles_match_compiled_c_defaults(self) -> None:
        for fighter in self.roster["fighters"]:
            with self.subTest(fighter=fighter["id"]):
                symbol = f"fighter_{fighter['id']}"
                start = self.source.index(f"static const PotrebyFighterDefinition {symbol} = {{")
                end = self.source.index("\n};", start)
                block = self.source[start:end]
                header = re.search(
                    r'"([a-z]+)",\s*"([A-Za-z]+)",\s*(\d+)U,\s*(\d+)U,\s*UINT32_C\(0x([0-9A-Fa-f]+)\)',
                    block,
                )
                self.assertIsNotNone(header)
                assert header is not None
                self.assertEqual(header.group(1), fighter["id"])
                self.assertEqual(header.group(2), fighter["name"])
                self.assertEqual(int(header.group(3)), fighter["max_health"])
                self.assertEqual(int(header.group(4)), fighter["walk_speed_px_per_frame"])
                self.assertEqual(int(header.group(5), 16), int(fighter["accent_argb"], 16))

                compiled_moves = [tuple(map(int, match.groups())) for match in MOVE_PATTERN.finditer(block)]
                self.assertEqual(len(compiled_moves), 3)
                self.assertEqual([move["kind"] for move in fighter["moves"]], ["light", "heavy", "special"])
                for compiled, declared in zip(compiled_moves, fighter["moves"], strict=True):
                    expected = (
                        declared["startup_frames"],
                        declared["active_frames"],
                        declared["recovery_frames"],
                        declared["damage"],
                        declared["hitstun_frames"],
                        declared["blockstun_frames"],
                        declared["hitstop_frames"],
                        declared["chip_percent"],
                        0,
                        declared["pushback_px"],
                        declared["hitbox"]["x"],
                        declared["hitbox"]["y"],
                        declared["hitbox"]["width"],
                        declared["hitbox"]["height"],
                    )
                    self.assertEqual(compiled, expected)

    def test_unknown_fields_and_wrong_frame_rate_are_rejected(self) -> None:
        invalid = json.loads(json.dumps(self.roster))
        invalid["kernel_pointer"] = "0xDEADBEEF"
        self.assertTrue(list(self.validator.iter_errors(invalid)))

        invalid = json.loads(json.dumps(self.roster))
        invalid["match_profile"]["frame_rate_hz"] = 59
        self.assertTrue(list(self.validator.iter_errors(invalid)))


if __name__ == "__main__":
    unittest.main()
