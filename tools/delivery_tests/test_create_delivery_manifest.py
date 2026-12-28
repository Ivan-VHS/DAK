import importlib.util
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "create_delivery_manifest.py"
SPEC = importlib.util.spec_from_file_location("create_delivery_manifest", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class DeliveryManifestTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.source = self.root / "source"
        self.source.mkdir()
        (self.source / "nested").mkdir()
        (self.source / "nested" / "payload.bin").write_bytes(b"immutable-release-payload")
        (self.source / "README.txt").write_text("release evidence\n", encoding="utf-8")

    def tearDown(self):
        self.temp.cleanup()

    def test_inventory_is_sorted_and_hashed(self):
        items = MODULE.inventory(self.source)
        self.assertEqual([item["path"] for item in items], ["README.txt", "nested/payload.bin"])
        self.assertTrue(all(len(item["sha256"]) == 64 for item in items))

    def test_bundle_is_byte_deterministic(self):
        items = MODULE.inventory(self.source)
        first = self.root / "first.tar.gz"
        second = self.root / "second.tar.gz"
        MODULE.write_bundle(self.source, items, first)
        MODULE.write_bundle(self.source, items, second)
        self.assertEqual(first.read_bytes(), second.read_bytes())

    def test_symlinks_are_rejected(self):
        link = self.source / "outside-link"
        link.symlink_to(self.root / "not-present")
        with self.assertRaises(ValueError):
            MODULE.inventory(self.source)

    def test_cli_emits_consistent_manifest_for_sha1_and_sha256(self):
        import contextlib
        import hashlib
        import io
        import json
        import sys

        old_argv = sys.argv
        try:
            for sha_length in (40, 64):
                with self.subTest(commit_sha_length=sha_length):
                    output = self.root / f"output-{sha_length}"
                    source_sha = "a" * sha_length
                    sys.argv = [
                        "create_delivery_manifest.py",
                        "--source-dir", str(self.source),
                        "--output-dir", str(output),
                        "--project", "dak",
                        "--channel", "nightly",
                        "--version", f"nightly-test-{sha_length}",
                        "--repository", "Ivan-VHS/DAK",
                        "--source-ref", "refs/heads/main",
                        "--source-sha", source_sha,
                        "--source-run-id", "123456"
                    ]
                    with contextlib.redirect_stdout(io.StringIO()):
                        self.assertEqual(MODULE.main(), 0)

                    manifest = json.loads(
                        (output / "delivery-manifest.json").read_text(encoding="utf-8")
                    )
                    bundle = output / "release-bundle.tar.gz"
                    self.assertEqual(manifest["source"]["commit"], source_sha)
                    self.assertEqual(
                        manifest["bundle"]["sha256"],
                        hashlib.sha256(bundle.read_bytes()).hexdigest()
                    )
                    self.assertIn("README.txt", [item["path"] for item in manifest["files"]])
                    self.assertTrue((output / "SHA256SUMS").is_file())
        finally:
            sys.argv = old_argv


if __name__ == "__main__":
    unittest.main()
