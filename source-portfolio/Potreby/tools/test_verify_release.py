from __future__ import annotations

import hashlib
import io
from pathlib import Path
import struct
import sys
import tarfile
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from verify_release import ReleaseVerificationError, verify_release


def elf_x86_64() -> bytes:
    header = bytearray(64)
    header[:4] = b"\x7fELF"
    header[4:7] = bytes((2, 1, 1))
    struct.pack_into("<H", header, 16, 3)  # ET_DYN: normal PIE executable
    struct.pack_into("<H", header, 18, 62)
    return bytes(header)


class ReleaseVerificationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.binary = self.root / "potreby-linux-x86_64"
        self.binary.write_bytes(elf_x86_64())
        self.binary.chmod(0o755)
        self.archive = self.root / "Potreby-0.4.0-Linux-x86_64.tar.gz"
        self.manifest = self.root / "release-manifest.json"
        self.checksums = self.root / "SHA256SUMS"

    def tearDown(self) -> None:
        self.temp.cleanup()

    def make_archive(
        self,
        extra: dict[str, bytes] | None = None,
        omit: set[str] | None = None,
        packaged_binary: bytes | None = None,
        symlink: bool = False,
    ) -> None:
        root = "Potreby-0.4.0-Linux-x86_64/"
        files = {
            root + "bin/potreby": (
                self.binary.read_bytes() if packaged_binary is None else packaged_binary
            ),
            root + "share/doc/potreby/README.md": b"Potreby release\n",
            root + "share/doc/potreby/LICENSE": b"Apache-2.0\n",
        }
        if extra:
            files.update({root + name: payload for name, payload in extra.items()})
        for name in omit or set():
            files.pop(root + name, None)
        with tarfile.open(self.archive, "w:gz") as tar:
            for name, payload in files.items():
                info = tarfile.TarInfo(name)
                info.size = len(payload)
                info.mode = 0o755 if name.endswith("/bin/potreby") else 0o644
                tar.addfile(info, io.BytesIO(payload))
            if symlink:
                info = tarfile.TarInfo(root + "bin/shortcut")
                info.type = tarfile.SYMTYPE
                info.linkname = "potreby"
                tar.addfile(info)

    def verify(self) -> dict:
        return verify_release(
            self.archive, self.binary, "0.4.0", "refs/tags/v0.4.0",
            "a" * 40, self.manifest, self.checksums,
        )

    def test_accepts_minimal_runtime_and_writes_provenance(self) -> None:
        self.make_archive()
        result = self.verify()
        self.assertEqual(result["schema"], "potreby.release-artifact.v1")
        self.assertEqual(result["platform"], "linux-x86_64")
        self.assertEqual(len(result["package_files"]), 3)
        lines = self.checksums.read_text(encoding="utf-8").splitlines()
        self.assertEqual(len(lines), 3)
        self.assertIn(hashlib.sha256(self.archive.read_bytes()).hexdigest(), lines[1])

    def test_rejects_path_traversal(self) -> None:
        self.make_archive(extra={"../escape.txt": b"bad"})
        with self.assertRaisesRegex(ReleaseVerificationError, "unsafe archive member path"):
            self.verify()

    def test_rejects_unverified_media(self) -> None:
        self.make_archive(extra={"art/fighter.png": b"not licensed"})
        with self.assertRaisesRegex(ReleaseVerificationError, "unverified media"):
            self.verify()

    def test_rejects_missing_license(self) -> None:
        self.make_archive(omit={"share/doc/potreby/LICENSE"})
        with self.assertRaisesRegex(ReleaseVerificationError, "missing required files"):
            self.verify()

    def test_rejects_wrong_elf_machine(self) -> None:
        payload = bytearray(elf_x86_64())
        struct.pack_into("<H", payload, 18, 183)
        self.binary.write_bytes(payload)
        self.binary.chmod(0o755)
        self.make_archive(packaged_binary=bytes(payload))
        with self.assertRaisesRegex(ReleaseVerificationError, "must target x86_64"):
            self.verify()

    def test_rejects_staged_binary_mismatch(self) -> None:
        self.make_archive(packaged_binary=elf_x86_64() + b"other")
        with self.assertRaisesRegex(ReleaseVerificationError, "differs from"):
            self.verify()

    def test_rejects_symlinks(self) -> None:
        self.make_archive(symlink=True)
        with self.assertRaisesRegex(ReleaseVerificationError, "links are not allowed"):
            self.verify()


if __name__ == "__main__":
    unittest.main()
