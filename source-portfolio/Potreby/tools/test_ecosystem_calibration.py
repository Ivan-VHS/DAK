from __future__ import annotations

import copy
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import validate_ecosystem_calibration as calibration


class EcosystemCalibrationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.data = calibration.load_manifest()

    def test_current_eight_repository_snapshot_is_valid(self) -> None:
        calibration.validate(self.data)

    def test_rejects_missing_peer_repository(self) -> None:
        changed = copy.deepcopy(self.data)
        changed["repositories"] = [r for r in changed["repositories"] if r["name"] != "DAK"]
        with self.assertRaisesRegex(ValueError, "all eight peer repositories"):
            calibration.validate(changed)

    def test_rejects_audio_production_module_import(self) -> None:
        changed = copy.deepcopy(self.data)
        changed["policy"]["allow_audio_production_modules"] = True
        with self.assertRaisesRegex(ValueError, "audio-production modules"):
            calibration.validate(changed)

    def test_rejects_unpinned_repository_revision(self) -> None:
        changed = copy.deepcopy(self.data)
        changed["repositories"][0]["source_revision"]["sha"] = "main"
        with self.assertRaisesRegex(ValueError, "invalid pinned Git object ID"):
            calibration.validate(changed)

    def test_rejects_dak_certification_claim_without_platform_evidence(self) -> None:
        changed = copy.deepcopy(self.data)
        changed["policy"]["dak_desktop_certification_claimed"] = True
        with self.assertRaisesRegex(ValueError, "must not claim DAK certification"):
            calibration.validate(changed)


if __name__ == "__main__":
    unittest.main()
