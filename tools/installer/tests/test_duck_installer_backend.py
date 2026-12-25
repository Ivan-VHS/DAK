from __future__ import annotations

import importlib.util
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock
import subprocess
import sys

BACKEND_PATH = Path(__file__).resolve().parents[1] / "duck_installer_backend.py"
SPEC = importlib.util.spec_from_file_location("duck_installer_backend", BACKEND_PATH)
assert SPEC is not None and SPEC.loader is not None
backend = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = backend
SPEC.loader.exec_module(backend)


class PartedInventoryTests(unittest.TestCase):
    def test_parses_free_extent_and_partition_rows_in_sector_units(self):
        output = (
            "BYT;\n"
            "/dev/vda:50331648s:scsi:512:512:gpt:QEMU;\n"
            "1:2048s:1050623s:1048576s:fat32:EFI System Partition:boot, esp;\n"
            "2:1050624s:17827839s:16777216s:ext4:Linux root:;\n"
            "1:17827840s:50331614s:32503775s:free;\n"
        )
        free, partitions = backend._parse_parted_free(output)
        self.assertEqual(free, [(17827840, 50331614)])
        self.assertEqual(len(partitions), 2)
        self.assertEqual(partitions[0]["number"], "1")
        self.assertEqual(partitions[0]["start"], "2048")

    def test_rejects_non_sector_parted_units(self):
        with self.assertRaises(backend.InstallerError):
            backend._sector_value("1MiB")


