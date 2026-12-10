from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator


ROOT = Path(__file__).resolve().parents[1]
SCHEMA = ROOT / "schemas" / "dak.game-engine-subsystems.v1.schema.json"
MANIFEST = ROOT / "contracts" / "game-engine" / "subsystems.v1.json"


class GameEngineSubsystemManifestTests(unittest.TestCase):
    def setUp(self) -> None:
        self.schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        self.manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        self.validator = Draft202012Validator(self.schema)

    def test_canonical_manifest_matches_schema(self) -> None:
        self.assertEqual(list(self.validator.iter_errors(self.manifest)), [])
        self.assertEqual(self.manifest["maturity"], "partial_vertical_slices")

    def test_unverified_device_backend_cannot_be_promoted_by_metadata(self) -> None:
        changed = json.loads(json.dumps(self.manifest))
        changed["safety"]["no_unverified_hardware_backend"] = False
        self.assertTrue(list(self.validator.iter_errors(changed)))

    def test_unknown_subsystem_fields_are_rejected(self) -> None:
        changed = json.loads(json.dumps(self.manifest))
        changed["subsystems"]["gpu_driver"] = "implemented"
        self.assertTrue(list(self.validator.iter_errors(changed)))

    def test_physics_and_spatial_audio_limits_are_fixed_contract_values(self) -> None:
        self.assertEqual(self.manifest["limits"]["physics2d_max_bodies"], 256)
        self.assertEqual(self.manifest["limits"]["spatial_audio_max_voices"], 128)


if __name__ == "__main__":
    unittest.main()
