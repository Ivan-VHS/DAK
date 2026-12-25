#!/usr/bin/python3
"""Opt-in guest orchestrator for destructive Duck installer QEMU tests.

This program is installed only in the special QEMU test Live image. It exits
unless a separately attached backup disk carries the exact DUCK_QEMU_TEST
filesystem label and an explicit mode file. Never use this image on a real PC.
"""
from __future__ import annotations

import json
import os
import re
import py_compile
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, "/usr/lib/duck-installer")
from duck_installer_backend import InstallerError, LinuxInstaller, _parent_disk  # noqa: E402

BACKUP_LABEL = "DUCK_QEMU_TEST"
BACKUP_MOUNT = Path("/mnt/duck-qemu-backup")
SERIAL = Path("/dev/ttyS0")


def emit(message: str) -> None:
    line = message.rstrip() + "\n"
    try:
        with SERIAL.open("a", encoding="utf-8") as stream:
            stream.write(line)
            stream.flush()
    except OSError:
        pass
    print(message, flush=True)


def command(args: list[str], *, check: bool = True) -> str:
    result = subprocess.run(
        args, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        check=False,
    )
    if check and result.returncode != 0:
        raise RuntimeError(
            f"{args[0]} failed: {(result.stderr or result.stdout).strip()}"
        )
    return result.stdout.strip()


def verify_uefi_boot_state(before_file: Path, *, duck_first: bool = False,
                               duck_bootnum: str | None = None) -> None:
    before = before_file.read_text(encoding="utf-8")
    after = command(["efibootmgr", "-v"])
    before_ids = set(re.findall(r"Boot([0-9A-Fa-f]{4})", before))
    after_ids = set(re.findall(r"Boot([0-9A-Fa-f]{4})", after))
    if not before_ids.issubset(after_ids):
        raise RuntimeError("an existing UEFI Boot#### record disappeared")
    before_order = re.search(r"^BootOrder:\\s*([0-9A-Fa-f,]+)", before, re.MULTILINE)
    after_order = re.search(r"^BootOrder:\\s*([0-9A-Fa-f,]+)", after, re.MULTILINE)
    if before_order is None or after_order is None:
        raise RuntimeError("UEFI BootOrder is missing from the before/after state")
    if duck_first:
        if not duck_bootnum or after_order.group(1).split(",")[0].upper() != duck_bootnum.upper():
            raise RuntimeError("Duck OS is not the first UEFI BootOrder entry")
        if "Windows Boot Manager" not in after:
            raise RuntimeError("Windows Boot Manager disappeared from UEFI NVRAM")
    elif after_order.group(1).upper() != before_order.group(1).upper():
        raise RuntimeError("UEFI rollback did not restore the original BootOrder")


def partition_snapshot(disk) -> list[tuple[str, int, int, int]]:
    return sorted(
        (part.partuuid, part.number, part.start, part.end)
        for part in disk.partitions
    )


def mount_backup() -> str:
    source = command(["blkid", "-L", BACKUP_LABEL], check=False)
    if not source:
        raise RuntimeError(f"the {BACKUP_LABEL} test backup disk was not found")
    BACKUP_MOUNT.mkdir(parents=True, exist_ok=True)
    command(["mount", source, str(BACKUP_MOUNT)])
    return source


def select_target(installer: LinuxInstaller, backup_source: str):
    backup_disk = _parent_disk(os.path.realpath(backup_source), installer.runner)
    candidates = []
    for disk in installer.storage.discover():
        if disk.path in (disk.source_disk, backup_disk):
            continue
        if disk.removable or disk.read_only:
            continue
        if any(part.mountpoints for part in disk.partitions):
            continue
        if disk.table != "gpt" or not disk.free_extents or not disk.os_entries:
            continue
        if disk.firmware == "uefi":
            from duck_installer_backend import ESP_GUID
            if not any(part.parttype == ESP_GUID for part in disk.partitions):
                continue
        else:
            from duck_installer_backend import BIOS_BOOT_GUID
            if not any(part.parttype == BIOS_BOOT_GUID for part in disk.partitions):
                continue
        candidates.append(disk)
    if len(candidates) != 1:
        raise RuntimeError(
            f"expected one dedicated target disk, discovered {len(candidates)}; "
            "QEMU test runner must attach exactly one target disk"
        )
    return candidates[0]


