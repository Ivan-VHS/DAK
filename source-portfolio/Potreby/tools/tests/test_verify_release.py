from __future__ import annotations

import hashlib
import io
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

TOOLS_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS_ROOT))

from verify_release import (  # noqa: E402
    EXPECTED_PACKAGE_FILES,
    VerificationError,
    _safe_tar_name,
    inspect_archive,
    inspect_elf_x86_64,
    parse_checksums,
    verify_release,
)


class ReleaseVerifierTests(unittest.TestCase):
    def test_accepts_x86_64_elf64_header(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            executable = Path(temp_dir) / "potreby"
            header = bytearray(64)
            header[:7] = b"\x7fELF\x02\x01\x01"
            header[16:18] = (3).to_bytes(2, "little")
            header[18:20] = (62).to_bytes(2, "little")
            header[20:24] = (1).to_bytes(4, "little")
            header[52:54] = (64).to_bytes(2, "little")
            executable.write_bytes(header)
            executable.chmod(0o755)
            result = inspect_elf_x86_64(executable)
            self.assertEqual(result["format"], "ELF64")
            self.assertEqual(result["machine"], "x86_64")

    def test_rejects_non_x86_64_elf(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            executable = Path(temp_dir) / "potreby"
            header = bytearray(64)
            header[:7] = b"\x7fELF\x02\x01\x01"
            header[16:18] = (3).to_bytes(2, "little")
            header[18:20] = (183).to_bytes(2, "little")
            header[20:24] = (1).to_bytes(4, "little")
            header[52:54] = (64).to_bytes(2, "little")
            executable.write_bytes(header)
            executable.chmod(0o755)
            with self.assertRaisesRegex(VerificationError, "not x86_64"):
                inspect_elf_x86_64(executable)

    def test_checksum_parser_rejects_duplicate_and_bad_entries(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            sums = Path(temp_dir) / "SHA256SUMS"
            digest = "a" * 64
            sums.write_text(f"{digest}  binary\n{digest}  binary\n", encoding="utf-8")
            with self.assertRaisesRegex(VerificationError, "duplicate"):
                parse_checksums(sums)
            sums.write_text("not-a-digest  binary\n", encoding="utf-8")
            with self.assertRaisesRegex(VerificationError, "invalid"):
                parse_checksums(sums)

    def test_safe_tar_name_accepts_cpack_root_directory(self) -> None:
        self.assertEqual(_safe_tar_name("."), ".")
        self.assertEqual(_safe_tar_name("./"), ".")
        self.assertEqual(_safe_tar_name("./bin/potreby"), "bin/potreby")

    def test_safe_tar_name_rejects_traversal_and_absolute_paths(self) -> None:
        for name in ("../outside", "/etc/passwd", "bin/../../outside", "share\\secret", ""):
            with self.subTest(name=name), self.assertRaises(VerificationError):
                _safe_tar_name(name)

    def test_archive_requires_exact_payload_and_matching_executable(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            archive_path = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            binary = b"test executable bytes"
            binary_digest = hashlib.sha256(binary).hexdigest()
            payload = {
                "bin/potreby": binary,
                "share/doc/potreby/README.md": b"Potreby release documentation\n",
                "share/doc/potreby/LICENSE": b"Apache License 2.0\n",
            }
            package_root = archive_path.name.removesuffix(".tar.gz")
            with tarfile.open(archive_path, "w:gz") as archive:
                for name in sorted({"bin", "share", "share/doc", "share/doc/potreby"}):
                    info = tarfile.TarInfo(f"{package_root}/{name}/")
                    info.type = tarfile.DIRTYPE
                    archive.addfile(info)
                for name, data in payload.items():
                    info = tarfile.TarInfo(f"{package_root}/{name}")
                    info.size = len(data)
                    info.mode = 0o755 if name == "bin/potreby" else 0o644
                    archive.addfile(info, io.BytesIO(data))
            entries = inspect_archive(archive_path, binary_digest)
            self.assertEqual(
                {entry["path"] for entry in entries if entry["type"] == "file"},
                EXPECTED_PACKAGE_FILES,
            )

    def test_archive_rejects_unexpected_directory_entries(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            package_root = archive_path.name.removesuffix(".tar.gz")
            with tarfile.open(archive_path, "w:gz") as archive:
                info = tarfile.TarInfo(f"{package_root}/unexpected/")
                info.type = tarfile.DIRTYPE
                archive.addfile(info)
            with self.assertRaisesRegex(VerificationError, "unexpected directory"):
                inspect_archive(archive_path, "0" * 64)

    def test_archive_rejects_link_entries(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            package_root = archive_path.name.removesuffix(".tar.gz")
            with tarfile.open(archive_path, "w:gz") as archive:
                info = tarfile.TarInfo(f"{package_root}/bin/potreby")
                info.type = tarfile.SYMTYPE
                info.linkname = "../../outside"
                archive.addfile(info)
            with self.assertRaisesRegex(VerificationError, "unsafe archive path|link or special"):
                inspect_archive(archive_path, "0" * 64)



    def test_archive_rejects_entries_outside_expected_cpack_root(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            with tarfile.open(archive_path, "w:gz") as archive:
                info = tarfile.TarInfo("other-root/bin/potreby")
                info.size = 1
                archive.addfile(info, io.BytesIO(b"x"))
            with self.assertRaisesRegex(VerificationError, "outside the expected CPack root"):
                inspect_archive(archive_path, "0" * 64)

    def test_archive_rejects_duplicate_paths(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            package_root = archive_path.name.removesuffix(".tar.gz")
            with tarfile.open(archive_path, "w:gz") as archive:
                for _ in range(2):
                    info = tarfile.TarInfo(f"{package_root}/bin/")
                    info.type = tarfile.DIRTYPE
                    archive.addfile(info)
            with self.assertRaisesRegex(VerificationError, "duplicate archive path"):
                inspect_archive(archive_path, "0" * 64)

    def test_archive_rejects_oversized_payload(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            archive_path = Path(temp_dir) / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            package_root = archive_path.name.removesuffix(".tar.gz")
            with tarfile.open(archive_path, "w:gz") as archive:
                info = tarfile.TarInfo(f"{package_root}/bin/potreby")
                info.size = 5
                info.mode = 0o755
                archive.addfile(info, io.BytesIO(b"12345"))
            with patch("verify_release.MAX_PACKAGE_FILE_BYTES", 4):
                with self.assertRaisesRegex(VerificationError, "exceeds"):
                    inspect_archive(archive_path, "0" * 64)

    def test_release_verification_writes_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            binary = root / "potreby-linux-x86_64"
            header = bytearray(64)
            header[:7] = b"\x7fELF\x02\x01\x01"
            header[16:18] = (3).to_bytes(2, "little")
            header[18:20] = (62).to_bytes(2, "little")
            header[20:24] = (1).to_bytes(4, "little")
            header[52:54] = (64).to_bytes(2, "little")
            binary.write_bytes(header + b"test payload")
            binary.chmod(0o755)

            archive = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            payload = {
                "bin/potreby": binary.read_bytes(),
                "share/doc/potreby/README.md": b"Potreby release documentation\n",
                "share/doc/potreby/LICENSE": b"Apache License 2.0\n",
            }
            package_root = archive.name.removesuffix(".tar.gz")
            with tarfile.open(archive, "w:gz") as stream:
                for name in sorted({"bin", "share", "share/doc", "share/doc/potreby"}):
                    info = tarfile.TarInfo(f"{package_root}/{name}/")
                    info.type = tarfile.DIRTYPE
                    stream.addfile(info)
                for name, data in payload.items():
                    info = tarfile.TarInfo(f"{package_root}/{name}")
                    info.size = len(data)
                    info.mode = 0o755 if name == "bin/potreby" else 0o644
                    stream.addfile(info, io.BytesIO(data))

            checksums = root / "SHA256SUMS"
            checksums.write_text(
                f"{hashlib.sha256(binary.read_bytes()).hexdigest()}  {binary.name}\n"
                f"{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n",
                encoding="utf-8",
            )
            manifest_path = root / "RELEASE-MANIFEST.json"
            with patch("verify_release.read_cli_version", return_value="0.4.0"):
                manifest = verify_release(binary, archive, checksums, "v0.4.0", "a" * 40, manifest_path)

            self.assertTrue(manifest_path.is_file())
            self.assertEqual(manifest["schema"], "potreby.release-manifest.v1")
            self.assertEqual(manifest["verification"]["sha256"], "passed")
            self.assertEqual(manifest["source_commit"], "a" * 40)
            self.assertEqual(manifest["package_root"], "Potreby-0.4.0-Linux-x86_64")

    def test_release_verification_rejects_tag_version_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            root = Path(temp_dir)
            binary = root / "potreby-linux-x86_64"
            header = bytearray(64)
            header[:7] = b"\x7fELF\x02\x01\x01"
            header[16:18] = (3).to_bytes(2, "little")
            header[18:20] = (62).to_bytes(2, "little")
            header[20:24] = (1).to_bytes(4, "little")
            header[52:54] = (64).to_bytes(2, "little")
            binary.write_bytes(header + b"test payload")
            binary.chmod(0o755)
            archive = root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            archive.write_bytes(b"not inspected after version mismatch")
            checksums = root / "SHA256SUMS"
            checksums.write_text("placeholder\n", encoding="utf-8")
            with patch("verify_release.read_cli_version", return_value="0.4.0"):
                with self.assertRaisesRegex(VerificationError, "tag version"):
                    verify_release(binary, archive, checksums, "v0.5.0", "a" * 40)


if __name__ == "__main__":
    unittest.main()
