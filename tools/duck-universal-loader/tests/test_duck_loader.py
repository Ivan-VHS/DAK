import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import duck_loader as loader


class LoaderTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        payload = b"Duck test package bytes\n"
        (self.root / "duck-test.bin").write_bytes(payload)
        self.manifest = {
            "schema_version": 1,
            "product": "Duck",
            "bundle_version": "test-1",
            "images": [{
                "name": "test-image",
                "file": "duck-test.bin",
                "platform": "linux",
                "arch": "x86_64",
                "download_url": "https://downloads.example.invalid/duck-test.bin",
                "size_bytes": len(payload),
                "sha256": hashlib.sha256(payload).hexdigest(),
                "target_id": "download-only-host",
                "partition": "download-only",
                "slot_policy": "host-package-no-device-write",
                "required_for_dry_run": True,
            }],
            "provenance": {
                "build_origin": "unit-test",
                "tool_version": "test",
                "security_class": "UNSIGNED_DEV_ONLY",
                "sbom": {
                    "format": "Duck-SBOM-v1",
                    "generated_utc": "2026-12-23T18:00:00Z",
                    "artifacts": [{
                        "name": "test-image",
                        "build_origin": "unit-test",
                        "tool_version": "test",
                        "license_classification": "UNSIGNED_DEV_ONLY",
                    }],
                },
            },
        }

    def tearDown(self):
        self.temp.cleanup()

    def test_valid_manifest_and_payload(self):
        names = loader.verify_files(self.manifest, self.root, "Duck")
        self.assertEqual(names, ["test-image"])

    def test_truncated_payload_rejected(self):
        (self.root / "duck-test.bin").write_bytes(b"short")
        with self.assertRaises(loader.LoaderError) as caught:
            loader.verify_files(self.manifest, self.root)
        self.assertEqual(caught.exception.code, "E_SIZE_MISMATCH")

    def test_hash_mismatch_rejected(self):
        (self.root / "duck-test.bin").write_bytes(b"Duck changed package bytes\n")
        self.manifest["images"][0]["size_bytes"] = (self.root / "duck-test.bin").stat().st_size
        with self.assertRaises(loader.LoaderError) as caught:
            loader.verify_files(self.manifest, self.root)
        self.assertEqual(caught.exception.code, "E_HASH_MISMATCH")

    def test_path_traversal_rejected(self):
        self.manifest["images"][0]["file"] = "../outside.bin"
        with self.assertRaises(loader.LoaderError) as caught:
            loader.validate_manifest(self.manifest)
        self.assertEqual(caught.exception.code, "E_MANIFEST_INVALID")

    def test_uppercase_hash_rejected(self):
        self.manifest["images"][0]["sha256"] = self.manifest["images"][0]["sha256"].upper()
        with self.assertRaises(loader.LoaderError) as caught:
            loader.validate_manifest(self.manifest)
        self.assertEqual(caught.exception.code, "E_MANIFEST_INVALID")

    def test_duplicate_json_keys_rejected(self):
        p = self.root / "duplicate.json"
        p.write_text('{"schema_version":1,"schema_version":1}', encoding="utf-8")
        with self.assertRaises(loader.LoaderError) as caught:
            loader.read_json(p)
        self.assertEqual(caught.exception.code, "E_MANIFEST_INVALID")

    def test_https_only(self):
        with self.assertRaises(loader.LoaderError) as caught:
            loader.validate_https_url("http://example.com/manifest.json", "url")
        self.assertEqual(caught.exception.code, "E_SOURCE_INVALID")

    def test_ios_or_unknown_profile_never_implicitly_supported(self):
        matrix = self.root / "matrix.json"
        matrix.write_text(json.dumps({"schema_version": 1, "profiles": []}), encoding="utf-8")
        report = loader.run_plan(self.manifest, self.root, matrix, "iphone-unknown", "dry_run")
        self.assertEqual(report["error_code"], "E_UNLISTED_TARGET")
        self.assertEqual(report["device_mutations"], 0)

    def test_staged_dev_is_blocked_even_on_allowlisted_download_only_profile(self):
        matrix = Path(__file__).resolve().parents[1] / "config" / "target_matrix.example.json"
        report = loader.run_plan(self.manifest, self.root, matrix, "download-only-host", "staged_dev")
        self.assertEqual(report["error_code"], "E_LOCKED_CHAIN")
        self.assertEqual(report["device_mutations"], 0)

    def test_dry_run_passes_download_only_profile(self):
        matrix = Path(__file__).resolve().parents[1] / "config" / "target_matrix.example.json"
        report = loader.run_plan(self.manifest, self.root, matrix, "download-only-host", "dry_run")
        self.assertEqual(report["error_code"], "E_OK")
        self.assertEqual(report["device_mutations"], 0)


if __name__ == "__main__":
    unittest.main()
