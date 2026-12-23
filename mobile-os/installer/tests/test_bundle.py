from __future__ import annotations

import base64
import hashlib
import json
import tempfile
import unittest
import zipfile
from pathlib import Path

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

from bundle import BundleError, verify_bundle


class BundleVerificationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.private_key = Ed25519PrivateKey.generate()
        public_key = self.private_key.public_key().public_bytes(
            encoding=serialization.Encoding.Raw,
            format=serialization.PublicFormat.Raw,
        )
        self.trust_store = self.root / "trusted-keys.v1.json"
        self.trust_store.write_text(json.dumps({
            "contract": "dak-anthem.trusted-keys.v1",
            "version": 1,
            "keys": [{"id": "test-release-key", "public_key_ed25519": base64.b64encode(public_key).decode("ascii")}],
        }), encoding="utf-8")
        self.payload = b"fake image bytes for signature and digest tests"
        self.manifest = {
            "contract": "dak-anthem.os-bundle.v1",
            "version": 1,
            "product": "DAK ANTHEM",
            "release": "test-0.1",
            "device_codename": "example-phone",
            "soc": "example-soc",
            "install_mode": "dual_boot",
            "partition_images": [{
                "partition": "boot",
                "path": "images/boot.img",
                "sha256": hashlib.sha256(self.payload).hexdigest(),
                "size": len(self.payload),
            }],
        }
        self.bundle_path = self.root / "test.dakbundle"
        self._write_bundle()

    def tearDown(self) -> None:
        self.temp.cleanup()

    def _write_bundle(self, *, signature_override: bytes | None = None, payload: bytes | None = None,
                      manifest_override: bytes | None = None, extra: tuple[str, bytes] | None = None) -> None:
        manifest_raw = manifest_override or json.dumps(self.manifest, separators=(",", ":")).encode("utf-8")
        signature = signature_override or self.private_key.sign(manifest_raw)
        signature_json = json.dumps({
            "key_id": "test-release-key",
            "signature_ed25519": base64.b64encode(signature).decode("ascii"),
        }).encode("utf-8")
        with zipfile.ZipFile(self.bundle_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr("manifest.json", manifest_raw)
            archive.writestr("manifest.sig", signature_json)
            archive.writestr("images/boot.img", payload if payload is not None else self.payload)
            if extra:
                archive.writestr(extra[0], extra[1])

    def test_accepts_trusted_bundle(self) -> None:
        bundle = verify_bundle(str(self.bundle_path), str(self.trust_store))
        self.assertEqual(bundle.device_codename, "example-phone")
        self.assertEqual(bundle.images[0].partition, "boot")

    def test_rejects_tampered_manifest(self) -> None:
        changed = dict(self.manifest)
        changed["release"] = "tampered"
        raw = json.dumps(changed, separators=(",", ":")).encode("utf-8")
        original_raw = json.dumps(self.manifest, separators=(",", ":")).encode("utf-8")
        stale_signature = self.private_key.sign(original_raw)
        self._write_bundle(signature_override=stale_signature, manifest_override=raw)
        with self.assertRaisesRegex(BundleError, "signature verification failed"):
            verify_bundle(str(self.bundle_path), str(self.trust_store))

    def test_rejects_payload_hash_mismatch(self) -> None:
        self._write_bundle(payload=b"X" * len(self.payload))
        with self.assertRaisesRegex(BundleError, "SHA-256 mismatch"):
            verify_bundle(str(self.bundle_path), str(self.trust_store))

    def test_rejects_path_traversal(self) -> None:
        self._write_bundle(extra=("../outside.txt", b"no"))
        with self.assertRaisesRegex(BundleError, "Unsafe archive path"):
            verify_bundle(str(self.bundle_path), str(self.trust_store))

    def test_rejects_unreferenced_files(self) -> None:
        self._write_bundle(extra=("images/extra.img", b"unexpected"))
        with self.assertRaisesRegex(BundleError, "unreferenced files"):
            verify_bundle(str(self.bundle_path), str(self.trust_store))

    def test_rejects_empty_trust_store(self) -> None:
        empty = self.root / "empty-trust.json"
        empty.write_text(json.dumps({"contract": "dak-anthem.trusted-keys.v1", "version": 1, "keys": []}), encoding="utf-8")
        with self.assertRaisesRegex(BundleError, "No release signing keys"):
            verify_bundle(str(self.bundle_path), str(empty))


if __name__ == "__main__":
    unittest.main()