def main() -> int:
    try:
        if os.geteuid() != 0:
            raise RuntimeError("QEMU test guest must run as root")
        gui = Path("/usr/lib/duck-installer/duck_installer_gui.py")
        session = Path("/usr/share/xsessions/duck-installer.desktop")
        helper = Path("/usr/lib/duck-installer/duck-installer-root")
        if not (gui.is_file() and session.is_file() and helper.is_file()):
            raise RuntimeError("the Live graphical Duck Installer session is not fully installed")
        py_compile.compile(str(gui), doraise=True)
        emit("DUCK_QEMU_LIVE_GUI_SESSION_READY")

        backup_source = mount_backup()
        mode_file = BACKUP_MOUNT / "mode"
        if not mode_file.is_file():
            raise RuntimeError("backup disk is missing its explicit test mode file")
        mode = mode_file.read_text(encoding="utf-8").strip()
        if mode not in {"install", "rollback", "recover"}:
            raise RuntimeError(f"unsupported QEMU test mode: {mode!r}")

        installer = LinuxInstaller()
        target = select_target(installer, backup_source)
        if target.firmware not in {"bios", "uefi"}:
            raise RuntimeError("unknown firmware")
        emit(f"DUCK_QEMU_GUEST_READY firmware={target.firmware} target={target.stable_id}")

        image = next((
            path for path in (
                "/run/live/medium/live/filesystem.squashfs",
                "/lib/live/mount/medium/live/filesystem.squashfs",
            ) if Path(path).is_file()
        ), None)
        if image is None:
            raise RuntimeError("the Live ISO squashfs image is missing")

        baseline = partition_snapshot(target)
        extent = max(target.free_extents, key=lambda item: item.sectors)
        backup_dir = str(BACKUP_MOUNT / "transactions")
        Path(backup_dir).mkdir(parents=True, exist_ok=True)
        plan = installer.build_plan(
            target.stable_id, extent.extent_id, backup_dir, image
        )
        emit(
            f"DUCK_QEMU_PLAN_READY firmware={target.firmware} "
            f"start={plan['start_lba']} end={plan['end_lba']}"
        )

        if target.firmware == "uefi":
            existing_entries = command(["efibootmgr", "-v"])
            if "Windows Boot Manager" not in existing_entries:
                command([
                    "efibootmgr", "--create-only", "--disk", target.path,
                    "--part", str(plan["target_esp_number"]),
                    "--label", "Windows Boot Manager",
                    "--loader", r"\EFI\Microsoft\Boot\bootmgfw.efi",
                ])
            existing_entries = command(["efibootmgr", "-v"])
            if "Windows Boot Manager" not in existing_entries:
                raise RuntimeError("QEMU UEFI fixture could not establish the prior Windows Boot Manager entry")

        os.environ["DUCK_INSTALLER_QEMU_TEST"] = "1"
        if mode == "recover":
            manual_backup = BACKUP_MOUNT / "manual-recovery"
            manual_backup.mkdir(parents=True, exist_ok=True)
            plan["partition_snapshot"] = [
                {"partuuid": part.partuuid, "start_lba": part.start, "end_lba": part.end}
                for part in target.partitions
            ]
            manifest = installer._backup(plan, manual_backup)
            (manual_backup / "installation-plan.json").write_text(
                json.dumps(plan, indent=2) + "\n", encoding="utf-8"
            )
            created_partition = installer._create_partition(plan)
            transaction_state = {
                "schema": "duck-dualboot-transaction.v1",
                "status": "bootloader-staged",
                "partition": created_partition,
                "partition_number": plan["partition_number"],
                "boot_state": {},
            }
            (manual_backup / "transaction-state.json").write_text(
                json.dumps(transaction_state, indent=2) + "\n", encoding="utf-8"
            )
            if target.firmware == "uefi":
                import tempfile
                esp_path = str(plan["target_esp_path"])
                with tempfile.TemporaryDirectory(prefix="duck-qemu-esp-change-") as temp:
                    mountpoint = Path(temp) / "esp"
                    mountpoint.mkdir()
                    command(["mount", esp_path, str(mountpoint)])
                    duck_dir = mountpoint / "EFI" / "DUCKOS"
                    duck_dir.mkdir(parents=True, exist_ok=True)
                    (duck_dir / "grubx64.efi").write_bytes(b"PARTIAL-DUCK-EFI-BOOTLOADER")
                    command(["umount", str(mountpoint)])
                command([
                    "efibootmgr", "--create-only", "--disk", target.path,
                    "--part", str(plan["target_esp_number"]),
                    "--label", "Duck OS", "--loader", r"\EFI\DUCKOS\grubx64.efi",
                ])
            else:
                bios_boot = next(
                    part for part in target.partitions
                    if part.parttype == "21686148-6449-6e6f-744e-656564454649"
                )
                with open(target.path, "r+b", buffering=0) as disk_file:
                    disk_file.seek(0)
                    disk_file.write(b"DUCK-QEMU-PARTIAL-BIOS-BOOT" * 16)
                    disk_file.seek(bios_boot.start * target.sector_size)
                    disk_file.write(b"PARTIAL-GRUB-EMBEDDING" * 64)
                    disk_file.flush()
                    os.fsync(disk_file.fileno())

            recovered = installer.recover(str(manual_backup))
            current = installer._disk(target.stable_id)
            if recovered.get("status") != "rolled-back" or partition_snapshot(current) != baseline:
                raise RuntimeError("manual recovery did not restore the original target partition map")
            if target.firmware == "uefi":
                boot_entries = command(["efibootmgr", "-v"])
                if "Windows Boot Manager" not in boot_entries or re.search(r"Boot[0-9A-Fa-f]{4}\*? Duck OS", boot_entries):
                    raise RuntimeError("manual UEFI recovery did not preserve Windows and remove Duck NVRAM entry")
            emit(f"DUCK_QEMU_MANUAL_RECOVERY_OK firmware={target.firmware}")
            command(["sync"], check=False)
            subprocess.run(["systemctl", "poweroff", "--no-block"], check=False)
            return 0

        if mode == "rollback":
            os.environ["DUCK_INSTALLER_TEST_FAILPOINT"] = "after-firmware"
            try:
                installer.install(plan, plan["confirmation"])
            except InstallerError as error:
                message = str(error)
                if "rolled back safely" not in message:
                    raise RuntimeError(
                        "forced install failure did not finish a verified rollback: " + message
                    ) from error
            else:
                raise RuntimeError("rollback failpoint did not stop the installation")

            current = installer._disk(target.stable_id)
            if partition_snapshot(current) != baseline:
                raise RuntimeError("partition table differs from its pre-install snapshot after rollback")
            if target.firmware == "uefi":
                boot_entries = command(["efibootmgr", "-v"])
                if "Windows Boot Manager" not in boot_entries or re.search(r"Boot[0-9A-Fa-f]{4}\*? Duck OS", boot_entries):
                    raise RuntimeError("automatic UEFI rollback did not preserve Windows and remove Duck NVRAM entry")
            emit(f"DUCK_QEMU_ROLLBACK_OK firmware={target.firmware}")
            command(["sync"], check=False)
            subprocess.run(["systemctl", "poweroff", "--no-block"], check=False)
            return 0

        result = installer.install(plan, plan["confirmation"])
        if result.get("status") != "installed":
            raise RuntimeError(f"unexpected install result: {result}")
        if target.firmware == "uefi":
            boot_entries = command(["efibootmgr", "-v"])
            if "Windows Boot Manager" not in boot_entries or not re.search(r"Boot[0-9A-Fa-f]{4}\*? Duck OS", boot_entries):
                raise RuntimeError("UEFI install did not retain Windows and add a separate Duck NVRAM entry")
        current = installer._disk(target.stable_id)
        if len(current.partitions) != len(baseline) + 1:
            raise RuntimeError("the install did not add exactly one partition")
        after_install = partition_snapshot(current)
        for previous in baseline:
            if previous not in partition_snapshot(current):
                raise RuntimeError(f"existing partition changed: {previous}")

        (BACKUP_MOUNT / "install-result.json").write_text(
            json.dumps(result, indent=2) + "\n", encoding="utf-8"
        )
        if target.firmware == "uefi":
            bootnum = str(result.get("boot_state", {}).get("bootnum") or "")
            if not bootnum:
                raise RuntimeError("Duck UEFI NVRAM entry is missing")
            verify_uefi_boot_state(
                Path(result["backup"]) / "efibootmgr-before.txt",
                duck_first=True,
                duck_bootnum=bootnum,
            )
        emit(f"DUCK_QEMU_INSTALL_STAGED firmware={target.firmware}")
        command(["sync"], check=False)
        subprocess.run(["systemctl", "poweroff", "--no-block"], check=False)
        return 0
    except Exception as error:
        emit(f"DUCK_QEMU_TEST_ERROR: {error}")
        subprocess.run(["systemctl", "poweroff", "--no-block"], check=False)
        return 1
    finally:
        command(["umount", str(BACKUP_MOUNT)], check=False)


if __name__ == "__main__":
    raise SystemExit(main())
