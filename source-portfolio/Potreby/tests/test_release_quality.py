from __future__ import annotations

import argparse
import shutil
import tarfile
import tempfile
import unittest
from pathlib import Path

from tools import release_quality


def make_project(root: Path) -> Path:
    active = root / "02-Current-Source" / "v0.4.0"
    (active / "source").mkdir(parents=True)
    cmake = "cmake_minimum_required(VERSION 3.20)\nproject(Potreby VERSION 0.4.0 LANGUAGES CXX)\n"
    (root / "CMakeLists.txt").write_text(cmake, encoding="utf-8")
    (active / "CMakeLists.txt").write_text(cmake, encoding="utf-8")
    (active / "project.json").write_text(
        '{"schema":"potreby.project.v1","id":"potreby","version":"0.4.0"}\n',
        encoding="utf-8",
    )
    (active / "source" / "main.cpp").write_text(
        "int main() { return 0; }\n", encoding="utf-8"
    )
    return root


def make_fake_game(path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        "#!/usr/bin/env python3\n"
        "import sys\n"
        "if '--version' in sys.argv: print('Potreby 0.4.0')\n"
        "elif '--help' in sys.argv: print('Potreby test binary')\n"
        "elif '--self-test' in sys.argv: print('SELF_TEST:PASS')\n"
        "sys.exit(0)\n",
        encoding="utf-8",
    )
    path.chmod(0o755)


def make_release_bundle(root: Path) -> Path:
    root.mkdir(parents=True, exist_ok=True)
    binary = root / "potreby-linux-x86_64"
    make_fake_game(binary)
    archive_path = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
    with tempfile.TemporaryDirectory(prefix="potreby-test-package-") as temp:
        package_root = Path(temp)
        game = package_root / "bin" / "potreby"
        make_fake_game(game)
        readme = package_root / "share" / "doc" / "potreby" / "README.md"
        license_file = package_root / "share" / "doc" / "potreby" / "LICENSE"
        readme.parent.mkdir(parents=True, exist_ok=True)
        readme.write_text("Potreby test package\n", encoding="utf-8")
        license_file.write_text("Apache-2.0\n", encoding="utf-8")
        with tarfile.open(archive_path, "w:gz") as archive:
            archive.add(game, arcname="bin/potreby")
            archive.add(readme, arcname="share/doc/potreby/README.md")
            archive.add(license_file, arcname="share/doc/potreby/LICENSE")
    args = argparse.Namespace(
        directory=root,
        tag="v0.4.0",
        version="0.4.0",
        commit="a" * 40,
        source_commit="b" * 40,
        source_date_epoch=0,
        cmake_version="cmake version 3.31.0",
        compiler_version="c++ test compiler",
    )
    release_quality.write_manifest(args)
    return archive_path


class ReleaseQualityTests(unittest.TestCase):
    def test_source_versions_are_calibrated(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(release_quality.read_project_version(make_project(Path(tmp))), "0.4.0")

    def test_root_runtime_and_project_version_drift_is_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_project(Path(tmp))
            (root / "CMakeLists.txt").write_text(
                "project(Potreby VERSION 0.5.0 LANGUAGES CXX)\n", encoding="utf-8"
            )
            with self.assertRaisesRegex(release_quality.QualityError, "version drift"):
                release_quality.read_project_version(root)

    def test_tag_must_match_source_version(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_project(Path(tmp))
            self.assertEqual(release_quality.preflight(root, "v0.4.0"), "0.4.0")
            with self.assertRaisesRegex(release_quality.QualityError, "must match source version"):
                release_quality.preflight(root, "v0.4.1")

    def test_archive_path_traversal_is_rejected(self):
        with self.assertRaisesRegex(release_quality.QualityError, "path traversal"):
            release_quality.validate_archive_member(tarfile.TarInfo("../outside"))

    def test_absolute_archive_path_is_rejected(self):
        with self.assertRaisesRegex(release_quality.QualityError, "absolute archive path"):
            release_quality.validate_archive_member(tarfile.TarInfo("/etc/passwd"))

    def test_windows_drive_archive_path_is_rejected(self):
        with self.assertRaisesRegex(release_quality.QualityError, "drive-qualified"):
            release_quality.validate_archive_member(tarfile.TarInfo("C:/Windows/system.ini"))

    def test_archive_links_are_rejected(self):
        entry = tarfile.TarInfo("bin/potreby")
        entry.type = tarfile.SYMTYPE
        entry.linkname = "/bin/sh"
        with self.assertRaisesRegex(release_quality.QualityError, "link or special"):
            release_quality.validate_archive_member(entry)

    def test_release_bundle_is_built_and_verified_end_to_end(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = make_release_bundle(root)
            release_quality.verify_release(root, "v0.4.0", "0.4.0")
            self.assertTrue(archive.is_file())
            self.assertTrue((root / "RELEASE-MANIFEST.json").is_file())
            self.assertTrue((root / "SHA256SUMS").is_file())

    def test_release_bundle_detects_tampering(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            make_release_bundle(root)
            binary = root / "potreby-linux-x86_64"
            original = binary.read_bytes()
            binary.write_bytes(bytes([original[0] ^ 1]) + original[1:])
            with self.assertRaisesRegex(release_quality.QualityError, "asset digest mismatch"):
                release_quality.verify_release(root, "v0.4.0", "0.4.0")


if __name__ == "__main__":
    unittest.main()
