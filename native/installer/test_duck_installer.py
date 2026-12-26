from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
import importlib.util
import sys

MODULE_PATH = Path(__file__).with_name("duck_installer.py")
SPEC = importlib.util.spec_from_file_location("duck_installer", MODULE_PATH)
assert SPEC and SPEC.loader
duck_installer = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = duck_installer
SPEC.loader.exec_module(duck_installer)


class DuckInstallerTests(unittest.TestCase):
    def test_layout_is_aligned_and_non_overlapping(self):
        parts = duck_installer.layout_for_bytes(8 * 1024**3)
        self.assertEqual(len(parts), 2)
        self.assertEqual(parts[0].first_lba % 2048, 0)
        self.assertEqual(parts[1].first_lba % 2048, 0)
        self.assertEqual(parts[0].last_lba + 1, parts[1].first_lba)
        self.assertLess(parts[1].last_lba, 8 * 1024**3 // 512)

    def test_rejects_too_small_or_unaligned_targets(self):
        with self.assertRaises(duck_installer.InstallerError):
            duck_installer.layout_for_bytes(1024**3)
        with self.assertRaises(duck_installer.InstallerError):
            duck_installer.layout_for_bytes(4 * 1024**3 + 1)

    def test_writes_and_verifies_primary_and_backup_gpt(self):
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "duck.img"
            with image.open("wb") as stream:
                stream.truncate(4 * 1024**3)
            partitions = duck_installer.write_gpt_image(image, 128)
            self.assertEqual([p.name for p in partitions], ["Duck EFI", "Duck System"])
            result = duck_installer.verify_gpt_image(image)
            self.assertEqual(result["status"], "gpt-verified")
            self.assertEqual(result["sectors"], 4 * 1024**3 // 512)

    def test_corrupt_gpt_is_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "duck.img"
            with image.open("wb") as stream:
                stream.truncate(4 * 1024**3)
            duck_installer.write_gpt_image(image, 128)
            with image.open("r+b") as stream:
                stream.seek(512 + 20)
                stream.write(b"bad!")
            with self.assertRaises(duck_installer.InstallerError):
                duck_installer.verify_gpt_image(image)

    def test_refuses_device_targets(self):
        with self.assertRaises(duck_installer.InstallerError):
            duck_installer.verify_gpt_image(Path("/dev/null"))

    def test_partitioning_requires_explicit_apply(self):
        with tempfile.TemporaryDirectory() as folder:
            image = Path(folder) / "duck.img"
            with image.open("wb") as stream:
                stream.truncate(4 * 1024**3)
            result = duck_installer.main([
                "partition-image", "--image", str(image), "--confirm-image-write"
            ])
            self.assertEqual(result, 2)
            with self.assertRaises(duck_installer.InstallerError):
                duck_installer.verify_gpt_image(image)

    def test_stages_uefi_fallback_files(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            loader = root / "BOOTX64.EFI"
            conf = root / "limine.conf"
            kernel = root / "dak.elf"
            loader.write_bytes(b"efi")
            conf.write_text("timeout: 3\n", encoding="utf-8")
            kernel.write_bytes(b"kernel")
            staged = duck_installer.stage_efi(root / "esp", loader, conf, kernel)
            self.assertIn("EFI/BOOT/BOOTX64.EFI", staged)
            self.assertEqual((root / "esp/EFI/BOOT/BOOTX64.EFI").read_bytes(), b"efi")
            self.assertEqual((root / "esp/boot/dak.elf").read_bytes(), b"kernel")


if __name__ == "__main__":
    unittest.main()
