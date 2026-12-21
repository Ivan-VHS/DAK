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

    def test_potreby_keeps_the_canonical_ivan_and_mora_scope(self) -> None:
        game = next(item for item in self.catalogue["games"] if item["id"] == "potreby")
        self.assertIn("Ивана и Моры", game["summary"])
        self.assertIn("Иван и Мора", game["summary"])

    def test_planned_orbital_breach_has_no_fake_source_or_launch_target(self) -> None:
        game = next(item for item in self.catalogue["games"] if item["id"] == "orbital-breach")
        self.assertEqual(game["status"], "planned")
        self.assertIsNone(game["source_url"])
        self.assertIsNone(game["tracking_url"])
        self.assertFalse(game["launchable"])


if __name__ == "__main__":
    unittest.main()
