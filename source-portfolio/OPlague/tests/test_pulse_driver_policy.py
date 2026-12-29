from __future__ import annotations

import unittest

from tools.pulse_driver_policy import (
    MAX_ENTRIES,
    MAX_FILE_BYTES,
    MAX_MANIFEST_BYTES,
    MAX_TOTAL_BYTES,
    POLICY_SCHEMA,
    PulsePolicyError,
    validate_policy,
)


def policy() -> dict[str, object]:
    return {
        "schema": POLICY_SCHEMA,
        "profile_id": "local-inspection",
        "target": "inspection_only",
        "capabilities": [
            "device.identity.read",
            "device.status.read",
            "driver.package.inspect",
            "driver.package.hash",
        ],
        "device_ids": [r"PCI\VEN_1234&DEV_5678"],
        "budgets": {
            "max_manifest_bytes": MAX_MANIFEST_BYTES,
            "max_entries": MAX_ENTRIES,
            "max_file_bytes": MAX_FILE_BYTES,
            "max_total_bytes": MAX_TOTAL_BYTES,
        },
        "network": False,
        "side_effects": {
            "install": False,
            "remove": False,
            "load": False,
            "unload": False,
            "extract": False,
            "firmware_write": False,
            "network": False,
        },
    }


class PulseDriverPolicyTests(unittest.TestCase):
    def test_read_only_capability_and_exact_device_are_allowed(self) -> None:
        admitted = validate_policy(policy())
        admitted.authorize("device.identity.read", device_id=r"PCI\VEN_1234&DEV_5678")
        admitted.authorize("driver.package.hash")
        self.assertEqual(admitted.max_entries, MAX_ENTRIES)

    def test_device_wildcard_is_rejected(self) -> None:
        raw = policy()
        raw["device_ids"] = ["*"]
        with self.assertRaisesRegex(PulsePolicyError, "wildcards"):
            validate_policy(raw)

    def test_unlisted_device_is_rejected(self) -> None:
        admitted = validate_policy(policy())
        with self.assertRaisesRegex(PulsePolicyError, "exact allowlisted"):
            admitted.authorize("device.identity.read", device_id=r"PCI\VEN_9999&DEV_0001")

    def test_privileged_and_unknown_capabilities_are_rejected(self) -> None:
        raw = policy()
        raw["capabilities"] = ["device.identity.read", "driver.write"]
        with self.assertRaisesRegex(PulsePolicyError, "privileged"):
            validate_policy(raw)

    def test_physical_target_and_network_are_rejected(self) -> None:
        raw = policy()
        raw["target"] = "physical"
        with self.assertRaisesRegex(PulsePolicyError, "inspection_only"):
            validate_policy(raw)
        raw = policy()
        raw["network"] = True
        with self.assertRaisesRegex(PulsePolicyError, "network access"):
            validate_policy(raw)

    def test_all_side_effects_must_be_explicitly_denied(self) -> None:
        raw = policy()
        raw["side_effects"]["load"] = True
        with self.assertRaisesRegex(PulsePolicyError, "effects are denied"):
            validate_policy(raw)

    def test_resource_limits_cannot_exceed_udrv_contract(self) -> None:
        raw = policy()
        raw["budgets"]["max_file_bytes"] = MAX_FILE_BYTES + 1
        with self.assertRaisesRegex(PulsePolicyError, "max_file_bytes"):
            validate_policy(raw)

    def test_bool_is_not_an_integer_budget(self) -> None:
        raw = policy()
        raw["budgets"]["max_entries"] = True
        with self.assertRaisesRegex(PulsePolicyError, "must be an integer"):
            validate_policy(raw)

    def test_unknown_keys_fail_closed(self) -> None:
        raw = policy()
        raw["execute"] = False
        with self.assertRaisesRegex(PulsePolicyError, "keys mismatch"):
            validate_policy(raw)


if __name__ == "__main__":
    unittest.main()
