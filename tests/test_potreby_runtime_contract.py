from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "projects" / "potreby"


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class PotrebyRuntimeContractTests(unittest.TestCase):
    def test_asset_manifest_is_strict_and_matches_all_fifteen_fighters(self) -> None:
        manifest = read_json(PROJECT / "assets" / "assets.v1.json")
        schema = read_json(PROJECT / "schemas" / "assets.v1.schema.json")
        roster = read_json(PROJECT / "data" / "fighters.v1.json")
        Draft202012Validator.check_schema(schema)
        Draft202012Validator(schema).validate(manifest)
        self.assertEqual({x["key"] for x in manifest["sprites"]}, {x["sprite_key"] for x in roster["fighters"]})
        self.assertEqual(len(manifest["sprites"]), 15)
        self.assertEqual({x["fighter_id"] for x in manifest["sprites"]}, {x["id"] for x in roster["fighters"]})
        self.assertTrue(all(x["status"] == "ready" for x in manifest["sprites"]))
        self.assertEqual({x["atlas"] for x in manifest["sprites"]}, {f"fighters/{x[chr(105)+chr(100)]}.svg" for x in roster["fighters"]})
        self.assertTrue(all(x["frame"]["frame_count"] == 64 for x in manifest["sprites"]))
        self.assertTrue(all(x["frame"]["columns"] == 8 and x["frame"]["rows"] == 8 for x in manifest["sprites"]))
        self.assertEqual(manifest["animation_contract"]["total_frames"], 960)
        self.assertEqual(manifest["animation_contract"]["multiplier"], 4)
        self.assertTrue(all(set(x["animations"]) == {"idle","walk","punch","kick","guard","hit","special"} for x in manifest["sprites"]))

    def test_dak_manifest_registers_only_the_verified_replay_handler(self) -> None:
        manifest = read_json(PROJECT / "os" / "app.manifest.v1.json")
        schema = read_json(PROJECT / "os" / "app.manifest.v1.schema.json")
        Draft202012Validator.check_schema(schema)
        Draft202012Validator(schema).validate(manifest)
        self.assertEqual(manifest["schema"], "dak.game-module-manifest.v1")
        self.assertEqual(manifest["file_associations"], [{"extension": ".rpl", "operation": "replay.load"}])
        self.assertEqual(manifest["updates"]["integrity"], "sha256")
        self.assertTrue(manifest["updates"]["rollback"])
        self.assertFalse(manifest["scheduling"]["elevate_privileges"])

    def test_dak_app_manifests_use_the_exact_fifteen_fighter_roster(self) -> None:
        expected = [
            "ivan", "mora", "kurt", "vita", "r01", "blop", "shadow", "skech",
            "vera", "leya", "marta", "nika", "boris", "max", "shcherbaty",
        ]
        app = read_json(PROJECT / "duckos.app.v1.json")
        integration = read_json(PROJECT / "integration" / "app.manifest.json")
        self.assertEqual(app["schema"], "dakos.app.v1")
        self.assertEqual(app["capabilities"]["roster"], 15)
        self.assertEqual(app["capabilities"]["selectable_fighters"], expected)
        self.assertEqual(integration["app_id"], "org.dak.potreby")
        self.assertEqual(integration["roster"], expected)
        self.assertIn("%DAK_APPS%", integration["working_dir"])
        self.assertIn("%DAK_USER_DATA%", integration["data_dir"])

    def test_unimplemented_mod_and_palette_importers_are_not_advertised(self) -> None:
        extensions = {x["extension"] for x in read_json(PROJECT / "os" / "app.manifest.v1.json")["file_associations"]}
        self.assertEqual(extensions, {".rpl"})


if __name__ == "__main__":
    unittest.main()
