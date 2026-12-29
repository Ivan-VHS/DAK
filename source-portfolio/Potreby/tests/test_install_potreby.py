from __future__ import annotations

import hashlib
import io
import tarfile
import tempfile
import unittest
from pathlib import Path

from tools.install_potreby import InstallError, expected_digest, safe_extract, select_release


class PotrebyInstallerTests(unittest.TestCase):
    def make_archive(self, folder: Path, entries: dict[str, tuple[bytes, int]] | None = None) -> Path:
        archive_path = folder / "Potreby-0.4.0-Linux-x86_64.tar.gz"
        payloads = entries or {
            "bin/potreby": (b"native-binary-placeholder", 0o755),
            "share/doc/potreby/README.md": (b"Potreby release", 0o644),
            "share/doc/potreby/LICENSE": (b"License text", 0o644),
        }
        with tarfile.open(archive_path, "w:gz") as archive:
            for name, (payload, mode) in payloads.items():
                info = tarfile.TarInfo(name)
                info.size = len(payload)
                info.mode = mode
                archive.addfile(info, io.BytesIO(payload))
        return archive_path

    def test_safe_extract_keeps_the_expected_runtime_layout(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root)
            destination = root / "stage"
            destination.mkdir()
            safe_extract(archive, destination)
            executable = destination / "bin/potreby"
            self.assertEqual(executable.read_bytes(), b"native-binary-placeholder")
            self.assertTrue(executable.stat().st_mode & 0o111)
            self.assertTrue((destination / "share/doc/potreby/LICENSE").is_file())

    def test_safe_extract_rejects_path_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root, {
                "../../outside": (b"no", 0o644),
                "bin/potreby": (b"binary", 0o755),
                "share/doc/potreby/README.md": (b"readme", 0o644),
                "share/doc/potreby/LICENSE": (b"license", 0o644),
            })
            destination = root / "stage"
            destination.mkdir()
            with self.assertRaisesRegex(InstallError, "Unsafe archive path"):
                safe_extract(archive, destination)
            self.assertFalse((root.parent / "outside").exists())

    def test_safe_extract_rejects_symbolic_links(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive_path = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            with tarfile.open(archive_path, "w:gz") as archive:
                link = tarfile.TarInfo("bin/potreby")
                link.type = tarfile.SYMTYPE
                link.linkname = "/etc/passwd"
                archive.addfile(link)
            destination = root / "stage"
            destination.mkdir()
            with self.assertRaisesRegex(InstallError, "Unsupported archive entry"):
                safe_extract(archive_path, destination)

    def test_safe_extract_requires_the_exact_runtime_payload(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root, {
                "bin/potreby": (b"binary", 0o755),
                "share/doc/potreby/README.md": (b"readme", 0o644),
            })
            destination = root / "stage"
            destination.mkdir()
            with self.assertRaisesRegex(InstallError, "missing"):
                safe_extract(archive, destination)

    def test_safe_extract_rejects_extra_files(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            archive = self.make_archive(root, {
                "bin/potreby": (b"binary", 0o755),
                "share/doc/potreby/README.md": (b"readme", 0o644),
                "share/doc/potreby/LICENSE": (b"license", 0o644),
                "tmp/extra": (b"extra", 0o644),
            })
            destination = root / "stage"
            destination.mkdir()
            with self.assertRaisesRegex(InstallError, "Unexpected file"):
                safe_extract(archive, destination)

    def test_expected_digest_reads_the_named_asset(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            checksum = Path(tmp) / "SHA256SUMS"
            digest = hashlib.sha256(b"package").hexdigest()
            checksum.write_text(f"{digest}  Potreby-0.4.0-Linux-x86_64.tar.gz\n", encoding="utf-8")
            self.assertEqual(expected_digest(checksum, "Potreby-0.4.0-Linux-x86_64.tar.gz"), digest)

    def test_release_selection_skips_preview_by_default(self) -> None:
        releases = [
            {"tag_name":"preview-0.4.0","published_at":"2026-12-24","prerelease":True,"draft":False,
             "assets":[{"name":"Potreby-0.4.0-Linux-x86_64.tar.gz"},{"name":"SHA256SUMS"}]},
            {"tag_name":"v0.4.0","published_at":"2026-12-20","prerelease":False,"draft":False,
             "assets":[{"name":"Potreby-0.4.0-Linux-x86_64.tar.gz"},{"name":"SHA256SUMS"}]},
        ]
        release, archive, _ = select_release(releases, None, False)
        self.assertEqual(release["tag_name"], "v0.4.0")
        self.assertEqual(archive["name"], "Potreby-0.4.0-Linux-x86_64.tar.gz")

    def test_exact_release_tag_can_select_a_preview(self) -> None:
        releases = [
            {"tag_name":"preview-0.4.0","published_at":"2026-12-24","prerelease":True,"draft":False,
             "assets":[{"name":"Potreby-0.4.0-Linux-x86_64.tar.gz"},{"name":"SHA256SUMS"}]},
        ]
        release, _, _ = select_release(releases, "preview-0.4.0", False)
        self.assertEqual(release["tag_name"], "preview-0.4.0")


if __name__ == "__main__":
    unittest.main()
