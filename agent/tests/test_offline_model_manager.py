from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from offline_model_manager import OfflineAIError, hardware_report, scan_models, verify_catalog, write_catalog


class OfflineModelManagerTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.models = self.root / "models"
        self.models.mkdir()

    def tearDown(self):
        self.temporary.cleanup()

    def test_scan_creates_hash_pinned_review_only_catalog(self):
        weights = self.models / "tiny-model.gguf"
        weights.write_bytes(b"local test weights")
        catalog = scan_models(self.models, context_size=512, max_output_tokens=128)
        self.assertEqual(catalog["inventory"]["files_found"], 1)
        entry = catalog["models"][0]
        self.assertEqual(entry["path"], "tiny-model.gguf")
        self.assertEqual(entry["sha256"], hashlib.sha256(weights.read_bytes()).hexdigest())
        self.assertFalse(entry["license_accepted"])
        self.assertFalse(catalog["inventory"]["model_loading_performed"])
        self.assertFalse(catalog["inventory"]["network_access_performed"])

    def test_scan_ignores_symlinked_weights_and_non_gguf_files(self):
        (self.models / "readme.txt").write_text("not a model", encoding="utf-8")
        real = self.models / "valid.gguf"
        real.write_bytes(b"valid")
        try:
            (self.models / "linked.gguf").symlink_to(real)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are not available on this platform")
        self.assertEqual(scan_models(self.models)["inventory"]["files_found"], 1)

    def test_write_catalog_emits_only_schema_fields_and_rejects_symlink(self):
        document = scan_models(self.models)
        output = self.root / "catalog.json"
        write_catalog(output, document)
        saved = json.loads(output.read_text(encoding="utf-8"))
        self.assertEqual(saved["schema"], document["schema"])
        self.assertNotIn("inventory", saved)
        link = self.root / "catalog-link.json"
        try:
            link.symlink_to(output)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are not available on this platform")
        with self.assertRaisesRegex(OfflineAIError, "symlink"):
            write_catalog(link, document)

    def test_verify_rejects_unaccepted_license_without_loading_weights(self):
        (self.models / "tiny.gguf").write_bytes(b"local test weights")
        document = scan_models(self.models, context_size=512, max_output_tokens=128)
        catalog = self.root / "catalog.json"
        write_catalog(catalog, document)
        result = verify_catalog(catalog, self.models)
        self.assertEqual(result["verified_count"], 0)
        self.assertEqual(result["rejected_count"], 1)
        self.assertIn("accepted", result["rejected"][0]["reason"].lower())
        self.assertFalse(result["model_loading_performed"])

    def test_hardware_report_is_local(self):
        report = hardware_report()
        self.assertGreaterEqual(report["cpu_count"], 1)
        self.assertIn("nvidia_gpus", report)
        self.assertFalse(report["network_access_performed"])


if __name__ == "__main__":
    unittest.main()
