from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]
CATALOGUE_PATH = ROOT / "catalogs" / "games.v1.json"
SCHEMA_PATH = ROOT / "schemas" / "dak.game-catalog.v1.schema.json"


class GameCatalogueTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalogue = json.loads(CATALOGUE_PATH.read_text(encoding="utf-8"))
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema, format_checker=FormatChecker())

    def test_catalogue_matches_its_versioned_schema(self) -> None:
        self.validator.validate(self.catalogue)

    def test_all_known_games_are_registered_once(self) -> None:
        games = self.catalogue["games"]
        ids = [game["id"] for game in games]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(
            set(ids),
            {
                "potreby",
                "pendulum-latch-dx",
                "phase-shift-dx",
                "pulse-vault-dx",
                "ponble",
                "orbital-breach",
            },
        )

    def test_no_unverified_game_is_advertised_as_playable(self) -> None:
        for game in self.catalogue["games"]:
            self.assertFalse(game["launchable"], game["id"])
            self.assertIn(game["status"], {"in_review", "external_pending", "planned"})

    def test_potreby_metadata_matches_merged_v0_6_release_scope(self) -> None:
        game = next(item for item in self.catalogue["games"] if item["id"] == "potreby")
        self.assertIn("15 бойцов", game["summary"])
        self.assertIn("9 арен", game["summary"])
        self.assertIn("8 яче", game["summary"])
        self.assertIn("/projects/potreby", game["source_url"])
        self.assertFalse(game["launchable"])

    def test_arcade_dx_pack_is_registered_but_not_claimed_native(self) -> None:
        for game_id in ("pendulum-latch-dx", "phase-shift-dx", "pulse-vault-dx"):
            game = next(item for item in self.catalogue["games"] if item["id"] == game_id)
            self.assertEqual(game["status"], "in_review")
            self.assertIn("ARCADE1B_DX_INTEGRATION.md", game["source_url"])
            self.assertIn("внешним", game["summary"])
            self.assertFalse(game["launchable"])

    def test_ponble_keeps_its_external_host_boundary(self) -> None:
        game = next(item for item in self.catalogue["games"] if item["id"] == "ponble")
        self.assertEqual(game["status"], "external_pending")
        self.assertIn("/projects/ponble", game["source_url"])
        self.assertIn("не запускает", game["summary"])
        self.assertFalse(game["launchable"])

    def test_orbital_breach_is_not_misreported_as_a_missing_concept(self) -> None:
        game = next(item for item in self.catalogue["games"] if item["id"] == "orbital-breach")
        self.assertEqual(game["status"], "in_review")
        self.assertIn("/projects/orbital-breach", game["source_url"])
        self.assertIsNone(game["tracking_url"])
        self.assertIn("headless core tests", game["summary"])
        self.assertFalse(game["launchable"])


if __name__ == "__main__":
    unittest.main()
