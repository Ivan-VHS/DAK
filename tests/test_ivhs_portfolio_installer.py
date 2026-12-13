from __future__ import annotations

import hashlib
import io
import json
import tarfile
import tempfile
import unittest
import zipfile
from pathlib import Path

from tools.ivhs_portfolio_installer import (
    INSTALL_MARKER,
    InstallerError,
    install_archive,
    list_installed,
)


class PortfolioInstallerTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.base = Path(self.temporary.name)
        self.root = self.base / "user-apps"

    def make_zip(self, name: str = "bundle.zip", entries: dict[str, bytes] | None = None) -> Path:
        archive = self.base / name
        with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as bundle:
            for member, data in (entries or {"bin/tool": b"hello"}).items():
                bundle.writestr(member, data)
        return archive

    @staticmethod
    def digest(path: Path) -> str:
        return hashlib.sha256(path.read_bytes()).hexdigest()

    def test_installs_verified_zip_and_activates_version(self) -> None:
        archive = self.make_zip()
        result = install_archive(archive, "reaper", "1.2.3", self.digest(archive), self.root)
        installed = self.root / "reaper" / "versions" / "1.2.3"
        self.assertEqual(result["status"], "installed")
        self.assertEqual((installed / "bin" / "tool").read_bytes(), b"hello")
        self.assertTrue((installed / INSTALL_MARKER).is_file())
        pointer = json.loads((self.root / "reaper" / "current.json").read_text(encoding="utf-8"))
        self.assertEqual(pointer["active_version"], "1.2.3")

    def test_reinstall_of_identical_version_is_idempotent(self) -> None:
        archive = self.make_zip()
        digest = self.digest(archive)
        install_archive(archive, "reaper", "1.2.3", digest, self.root)
        result = install_archive(archive, "reaper", "1.2.3", digest, self.root)
        self.assertEqual(result["status"], "already-installed")

    def test_rejects_wrong_sha256_before_writing(self) -> None:
        archive = self.make_zip()
        with self.assertRaisesRegex(InstallerError, "does not match"):
            install_archive(archive, "reaper", "1.2.3", "0" * 64, self.root)
        self.assertFalse((self.root / "reaper").exists())

    def test_rejects_parent_traversal_without_writing_outside_root(self) -> None:
        archive = self.make_zip(entries={"../outside.txt": b"nope"})
        with self.assertRaisesRegex(InstallerError, "unsafe archive path"):
            install_archive(archive, "reaper", "1.2.3", self.digest(archive), self.root)
        self.assertFalse((self.base / "outside.txt").exists())

    def test_rejects_case_insensitive_duplicate_paths(self) -> None:
        archive = self.make_zip(entries={"bin/Tool": b"one", "bin/tool": b"two"})
        with self.assertRaisesRegex(InstallerError, "duplicate path"):
            install_archive(archive, "reaper", "1.2.3", self.digest(archive), self.root)

    def test_rejects_symlink_entries_in_zip(self) -> None:
        archive = self.base / "symlink.zip"
        info = zipfile.ZipInfo("bin/escape")
        info.create_system = 3
        info.external_attr = (0o120777 & 0xFFFF) << 16
        with zipfile.ZipFile(archive, "w") as bundle:
            bundle.writestr(info, "../../outside")
        with self.assertRaisesRegex(InstallerError, "links and special"):
            install_archive(archive, "reaper", "1.2.3", self.digest(archive), self.root)

    def test_installs_tar_gz_with_leading_dot_slash(self) -> None:
        archive = self.base / "bundle.tar.gz"
        with tarfile.open(archive, "w:gz") as bundle:
            info = tarfile.TarInfo("./bin/tool")
            data = b"tar payload"
            info.size = len(data)
            info.mode = 0o755
            bundle.addfile(info, io.BytesIO(data))
        result = install_archive(archive, "sam", "nightly-abc123", self.digest(archive), self.root)
        installed = self.root / "sam" / "versions" / "nightly-abc123"
        self.assertEqual(result["status"], "installed")
        self.assertEqual((installed / "bin" / "tool").read_bytes(), b"tar payload")

    def test_rejects_tar_symlink_entries(self) -> None:
        archive = self.base / "symlink.tar.gz"
        with tarfile.open(archive, "w:gz") as bundle:
            info = tarfile.TarInfo("bin/escape")
            info.type = tarfile.SYMTYPE
            info.linkname = "../../outside"
            bundle.addfile(info)
        with self.assertRaisesRegex(InstallerError, "links and special"):
            install_archive(archive, "sam", "1.0.0", self.digest(archive), self.root)

    def test_new_version_does_not_remove_previous_version(self) -> None:
        first = self.make_zip("one.zip", {"bin/tool": b"one"})
        second = self.make_zip("two.zip", {"bin/tool": b"two"})
        install_archive(first, "reaper", "1.0.0", self.digest(first), self.root)
        install_archive(second, "reaper", "2.0.0", self.digest(second), self.root)
        self.assertEqual((self.root / "reaper" / "versions" / "1.0.0" / "bin" / "tool").read_bytes(), b"one")
        pointer = json.loads((self.root / "reaper" / "current.json").read_text(encoding="utf-8"))
        self.assertEqual(pointer["active_version"], "2.0.0")

    def test_existing_version_with_different_archive_is_never_overwritten(self) -> None:
        first = self.make_zip("one.zip", {"bin/tool": b"one"})
        second = self.make_zip("two.zip", {"bin/tool": b"two"})
        install_archive(first, "reaper", "1.0.0", self.digest(first), self.root)
        with self.assertRaisesRegex(InstallerError, "different package contents"):
            install_archive(second, "reaper", "1.0.0", self.digest(second), self.root)
        self.assertEqual((self.root / "reaper" / "versions" / "1.0.0" / "bin" / "tool").read_bytes(), b"one")

    def test_lists_only_verified_install_records(self) -> None:
        archive = self.make_zip()
        install_archive(archive, "reaper", "1.2.3", self.digest(archive), self.root)
        installed = list_installed(self.root)
        self.assertEqual([(item["project"], item["version"]) for item in installed], [("reaper", "1.2.3")])

    def test_rejects_symlinked_install_root(self) -> None:
        archive = self.make_zip()
        target = self.base / "real-user-apps"
        target.mkdir()
        linked = self.base / "linked-user-apps"
        try:
            linked.symlink_to(target, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("directory symlinks are unavailable on this runner")
        with self.assertRaisesRegex(InstallerError, "symbolic link"):
            install_archive(archive, "reaper", "1.2.3", self.digest(archive), linked)
        self.assertEqual(list(target.iterdir()), [])

    def test_rejects_symlinked_install_metadata(self) -> None:
        archive = self.make_zip()
        digest = self.digest(archive)
        install_archive(archive, "reaper", "1.2.3", digest, self.root)
        target = self.root / "reaper" / "versions" / "1.2.3"
        marker = target / INSTALL_MARKER
        external = self.base / "external-install-record.json"
        external.write_text(marker.read_text(encoding="utf-8"), encoding="utf-8")
        marker.unlink()
        try:
            marker.symlink_to(external)
        except (OSError, NotImplementedError):
            self.skipTest("file symlinks are unavailable on this runner")
        with self.assertRaisesRegex(InstallerError, "symbolic link"):
            install_archive(archive, "reaper", "1.2.3", digest, self.root)


if __name__ == "__main__":
    unittest.main()
