from __future__ import annotations

import json
import os
from pathlib import Path
import tempfile
import unittest

from tools.release_artifacts import (
    ArtifactError,
    ArtifactPolicy,
    collect_artifacts,
    load_manifest,
    main,
    verify_artifacts,
    write_manifest,
)


class ReleaseArtifactTests(unittest.TestCase):
    def project(self, root: Path) -> None:
        (root / "bin").mkdir(parents=True)
        (root / "docs").mkdir()
        (root / "bin" / "pytyliki.exe").write_bytes(b"PE\x00\x00test executable")
        (root / "docs" / "readme.txt").write_text("Release notes\n", encoding="utf-8")

    def collect(self, root: Path, policy: ArtifactPolicy = ArtifactPolicy()):
        return collect_artifacts(
            root,
            project="Pytyliki",
            source_revision="deadbeef",
            target="windows-x86_64",
            toolchain={"compiler": "clang 19", "cmake": "3.31"},
            policy=policy,
        )

    def test_inventory_hashes_and_sorts_files(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root)
            paths = [item.path for item in manifest.artifacts]
            self.assertEqual(paths, ["bin/pytyliki.exe", "docs/readme.txt"])
            self.assertEqual(manifest.total_bytes, sum(item.byte_size for item in manifest.artifacts))
            self.assertEqual(len(manifest.artifact_set_sha256), 64)

    def test_manifest_is_reproducible_across_filesystem_timestamps(self) -> None:
        with tempfile.TemporaryDirectory() as first, tempfile.TemporaryDirectory() as second:
            left = Path(first)
            right = Path(second)
            self.project(left)
            self.project(right)
            os.utime(right / "docs" / "readme.txt", (1000000000, 1000000000))
            self.assertEqual(self.collect(left).to_dict(), self.collect(right).to_dict())

    def test_manifest_write_and_read(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root)
            target = root / "evidence" / "release.json"
            write_manifest(target, manifest)
            loaded = load_manifest(target)
            self.assertEqual(loaded["artifact_set_sha256"], manifest.artifact_set_sha256)
            self.assertIn("\n", target.read_text(encoding="utf-8"))

    def test_verification_accepts_unchanged_artifact_set(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root)
            report = verify_artifacts(root, manifest.to_dict())
            self.assertTrue(report.valid)
            self.assertEqual(report.changed, ())

    def test_verification_detects_modified_file(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root)
            (root / "docs" / "readme.txt").write_text("changed\n", encoding="utf-8")
            report = verify_artifacts(root, manifest.to_dict())
            self.assertFalse(report.valid)
            self.assertEqual(report.changed, ("docs/readme.txt",))

    def test_verification_reports_missing_and_unexpected_files(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root)
            (root / "docs" / "readme.txt").unlink()
            (root / "bin" / "extra.dat").write_bytes(b"new")
            report = verify_artifacts(root, manifest.to_dict())
            self.assertEqual(report.missing, ("docs/readme.txt",))
            self.assertEqual(report.unexpected, ("bin/extra.dat",))

    def test_symlink_is_rejected_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            source = root / "docs" / "readme.txt"
            link = root / "docs" / "readme-link.txt"
            try:
                link.symlink_to(source)
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are unavailable on this test runner")
            with self.assertRaises(ArtifactError):
                self.collect(root)

    def test_symlink_can_be_skipped_when_policy_explicitly_allows_it(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            link = root / "docs" / "readme-link.txt"
            try:
                link.symlink_to(root / "docs" / "readme.txt")
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are unavailable on this test runner")
            manifest = self.collect(root, ArtifactPolicy(reject_symlinks=False))
            self.assertNotIn("docs/readme-link.txt", [item.path for item in manifest.artifacts])

    def test_hidden_files_are_excluded_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            (root / ".secret").write_text("not an artifact", encoding="utf-8")
            manifest = self.collect(root)
            self.assertNotIn(".secret", [item.path for item in manifest.artifacts])

    def test_hidden_files_can_be_included_explicitly(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            (root / ".release-marker").write_text("signed-off", encoding="utf-8")
            manifest = self.collect(root, ArtifactPolicy(include_hidden=True))
            self.assertIn(".release-marker", [item.path for item in manifest.artifacts])

    def test_file_count_limit_is_enforced(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            with self.assertRaises(ArtifactError):
                self.collect(root, ArtifactPolicy(max_files=1))

    def test_file_size_limit_is_enforced(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            with self.assertRaises(ArtifactError):
                self.collect(root, ArtifactPolicy(max_file_bytes=2))

    def test_total_size_limit_is_enforced(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            with self.assertRaises(ArtifactError):
                self.collect(root, ArtifactPolicy(max_total_bytes=4))

    def test_empty_release_tree_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            with self.assertRaises(ArtifactError):
                self.collect(Path(temporary))

    def test_non_directory_root_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            file_path = Path(temporary) / "file"
            file_path.write_text("x", encoding="utf-8")
            with self.assertRaises(ArtifactError):
                self.collect(file_path)

    def test_manifest_path_traversal_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.project(root)
            manifest = self.collect(root).to_dict()
            manifest["artifacts"][0]["path"] = "../escape"
            with self.assertRaises(ArtifactError):
                verify_artifacts(root, manifest)

    def test_invalid_manifest_schema_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "bad.json"
            path.write_text(json.dumps({"schema": "unknown"}), encoding="utf-8")
            with self.assertRaises(ArtifactError):
                load_manifest(path)

    def test_cli_creates_and_verifies_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "release"
            root.mkdir()
            (root / "artifact.bin").write_bytes(b"payload")
            manifest = Path(temporary) / "manifest.json"
            code = main([
                "--root", str(root),
                "--revision", "deadbeef",
                "--target", "linux-x86_64",
                "--output", str(manifest),
                "--toolchain", "compiler=clang",
            ])
            self.assertEqual(code, 0)
            verify_code = main([
                "--root", str(root),
                "--revision", "deadbeef",
                "--target", "linux-x86_64",
                "--output", str(manifest),
                "--verify",
            ])
            self.assertEqual(verify_code, 0)


if __name__ == "__main__":
    unittest.main()
