import hashlib
import tempfile
import unittest
from pathlib import Path

from scripts.write_boot_manifest import build_manifest, write_manifest_and_checksums


class BootManifestTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.artifact = self.root / "Dak-Stage1-x86_64.iso"
        self.artifact.write_bytes(b"dak-iso-test")
        self.code = self.root / "OVMF_CODE.fd"
        self.vars = self.root / "OVMF_VARS.fd"
        self.code.write_bytes(b"code")
        self.vars.write_bytes(b"vars")
        self.bios_log = self.root / "stage1-bios.serial.log"
        self.uefi_log = self.root / "stage1-uefi.serial.log"
        self.bios_log.write_text("DAK_BOOT_OK stage=1 bios\n", encoding="utf-8")
        self.uefi_log.write_text("DAK_BOOT_OK stage=1 uefi\n", encoding="utf-8")

    def tearDown(self):
        self.temporary.cleanup()

    def make_manifest(self):
        return build_manifest(
            repository="Ivan-VHS/DAK",
            commit="a" * 40,
            ref="refs/heads/main",
            architecture="x86_64",
            boot_modes=["bios", "uefi"],
            artifact=self.artifact,
            qemu_version="QEMU emulator version test",
            ovmf_code=self.code,
            ovmf_vars=self.vars,
            logs=[self.bios_log, self.uefi_log],
        )

    def test_records_artifact_firmware_and_serial_hashes(self):
        manifest = self.make_manifest()
        self.assertEqual(manifest["schema"], "dak.build-manifest.v1")
        self.assertEqual(manifest["validation"]["status"], "verified_in_qemu")
        self.assertEqual(
            manifest["artifact"]["sha256"],
            hashlib.sha256(b"dak-iso-test").hexdigest(),
        )
        self.assertEqual(len(manifest["validation"]["serial_logs"]), 2)
        self.assertEqual(manifest["validation"]["firmware"]["ovmf_code"]["sha256"],
                         hashlib.sha256(b"code").hexdigest())

    def test_uefi_requires_both_firmware_files(self):
        with self.assertRaises(ValueError):
            build_manifest(
                repository="Ivan-VHS/DAK", commit="a" * 40,
                ref="refs/heads/main", architecture="x86_64",
                boot_modes=["uefi"], artifact=self.artifact,
                qemu_version="QEMU test", ovmf_code=self.code,
                ovmf_vars=None, logs=[self.uefi_log],
            )

    def test_rejects_unqualified_architecture_and_missing_marker_logs(self):
        with self.assertRaises(ValueError):
            build_manifest(
                repository="Ivan-VHS/DAK", commit="a" * 40,
                ref="refs/heads/main", architecture="aarch64",
                boot_modes=["bios"], artifact=self.artifact,
                qemu_version="QEMU test", ovmf_code=None,
                ovmf_vars=None, logs=[self.bios_log],
            )
        with self.assertRaises(FileNotFoundError):
            build_manifest(
                repository="Ivan-VHS/DAK", commit="a" * 40,
                ref="refs/heads/main", architecture="x86_64",
                boot_modes=["bios"], artifact=self.artifact,
                qemu_version="QEMU test", ovmf_code=None,
                ovmf_vars=None, logs=[self.root / "missing.log"],
            )

    def test_rejects_log_without_real_boot_success_marker(self):
        self.bios_log.write_text("DAK_BOOT begin\\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "DAK_BOOT_OK stage=1"):
            self.make_manifest()

    def test_rejects_log_with_kernel_exception(self):
        self.uefi_log.write_text(
            "DAK_BOOT_OK stage=1\\nDAK_EXCEPTION vector=14\\n",
            encoding="utf-8",
        )
        with self.assertRaisesRegex(ValueError, "DAK_EXCEPTION"):
            self.make_manifest()

    def test_writes_manifest_and_sha256_file(self):
        manifest = self.make_manifest()
        output = self.root / "evidence/build-manifest.json"
        checksums = self.root / "evidence/SHA256SUMS.txt"
        write_manifest_and_checksums(
            manifest, self.artifact, [self.bios_log, self.uefi_log], output, checksums
        )
        self.assertIn('"schema": "dak.build-manifest.v1"', output.read_text())
        self.assertIn(self.artifact.name, checksums.read_text())
        self.assertIn(self.uefi_log.name, checksums.read_text())


if __name__ == "__main__":
    unittest.main()
