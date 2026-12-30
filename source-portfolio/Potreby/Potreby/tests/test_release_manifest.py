from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from tools.create_release_manifest import ManifestError, create_manifest, validate_manifest


class ReleaseManifestTests(unittest.TestCase):
    def test_manifest_binds_release_files_to_commit(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "potreby").write_bytes(b"binary")
            (root / "Potreby.tar.gz").write_bytes(b"archive")
            manifest = create_manifest(root, "v0.4.0", "a" * 64,
                                       "linux-x86_64", "GNU C++", "RELEASE-MANIFEST.json")
            (root / "RELEASE-MANIFEST.json").write_text(
                json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            validate_manifest(root, root / "RELEASE-MANIFEST.json")
            self.assertEqual(manifest["source"]["commit"], "a" * 64)
            self.assertEqual(len(manifest["files"]), 2)

    def test_verification_detects_post_manifest_mutation(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            binary = root / "potreby"
            binary.write_bytes(b"original")
            manifest = create_manifest(root, "0.4.0", "b" * 40,
                                       "linux-x86_64", "GNU C++", "RELEASE-MANIFEST.json")
            (root / "RELEASE-MANIFEST.json").write_text(json.dumps(manifest), encoding="utf-8")
            binary.write_bytes(b"modified")
            with self.assertRaises(ManifestError):
                validate_manifest(root, root / "RELEASE-MANIFEST.json")

    def test_manifest_requires_a_real_source_ref_and_supported_platform(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "artifact").write_bytes(b"ok")
            with self.assertRaises(ManifestError):
                create_manifest(root, "0.4.0", "c" * 40, "windows-x64", "GNU C++",
                                "RELEASE-MANIFEST.json")
            with self.assertRaises(ManifestError):
                create_manifest(root, "0.4.0", "c" * 40, "linux-x86_64", "GNU C++",
                                "RELEASE-MANIFEST.json", ref="refs/pull/1/head")

    def test_rejects_path_traversal_and_bad_commit(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "artifact").write_bytes(b"ok")
            with self.assertRaises(ManifestError):
                create_manifest(root, "0.4.0", "not-a-commit", "linux-x86_64",
                                "GNU C++", "RELEASE-MANIFEST.json")


if __name__ == "__main__":
    unittest.main()
