from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from bringup import (
    BringupError,
    append_audit_record,
    load_json_object,
    load_profile,
    make_dry_run_plan,
    validate_bundle,
    validate_device_facts,
)


DEVICE = {
    "vendor": "Fixture Labs",
    "model": "Fixture Phone One",
    "codename": "fixture-one",
    "board_revision": "rev-a",
    "soc_vendor": "Fixture Silicon",
    "soc_model": "FS-1",
    "soc_revision": "r1",
}


class BringupTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "images").mkdir()
        image = b"DAK ANTHEM fixture image; not bootable"
        (self.root / "images" / "boot.img").write_bytes(image)

        self.profile = {
            "id": "fixture-phone-one-rev-a",
            "status": "test-only",
            "manifest_public_key_sha256": None,
            "device": DEVICE,
            "boot": {
                "requires_unlocked": True,
                "min_battery_percent": 50,
                "recovery_required": True,
                "rollback_floor": 2,
            },
            "partitions": {
                "boot": {"capacity_bytes": 1024 * 1024},
                "vendor_boot": {"capacity_bytes": 2 * 1024 * 1024},
            },
        }
        self.profiles_path = self.root / "profiles.json"
        self.write_json(self.profiles_path, {
            "schema_version": "1.0",
            "profiles": [self.profile],
        })

        self.manifest_path = self.root / "manifest.json"
        self.write_json(self.manifest_path, {
            "schema_version": "1.0",
            "product": "DAK ANTHEM",
            "build_id": "fixture-build-0001",
            "target_profile_id": self.profile["id"],
            "rollback_index": 2,
            "images": [{
                "partition": "boot",
                "file": "images/boot.img",
                "size_bytes": len(image),
                "sha256": hashlib.sha256(image).hexdigest(),
                "order": 10,
            }],
        })

        self.facts_path = self.root / "device-facts.json"
        self.write_json(self.facts_path, {
            "schema_version": "1.0",
            "device": DEVICE,
            "bootloader": {"state": "unlocked"},
            "rollback_floor": 2,
            "battery_percent": 85,
            "recovery_available": True,
            "transport": "usb",
        })

    def tearDown(self) -> None:
        self.temp.cleanup()

    @staticmethod
    def write_json(path: Path, value: dict) -> None:
        path.write_text(json.dumps(value, indent=2), encoding="utf-8")

    def profile_for_test(self) -> dict:
        return load_profile(self.profiles_path, self.profile["id"], allow_test_profile=True)

    def test_test_profile_requires_explicit_flag(self) -> None:
        with self.assertRaisesRegex(BringupError, "test_only_profile"):
            load_profile(self.profiles_path, self.profile["id"])
        profile = self.profile_for_test()
        self.assertEqual(profile["status"], "test-only")

    def test_empty_production_registry_refuses_every_device(self) -> None:
        empty = self.root / "empty-profiles.json"
        self.write_json(empty, {"schema_version": "1.0", "profiles": []})
        with self.assertRaisesRegex(BringupError, "device_profile_not_allowlisted"):
            load_profile(empty, self.profile["id"])

    def test_exact_bundle_hash_and_size_are_verified(self) -> None:
        profile = self.profile_for_test()
        summary = validate_bundle(self.manifest_path, profile)
        self.assertEqual(summary["build_id"], "fixture-build-0001")
        self.assertEqual(summary["images"][0]["partition"], "boot")
        self.assertEqual(len(summary["manifest_sha256"]), 64)

        (self.root / "images" / "boot.img").write_bytes(b"tampered")
        with self.assertRaisesRegex(BringupError, "image_size_mismatch"):
            validate_bundle(self.manifest_path, profile)

    def test_path_traversal_and_protected_partitions_are_rejected(self) -> None:
        profile = self.profile_for_test()
        manifest = json.loads(self.manifest_path.read_text(encoding="utf-8"))
        manifest["images"][0]["file"] = "../outside.img"
        self.write_json(self.manifest_path, manifest)
        with self.assertRaisesRegex(BringupError, "safe_relative_path"):
            validate_bundle(self.manifest_path, profile)

        manifest["images"][0]["file"] = "images/boot.img"
        manifest["images"][0]["partition"] = "persist"
        self.write_json(self.manifest_path, manifest)
        with self.assertRaisesRegex(BringupError, "protected_partition"):
            validate_bundle(self.manifest_path, profile)

    def test_preflight_rejects_mismatch_lock_low_power_and_rollback(self) -> None:
        profile = self.profile_for_test()
        bundle = validate_bundle(self.manifest_path, profile)

        facts = json.loads(self.facts_path.read_text(encoding="utf-8"))
        facts["device"]["board_revision"] = "rev-b"
        self.write_json(self.facts_path, facts)
        with self.assertRaisesRegex(BringupError, "device_identity_mismatch"):
            validate_device_facts(self.facts_path, profile, bundle)

        facts["device"] = DEVICE
        facts["bootloader"]["state"] = "locked"
        self.write_json(self.facts_path, facts)
        with self.assertRaisesRegex(BringupError, "bootloader_not_verified_unlocked"):
            validate_device_facts(self.facts_path, profile, bundle)

        facts["bootloader"]["state"] = "unlocked"
        facts["battery_percent"] = 20
        self.write_json(self.facts_path, facts)
        with self.assertRaisesRegex(BringupError, "battery_below"):
            validate_device_facts(self.facts_path, profile, bundle)

        facts["battery_percent"] = 85
        facts["rollback_floor"] = 3
        self.write_json(self.facts_path, facts)
        with self.assertRaisesRegex(BringupError, "anti_rollback"):
            validate_device_facts(self.facts_path, profile, bundle)

    def test_dry_run_never_claims_or_performs_device_writes(self) -> None:
        profile = self.profile_for_test()
        bundle = validate_bundle(self.manifest_path, profile)
        device_check = validate_device_facts(self.facts_path, profile, bundle)
        plan = make_dry_run_plan(bundle, device_check)
        self.assertFalse(plan["writes_performed"])
        self.assertFalse(plan["flash_commands_generated"])
        self.assertFalse(plan["protected_storage_touched"])
        self.assertFalse(plan["manifest_signature_verified"])

        audit_path = self.root / "out" / "audit.jsonl"
        saved_path = append_audit_record(audit_path, bundle, plan)
        self.assertTrue(Path(saved_path).is_file())
        event = json.loads(audit_path.read_text(encoding="utf-8").strip())
        self.assertEqual(event["event"], "dak_anthem_mobile_dry_run")
        self.assertFalse(event["writes_performed"])
        self.assertNotIn("serial", event)

    def test_supported_profile_requires_a_pinned_detached_signature(self) -> None:
        production = dict(self.profile)
        production["status"] = "supported"
        production["manifest_public_key_sha256"] = "0" * 64
        self.write_json(self.profiles_path, {
            "schema_version": "1.0",
            "profiles": [production],
        })
        profile = load_profile(self.profiles_path, production["id"])
        with self.assertRaisesRegex(BringupError, "manifest_signature_and_public_key_required"):
            validate_bundle(self.manifest_path, profile)

    def test_duplicate_json_keys_are_rejected(self) -> None:
        duplicate = self.root / "duplicate.json"
        duplicate.write_text('{"schema_version":"1.0","schema_version":"2.0"}', encoding="utf-8")
        with self.assertRaisesRegex(BringupError, "duplicate_key"):
            load_json_object(duplicate)


if __name__ == "__main__":
    unittest.main()
