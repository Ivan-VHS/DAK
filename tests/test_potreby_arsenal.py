from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects" / "potreby"

class PotrebyArsenalTests(unittest.TestCase):
    def test_forty_technique_catalogue_is_shared_by_fifteen(self) -> None:
        roster=json.loads((PROJECT / "data/fighters.v1.json").read_text(encoding="utf-8"))
        arsenal=json.loads((PROJECT / "data/arsenal.v1.json").read_text(encoding="utf-8"))
        ids={item["id"] for item in arsenal["techniques"]}
        source_ids={item["id"] for item in arsenal["sources"]}
        self.assertEqual(len(ids),40)
        self.assertEqual(len(source_ids),40)
        self.assertEqual(ids,source_ids)
        self.assertEqual(len(roster["fighters"]),15)
        for fighter in roster["fighters"]:
            with self.subTest(fighter=fighter["id"]):
                self.assertEqual({x["technique_id"] for x in fighter["technique_inheritance"]["techniques"]},ids)
        self.assertFalse(arsenal["policy"]["pairings_or_duos"])
        self.assertTrue(arsenal["policy"]["source_profiles_are_not_selectable_slots"])

if __name__ == "__main__":
    unittest.main()
