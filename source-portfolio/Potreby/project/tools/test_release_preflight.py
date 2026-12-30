#!/usr/bin/env python3
"""Focused regression tests for Potreby release package validation."""

from __future__ import annotations

import io
import struct
import tarfile
import tempfile
import unittest
from pathlib import Path

from release_preflight import (
    ReleaseCheckError,
    inspect_elf64_x86_64,
    inspect_package_archive,
    prepare_release,
    safe_archive_parts,
)


def fake_elf64_x86_64() -> bytes:
    header = bytearray(64)
    header[:4] = b"\x7fELF"
    header[4] = 2  # ELFCLASS64
    header[5] = 1  # little-endian
    header[6] = 1  # ELF version
    struct.pack_into("<H", header, 16, 2)  # ET_EXEC
    struct.pack_into("<H", header, 18, 62)  # EM_X86_64
    return bytes(header)


def add_file(archive: tarfile.TarFile, name: str, payload: bytes, mode: int = 0o644) -> None:
    info = tarfile.TarInfo(name)
    info.size = len(payload)
    info.mode = mode
    archive.addfile(info, io.BytesIO(payload))


def add_dir(archive: tarfile.TarFile, name: str) -> None:
    info = tarfile.TarInfo(name.rstrip("/") + "/")
    info.type = tarfile.DIRTYPE
    info.mode = 0o755
    archive.addfile(info)


