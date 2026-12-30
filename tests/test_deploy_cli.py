from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from dak.deploy.cli import DeployError, detect_host, load_profiles, make_plan, validate_manifest, verify_file


class DeployCliTests(unittest.TestCase):
    def setUp(self) -> None:
        self.profiles = load_profiles()

    def test_target_catalog_has_no_implicitly_writable_profile(self) -> None:
        for target in self.profiles.values():
            self.assertNotIn("write-media", target["actions"])
            self.assertNotIn("install", target["actions"])
            self.assertNotIn("flash", target["actions"])

    def test_pc_plan_is_download_and_verify_only(self) -> None:
        plan = make_plan("dak", "pc-uefi-x86_64", self.profiles)
        self.assertEqual(plan["status"], "experimental-download-only")
        self.assertFalse(plan["write_media_allowed"])
        self.assertFalse(plan["install_allowed"])

    def test_ios_is_blocked(self) -> None:
        plan = make_plan("dak-anthem", "ios-arm64", self.profiles)
        self.assertEqual(plan["status"], "blocked")
        self.assertEqual(plan["allowed_actions"], ["inspect"])

    def test_unknown_target_fails_closed(self) -> None:
        with self.assertRaises(DeployError):
            make_plan("dak", "any-phone", self.profiles)

    def test_invalid_product_is_rejected(self) -> None:
        with self.assertRaises(DeployError):
            make_plan("other-os", "pc-uefi-x86_64", self.profiles)

    def test_manifest_must_match_product_target_and_source(self) -> None:
        profile = self.profiles["pc-uefi-x86_64"]
        manifest = {
            "schema": "dak.deploy.manifest.v1",
            "publisher": "Ivan-VHS",
            "key_id": "dak-release-2026",
            "product_id": "dak",
            "version": "v1.0.0",
            "source_commit": "a" * 40,
            "target": {"id": profile["id"], "architecture": profile["architecture"], "boot_protocol": profile["boot_protocol"]},
            "artifact": {"name": "DAK-x86_64.iso", "format": "iso", "sha256": "b" * 64, "size_bytes": 4096},
        }
        self.assertEqual(validate_manifest(manifest, product="dak", target_id="pc-uefi-x86_64", release_tag="v1.0.0", profiles=self.profiles), manifest)
        manifest["source_commit"] = "main"
        with self.assertRaises(DeployError):
            validate_manifest(manifest, product="dak", target_id="pc-uefi-x86_64", release_tag="v1.0.0", profiles=self.profiles)

    def test_manifest_refuses_blocked_ios_target(self) -> None:
        manifest = {
            "schema": "dak.deploy.manifest.v1", "publisher": "Ivan-VHS", "key_id": "dak-release-2026",
            "product_id": "dak-anthem", "version": "v1.0.0", "source_commit": "a" * 40,
            "target": {"id": "ios-arm64", "architecture": "arm64", "boot_protocol": "apple-secure-boot"},
            "artifact": {"name": "DAK-Anthem.ipa", "format": "zip", "sha256": "b" * 64, "size_bytes": 4096},
        }
        with self.assertRaises(DeployError):
            validate_manifest(manifest, product="dak-anthem", target_id="ios-arm64", release_tag="v1.0.0", profiles=self.profiles)

    def test_sha256_verification(self) -> None:
        payload = b"DAK deploy smoke fixture\n"
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "fixture.img"
            image.write_bytes(payload)
            result = verify_file(image, hashlib.sha256(payload).hexdigest())
        self.assertTrue(result["matches"])
        self.assertEqual(result["size_bytes"], len(payload))

    def test_host_detection_returns_required_fields(self) -> None:
        host = detect_host()
        self.assertEqual(set(host), {"os", "architecture", "target"})
        self.assertEqual(host["target"], f"{host['os']}-{host['architecture']}")


if __name__ == "__main__":
    unittest.main()
