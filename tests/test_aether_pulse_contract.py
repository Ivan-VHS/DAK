from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "aether-pulse.profile.v1.schema.json"
PROFILE_PATH = ROOT / "contracts" / "aether-pulse.profile.v1.json"


class AetherPulseProfileContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))
        cls.profile = json.loads(PROFILE_PATH.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_default_profile_is_disabled_and_local_only(self) -> None:
        self.validator.validate(self.profile)
        self.assertFalse(self.profile["enabled"])
        self.assertFalse(self.profile["sync"]["enabled"])
        self.assertEqual(self.profile["policy"]["default_mode"], "observe_only")
        self.assertEqual(self.profile["retention"]["default_persistence"], "memory_only")
        self.assertFalse(self.profile["release"]["artifacts_verified"])
        self.assertEqual(self.profile["release"]["state"], "architecture-only")

    def test_sampling_below_one_second_is_rejected(self) -> None:
        invalid = copy.deepcopy(self.profile)
        invalid["sample_interval_ms"] = 999
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_excluded_signal_set_is_fixed(self) -> None:
        invalid = copy.deepcopy(self.profile)
        invalid["collection"]["excluded_signals"].remove("wifi_csi")
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_kernel_and_global_policy_effects_are_prohibited(self) -> None:
        self.assertIn("kernel_driver_installation", self.profile["policy"]["prohibited_actions"])
        self.assertIn("global_scheduler_policy", self.profile["policy"]["prohibited_actions"])
        self.assertEqual(
            self.profile["policy"]["automatic_scope"],
            "aether_pulse_owned_worker_threads_only",
        )

    def test_sync_requires_dual_consent_and_forbids_0rtt_mutations(self) -> None:
        self.assertTrue(self.profile["sync"]["bilateral_consent"])
        self.assertTrue(self.profile["sync"]["authenticated_peer_required"])
        self.assertFalse(self.profile["sync"]["state_changing_0rtt"])
        self.assertEqual(self.profile["sync"]["protocol"], "dak.rmsp.sync.v1")


if __name__ == "__main__":
    unittest.main()