class ReviewAndBootMenuTests(unittest.TestCase):
    def test_grub_menu_preserves_windows_and_linux_efi_loaders(self):
        installer = backend.LinuxInstaller()
        plan = {
            "existing_os": [
                {
                    "id": "windows-esp-1",
                    "name": "Windows Boot Manager",
                    "kind": "windows",
                    "efi_path": r"\EFI\Microsoft\Boot\bootmgfw.efi",
                    "esp_uuid": "ESP-WINDOWS-UUID",
                },
                {
                    "id": "ubuntu-esp-1",
                    "name": "Ubuntu",
                    "kind": "linux",
                    "efi_path": r"\EFI\ubuntu\shimx64.efi",
                    "esp_uuid": "ESP-UBUNTU-UUID",
                },
            ]
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            installer._write_grub_config(plan, root, "DUCK-ROOT-UUID", "DUCK-ESP-UUID")
            config = (root / "boot" / "grub" / "grub.cfg").read_text(encoding="utf-8")
        self.assertIn("menuentry 'Duck OS'", config)
        self.assertIn("menuentry 'Windows Boot Manager'", config)
        self.assertIn("ESP-WINDOWS-UUID", config)
        self.assertIn("menuentry 'Ubuntu'", config)
        self.assertIn("ESP-UBUNTU-UUID", config)
        self.assertIn(r"/EFI/Microsoft/Boot/bootmgfw.efi", config)
        self.assertIn(r"/EFI/ubuntu/shimx64.efi", config)

    def test_grub_menu_preserves_bios_existing_loader(self):
        installer = backend.LinuxInstaller()
        plan = {
            "existing_os": [
                {
                    "id": "windows-bios-ntfs-1",
                    "name": "Windows",
                    "kind": "windows-bios",
                    "fs_uuid": "WINDOWS-FS-UUID",
                },
                {
                    "id": "linux-bios-root-1",
                    "name": "Debian",
                    "kind": "linux-bios",
                    "fs_uuid": "LINUX-FS-UUID",
                },
            ]
        }
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            installer._write_grub_config(plan, root, "DUCK-ROOT-UUID", None)
            config = (root / "boot" / "grub" / "grub.cfg").read_text(encoding="utf-8")
        self.assertIn("menuentry 'Windows'", config)
        self.assertIn("menuentry 'Debian'", config)
        self.assertIn("WINDOWS-FS-UUID", config)
        self.assertIn("LINUX-FS-UUID", config)

    def test_efi_manifest_detects_content_change_and_symlinks(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "EFI"
            vendor = root / "Microsoft" / "Boot"
            vendor.mkdir(parents=True)
            (vendor / "bootmgfw.efi").write_bytes(b"original")
            (root / "Boot").mkdir()
            (root / "Boot" / "current.efi").symlink_to("../Microsoft/Boot/bootmgfw.efi")
            before = backend._tree_manifest(root)
            self.assertTrue(any(item["type"] == "symlink" for item in before))
            (vendor / "bootmgfw.efi").write_bytes(b"changed")
            after = backend._tree_manifest(root)
            self.assertNotEqual(before, after)


class SafeAdmissionTests(unittest.TestCase):
    def _disk(self, *, removable=False, read_only=False, mounted=False):
        partition = backend.Partition(
            number=1, path="/dev/vda1", start=2048, end=1050623,
            size=512 * 1024 * 1024, partuuid="esp-partuuid",
            fstype="vfat", uuid="ESP-UUID", label="EFI",
            parttype=backend.ESP_GUID,
            mountpoints=("/boot/efi",) if mounted else (),
        )
        return backend.Disk(
            stable_id="/dev/disk/by-id/virtio-DUCK_TARGET",
            path="/dev/vda", model="QEMU test target",
            size_bytes=24 * 1024**3, sector_size=512, table="gpt",
            partitions=[partition],
            free_extents=[backend.FreeExtent("free-1", 1050624, 50331646)],
            os_entries=[{
                "id": "windows-test", "name": "Windows Boot Manager",
                "kind": "windows", "partition": "/dev/vda1",
                "partuuid": "esp-partuuid", "esp": "/dev/vda1",
                "esp_uuid": "ESP-UUID",
                "efi_path": r"\EFI\Microsoft\Boot\bootmgfw.efi",
            }],
            generation="test-generation",
            firmware="uefi",
            source_disk="/dev/sr0",
            removable=removable,
            read_only=read_only,
        )

    def test_refuses_removable_disk_before_writes(self):
        installer = backend.LinuxInstaller()
        disk = self._disk(removable=True)
        installer.storage.discover = lambda: [disk]
        with self.assertRaisesRegex(backend.InstallerError, "removable"):
            installer.build_plan(disk.stable_id, "free-1", "/mnt/backup", "/image.squashfs")

    def test_refuses_read_only_disk_before_writes(self):
        installer = backend.LinuxInstaller()
        disk = self._disk(read_only=True)
        installer.storage.discover = lambda: [disk]
        with self.assertRaisesRegex(backend.InstallerError, "read-only"):
            installer.build_plan(disk.stable_id, "free-1", "/mnt/backup", "/image.squashfs")


    def test_missing_efi_directory_is_a_valid_empty_manifest(self):
        with tempfile.TemporaryDirectory() as temp:
            missing = Path(temp) / "not-created-yet"
            self.assertEqual(backend._tree_manifest(missing), [])

    def test_recovery_revalidation_allows_only_the_reviewed_new_extent(self):
        installer = backend.LinuxInstaller()
        disk = self._disk()
        plan = {
            "disk_id": disk.stable_id,
            "disk_path": disk.path,
            "disk_size_bytes": disk.size_bytes,
            "sector_size": disk.sector_size,
            "table": disk.table,
            "partition_snapshot": [{
                "partuuid": "esp-partuuid",
                "start_lba": 2048,
                "end_lba": 1050623,
            }],
            "start_lba": 1050624,
            "end_lba": 50331646,
        }
        installer._disk = lambda _stable_id: disk
        self.assertIs(installer._validate_target_identity(plan, allow_new_partition=True), disk)
        extra = backend.Partition(
            number=2, path="/dev/vda2", start=1050624, end=50331646,
            size=(50331646 - 1050624 + 1) * 512, partuuid="duck-new",
            fstype="ext4", uuid="DUCK-UUID", label="DUCK_OS",
            parttype=backend.DUCK_PARTITION_GUID,
        )
        disk.partitions.append(extra)
        self.assertIs(installer._validate_target_identity(plan, allow_new_partition=True), disk)
        unexpected = backend.Partition(
            number=3, path="/dev/vda3", start=50331647, end=50340000,
            size=(50340000 - 50331647 + 1) * 512, partuuid="foreign-extra",
            fstype="ext4", uuid="FOREIGN", label="FOREIGN",
            parttype=backend.DUCK_PARTITION_GUID,
        )
        disk.partitions.append(unexpected)
        with self.assertRaisesRegex(backend.InstallerError, "unexpected partition"):
            installer._validate_target_identity(plan, allow_new_partition=True)

    def test_backup_device_identity_must_match_the_reviewed_plan(self):
        installer = backend.LinuxInstaller()
        target = self._disk()
        installer._disk = lambda _stable_id: target
        installer.runner.run = lambda args, check=False: subprocess.CompletedProcess(
            args, 0, stdout="/dev/vdb1\\n", stderr=""
        )
        original_parent = backend._parent_disk
        original_ids = backend._stable_disk_ids
        backend._parent_disk = lambda _path, _runner: "/dev/vdb"
        backend._stable_disk_ids = lambda _path: ["virtio-DUCK_BACKUP"]
        try:
            plan = {
                "backup_dir": "/mnt/backup",
                "backup_disk_id": "virtio-DUCK_BACKUP",
                "disk_path": "/dev/vda",
                "installer_source_disk": "/dev/sr0",
            }
            self.assertEqual(installer._validate_backup_location(plan), "/dev/vdb")
            plan["backup_disk_id"] = "virtio-OTHER_BACKUP"
            with self.assertRaisesRegex(backend.InstallerError, "stable identity changed"):
                installer._validate_backup_location(plan)
        finally:
            backend._parent_disk = original_parent
            backend._stable_disk_ids = original_ids

    def test_refuses_mounted_target_partition(self):
        installer = backend.LinuxInstaller()
        disk = self._disk(mounted=True)
        installer.storage.discover = lambda: [disk]
        with self.assertRaisesRegex(backend.InstallerError, "unmount"):
            installer.build_plan(disk.stable_id, "free-1", "/mnt/backup", "/image.squashfs")


if __name__ == "__main__":
    unittest.main(verbosity=2)