class ReleasePreflightTests(unittest.TestCase):
    def test_accepts_x86_64_elf_header(self) -> None:
        inspect_elf64_x86_64(fake_elf64_x86_64(), "fixture")

    def test_rejects_non_x86_64_elf(self) -> None:
        payload = bytearray(fake_elf64_x86_64())
        struct.pack_into("<H", payload, 18, 183)  # AArch64
        with self.assertRaises(ReleaseCheckError):
            inspect_elf64_x86_64(bytes(payload), "fixture")

    def test_rejects_path_traversal(self) -> None:
        with self.assertRaises(ReleaseCheckError):
            safe_archive_parts("Potreby-0.4.0/../escape")

    def test_rejects_absolute_archive_path(self) -> None:
        with self.assertRaises(ReleaseCheckError):
            safe_archive_parts("/tmp/potreby")

    def test_rejects_control_character_in_archive_path(self) -> None:
        with self.assertRaises(ReleaseCheckError):
            safe_archive_parts("Potreby-0.4.0/bin/evil\x00name")

    def test_accepts_exact_portable_package_payload(self) -> None:
        binary = fake_elf64_x86_64()
        with tempfile.TemporaryDirectory() as temporary:
            archive_path = Path(temporary) / "package.tar.gz"
            prefix = "Potreby-0.4.0-Linux-x86_64"
            with tarfile.open(archive_path, "w:gz") as archive:
                add_dir(archive, prefix)
                add_dir(archive, f"{prefix}/bin")
                add_dir(archive, f"{prefix}/share")
                add_dir(archive, f"{prefix}/share/doc")
                add_dir(archive, f"{prefix}/share/doc/potreby")
                add_file(archive, f"{prefix}/bin/potreby", binary, 0o755)
                add_file(archive, f"{prefix}/share/doc/potreby/README.md", b"Potreby release\n")
                add_file(archive, f"{prefix}/share/doc/potreby/LICENSE", b"Apache License 2.0\n")
            inspect_package_archive(archive_path, "0.4.0", binary)

    def test_rejects_unapproved_asset_payload(self) -> None:
        binary = fake_elf64_x86_64()
        with tempfile.TemporaryDirectory() as temporary:
            archive_path = Path(temporary) / "package.tar.gz"
            prefix = "Potreby-0.4.0-Linux-x86_64"
            with tarfile.open(archive_path, "w:gz") as archive:
                add_file(archive, f"{prefix}/bin/potreby", binary, 0o755)
                add_file(archive, f"{prefix}/share/doc/potreby/README.md", b"README\n")
                add_file(archive, f"{prefix}/share/doc/potreby/LICENSE", b"LICENSE\n")
                add_file(archive, f"{prefix}/assets/portrait.png", b"not licensed")
            with self.assertRaises(ReleaseCheckError):
                inspect_package_archive(archive_path, "0.4.0", binary)

    def test_rejects_archive_binary_mismatch(self) -> None:
        binary = fake_elf64_x86_64()
        different_binary = fake_elf64_x86_64() + b"different"
        with tempfile.TemporaryDirectory() as temporary:
            archive_path = Path(temporary) / "package.tar.gz"
            prefix = "Potreby-0.4.0-Linux-x86_64"
            with tarfile.open(archive_path, "w:gz") as archive:
                add_file(archive, f"{prefix}/bin/potreby", different_binary, 0o755)
                add_file(archive, f"{prefix}/share/doc/potreby/README.md", b"README\n")
                add_file(archive, f"{prefix}/share/doc/potreby/LICENSE", b"LICENSE\n")
            with self.assertRaises(ReleaseCheckError):
                inspect_package_archive(archive_path, "0.4.0", binary)

    def test_rejects_symbolic_link_archive_entry(self) -> None:
        binary = fake_elf64_x86_64()
        with tempfile.TemporaryDirectory() as temporary:
            archive_path = Path(temporary) / "package.tar.gz"
            prefix = "Potreby-0.4.0-Linux-x86_64"
            with tarfile.open(archive_path, "w:gz") as archive:
                link = tarfile.TarInfo(f"{prefix}/bin/potreby")
                link.type = tarfile.SYMTYPE
                link.linkname = "../../tmp/potreby"
                archive.addfile(link)
                add_file(archive, f"{prefix}/share/doc/potreby/README.md", b"README\n")
                add_file(archive, f"{prefix}/share/doc/potreby/LICENSE", b"LICENSE\n")
            with self.assertRaisesRegex(ReleaseCheckError, "non-regular"):
                inspect_package_archive(archive_path, "0.4.0", binary)

    def test_release_manifest_binds_exact_source_and_artifacts(self) -> None:
        binary = fake_elf64_x86_64()
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            dist = root / "dist"
            dist.mkdir()
            (root / "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.20)\nproject(Potreby VERSION 0.4.0 LANGUAGES CXX)\n",
                encoding="utf-8",
            )
            (dist / "potreby-linux-x86_64").write_bytes(binary)
            archive_path = dist / "Potreby-0.4.0-Linux-x86_64.tar.gz"
            prefix = "Potreby-0.4.0-Linux-x86_64"
            with tarfile.open(archive_path, "w:gz") as archive:
                add_dir(archive, prefix)
                add_dir(archive, f"{prefix}/bin")
                add_dir(archive, f"{prefix}/share")
                add_dir(archive, f"{prefix}/share/doc")
                add_dir(archive, f"{prefix}/share/doc/potreby")
                add_file(archive, f"{prefix}/bin/potreby", binary, 0o755)
                add_file(archive, f"{prefix}/share/doc/potreby/README.md", b"Potreby\n")
                add_file(archive, f"{prefix}/share/doc/potreby/LICENSE", b"Apache-2.0\n")

            manifest = prepare_release(
                repository_root=root,
                dist_dir=dist,
                source_ref="refs/tags/v0.4.0",
                source_sha="a" * 64,
                repository="Ivan-VHS/Potreby",
            )
            self.assertEqual(manifest["source"]["commit"], "a" * 64)
            self.assertEqual(manifest["source"]["ref"], "refs/tags/v0.4.0")
            self.assertEqual(len(manifest["artifacts"]), 2)
            self.assertTrue((dist / "SHA256SUMS").is_file())
            self.assertTrue((dist / "POTREBY-RELEASE-MANIFEST.json").is_file())

    def test_release_manifest_rejects_tag_version_drift(self) -> None:
        binary = fake_elf64_x86_64()
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            dist = root / "dist"
            dist.mkdir()
            (root / "CMakeLists.txt").write_text(
                "project(Potreby VERSION 0.4.0 LANGUAGES CXX)\n", encoding="utf-8"
            )
            (dist / "potreby-linux-x86_64").write_bytes(binary)
            (dist / "Potreby-0.4.0-Linux-x86_64.tar.gz").write_bytes(b"placeholder")
            with self.assertRaisesRegex(ReleaseCheckError, "does not match"):
                prepare_release(
                    repository_root=root,
                    dist_dir=dist,
                    source_ref="refs/tags/v0.4.1",
                    source_sha="b" * 64,
                    repository="Ivan-VHS/Potreby",
                )


if __name__ == "__main__":
    unittest.main(verbosity=2)
