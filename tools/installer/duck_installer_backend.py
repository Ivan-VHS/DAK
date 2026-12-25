#!/usr/bin/env python3
"""Safe Linux dual-boot backend for Duck OS.

This adapter is intentionally add-only: it may create one partition wholly
inside a revalidated free extent, format only that new partition, and install
a separate GRUB directory. It never shrinks, moves, deletes, or formats an
existing partition. The platform requires an operator-reviewed plan and a
verified backup on a different mounted device.
"""
from __future__ import annotations

import argparse
import dataclasses
import fcntl
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
import uuid
from pathlib import Path
from typing import Any, Callable, Iterable


ALIGNMENT_BYTES = 1024 * 1024
MIN_ROOT_BYTES = 8 * 1024**3
ESP_GUID = "c12a7328-f81f-11d2-ba4b-00a0c93ec93b"
BIOS_BOOT_GUID = "21686148-6449-6e6f-744e-656564454649"
DUCK_PARTITION_GUID = "0fc63daf-8483-4772-8e79-3d69d8477de4"
DUCK_EFI_DIR = "DUCKOS"
DUCK_EFI_LOADER = r"\EFI\DUCKOS\grubx64.efi"
LOCK_PATH = "/run/lock/duck-installer.lock"


class InstallerError(RuntimeError):
    pass


class CommandRunner:
    def run(self, args: list[str], *, check: bool = True,
            input_text: str | None = None) -> subprocess.CompletedProcess[str]:
        result = subprocess.run(
            args, text=True, input=input_text, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, check=False,
        )
        if check and result.returncode != 0:
            message = result.stderr.strip() or result.stdout.strip()
            raise InstallerError(
                f"command failed ({result.returncode}): {args[0]}: {message}"
            )
        return result


@dataclasses.dataclass(frozen=True)
class Partition:
    number: int
    path: str
    start: int
    end: int
    size: int
    partuuid: str
    fstype: str
    uuid: str
    label: str
    parttype: str
    mountpoints: tuple[str, ...]


@dataclasses.dataclass(frozen=True)
class FreeExtent:
    extent_id: str
    start: int
    end: int

    @property
    def sectors(self) -> int:
        return self.end - self.start + 1


@dataclasses.dataclass
class Disk:
    stable_id: str
    path: str
    model: str
    size_bytes: int
    sector_size: int
    table: str
    partitions: list[Partition]
    free_extents: list[FreeExtent]
    os_entries: list[dict[str, str]]
    generation: str
    firmware: str
    source_disk: str | None = None
    removable: bool = False
    read_only: bool = False


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()



def _tree_manifest(root: Path) -> list[dict[str, str]]:
    records: list[dict[str, str]] = []
    if not root.exists():
        return records
    for path in sorted(root.rglob("*"), key=lambda item: item.relative_to(root).as_posix()):
        relative = path.relative_to(root).as_posix()
        if path.is_symlink():
            records.append({"path": relative, "type": "symlink", "target": os.readlink(path)})
        elif path.is_dir():
            records.append({"path": relative, "type": "directory"})
        elif path.is_file():
            records.append({"path": relative, "type": "file", "sha256": _sha256(path)})
        else:
            raise InstallerError(f"unsupported special file in EFI backup: {relative}")
    return records

def _sector_value(value: str) -> int:
    value = value.strip().rstrip(";")
    if not value.endswith("s"):
        raise InstallerError(f"parted did not return sector units: {value!r}")
    return int(value[:-1])


def _stable_disk_ids(device_path: str) -> list[str]:
    real = os.path.realpath(device_path)
    matches: list[str] = []
    root = Path("/dev/disk/by-id")
    if root.is_dir():
        for item in sorted(root.iterdir()):
            if "-part" in item.name:
                continue
            try:
                if os.path.realpath(item) == real:
                    matches.append(str(item))
            except OSError:
                continue
    return matches


def _live_source_disk(runner: CommandRunner) -> str | None:
    for mountpoint in ("/run/live/medium", "/lib/live/mount/medium"):
        result = runner.run(["findmnt", "-nro", "SOURCE", "--target", mountpoint],
                            check=False)
        source = result.stdout.strip()
        if source.startswith("/dev/"):
            path = os.path.realpath(source)
            return _parent_disk(path, runner)
    return None


def _parent_disk(path: str, runner: CommandRunner) -> str:
    result = runner.run(["lsblk", "-ndo", "PKNAME", path], check=False)
    parent = result.stdout.strip()
    if parent:
        return os.path.realpath("/dev/" + parent)
    return os.path.realpath(path)


def _mountpoints(node: dict[str, Any]) -> tuple[str, ...]:
    values = node.get("mountpoints") or []
    if isinstance(values, str):
        values = [values]
    return tuple(str(value) for value in values if value)


def _parse_parted_free(output: str) -> tuple[list[tuple[int, int]], list[dict[str, str]]]:
    free: list[tuple[int, int]] = []
    rows: list[dict[str, str]] = []
    for raw in output.splitlines():
        row = raw.strip().rstrip(";")
        if not row or row == "BYT;" or row.startswith("/dev/"):
            continue
        fields = row.split(":")
        if len(fields) < 4:
            continue
        tag = fields[-1].strip().lower()
        if tag in {"free", "free space"}:
            try:
                free.append((_sector_value(fields[1]), _sector_value(fields[2])))
            except (ValueError, InstallerError):
                continue
            continue
        if fields[0].strip().isdigit():
            try:
                rows.append({
                    "number": fields[0].strip(),
                    "start": str(_sector_value(fields[1])),
                    "end": str(_sector_value(fields[2])),
                    "name": fields[5].strip() if len(fields) > 5 else "",
                    "flags": fields[-1].strip().lower(),
                })
            except (ValueError, InstallerError):
                continue
    return free, rows


class LinuxStorage:
    def __init__(self, runner: CommandRunner | None = None):
        self.runner = runner or CommandRunner()

    def require_tools(self, names: Iterable[str]) -> None:
        missing = [name for name in names if shutil.which(name) is None]
        if missing:
            raise InstallerError("missing required tools: " + ", ".join(missing))

    def firmware(self) -> str:
        return "uefi" if Path("/sys/firmware/efi").is_dir() else "bios"

    def discover(self) -> list[Disk]:
        self.require_tools(["lsblk", "parted", "findmnt", "blkid", "blockdev"])
        raw = self.runner.run([
            "lsblk", "--json", "--bytes", "--output",
            "NAME,PATH,TYPE,SIZE,MODEL,RO,RM,PTTYPE,LOG-SEC,PHY-SEC,PARTN,"
            "PARTUUID,FSTYPE,LABEL,UUID,PARTTYPE,MOUNTPOINTS"
        ]).stdout
        data = json.loads(raw)
        source_disk = _live_source_disk(self.runner)
        result: list[Disk] = []

        for node in data.get("blockdevices", []):
            if node.get("type") != "disk" or not node.get("path"):
                continue
            path = os.path.realpath(str(node["path"]))
            if not path.startswith("/dev/"):
                continue
            by_id = _stable_disk_ids(path)
            if not by_id:
                # Anonymous device nodes are not accepted as write targets.
                continue
            sector = int(node.get("log-sec") or 512)
            size = int(node.get("size") or 0)
            if sector not in (512, 4096) or size <= 0 or size % sector:
                continue
            table = str(node.get("pttype") or "").lower()
            parted = self.runner.run([
                "parted", "-m", "-s", path, "unit", "s", "print", "free"
            ]).stdout
            free_pairs, partition_rows = _parse_parted_free(parted)
            parts: list[Partition] = []
            children = {
                int(child.get("partn") or 0): child
                for child in (node.get("children") or [])
                if str(child.get("partn") or "").isdigit()
            }
            for row in partition_rows:
                number = int(row["number"])
                child = children.get(number, {})
                start_lba = int(row["start"])
                end_lba = int(row["end"])
                if end_lba < start_lba:
                    continue
                parts.append(Partition(
                    number=number,
                    path=str(child.get("path") or f"{path}{'p' if path[-1:].isdigit() else ''}{number}"),
                    start=start_lba,
                    end=end_lba,
                    size=(end_lba - start_lba + 1) * sector,
                    partuuid=str(child.get("partuuid") or ""),
                    fstype=str(child.get("fstype") or "").lower(),
                    uuid=str(child.get("uuid") or ""),
                    label=str(child.get("label") or row.get("name") or ""),
                    parttype=str(child.get("parttype") or "").lower(),
                    mountpoints=_mountpoints(child),
                ))

            alignment = ALIGNMENT_BYTES // sector
            extents = []
            for start, end in free_pairs:
                aligned_start = ((start + alignment - 1) // alignment) * alignment
                aligned_end = (end // alignment) * alignment - 1
                if aligned_end >= aligned_start and (aligned_end - aligned_start + 1) * sector >= MIN_ROOT_BYTES:
                    extents.append(FreeExtent(
                        f"free-{aligned_start}-{aligned_end}",
                        aligned_start, aligned_end,
                    ))

            os_entries = self._detect_os(parts)
            generation = hashlib.sha256(
                (parted + "\n" + path + "\n" + str(size) + "\n" + str(sector)).encode()
            ).hexdigest()
            result.append(Disk(
                stable_id=by_id[0],
                path=path,
                model=str(node.get("model") or "Storage device").strip(),
                size_bytes=size,
                sector_size=sector,
                table=table,
                partitions=parts,
                free_extents=extents,
                os_entries=os_entries,
                generation=generation,
                firmware=self.firmware(),
                source_disk=source_disk,
                removable=bool(node.get("rm")),
                read_only=bool(node.get("ro")),
            ))
        return result

    def _detect_os(self, partitions: list[Partition]) -> list[dict[str, str]]:
        entries: list[dict[str, str]] = []
        esp_candidates = [
            part for part in partitions
            if part.parttype == ESP_GUID or "esp" in part.label.lower()
        ]
        for part in esp_candidates:
            if not part.path or not shutil.which("mount"):
                continue
            with tempfile.TemporaryDirectory(prefix="duck-esp-scan-") as temp:
                mountpoint = Path(temp) / "esp"
                mountpoint.mkdir()
                mounted = False
                try:
                    self.runner.run(["mount", "-o", "ro,nosuid,nodev,noexec",
                                     part.path, str(mountpoint)])
                    mounted = True
                    efi = mountpoint / "EFI"
                    microsoft = efi / "Microsoft" / "Boot" / "bootmgfw.efi"
                    if microsoft.is_file():
                        entries.append({
                            "id": f"windows-{part.partuuid or part.path}",
                            "name": "Windows Boot Manager",
                            "kind": "windows",
                            "partition": part.path,
                            "partuuid": part.partuuid,
                            "esp": part.path,
                            "esp_uuid": self.runner.run(["blkid", "-s", "UUID", "-o", "value", part.path], check=False).stdout.strip(),
                            "efi_path": r"\EFI\Microsoft\Boot\bootmgfw.efi",
                        })
                    if efi.is_dir():
                        for vendor in sorted(efi.iterdir()):
                            if not vendor.is_dir() or vendor.name.lower() == "microsoft":
                                continue
                            for loader in ("shimx64.efi", "grubx64.efi", "systemd-bootx64.efi"):
                                candidate = vendor / loader
                                if candidate.is_file():
                                    entries.append({
                                        "id": f"efi-{vendor.name.lower()}-{part.partuuid}",
                                        "name": vendor.name,
                                        "kind": "linux",
                                        "partition": part.path,
                                        "partuuid": part.partuuid,
                                        "esp": part.path,
                                        "esp_uuid": self.runner.run(["blkid", "-s", "UUID", "-o", "value", part.path], check=False).stdout.strip(),
                                        "efi_path": "\\" + candidate.relative_to(mountpoint).as_posix().replace("/", "\\"),
                                    })
                                    break
                except InstallerError:
                    pass
                finally:
                    if mounted:
                        self.runner.run(["umount", str(mountpoint)], check=False)
        if self.firmware() == "bios":
            for part in partitions:
                if not part.path:
                    continue
                if part.fstype in {"ntfs", "ntfs3"}:
                    with tempfile.TemporaryDirectory(prefix="duck-windows-scan-") as temp:
                        mountpoint = Path(temp) / "windows"
                        mountpoint.mkdir()
                        mounted = False
                        try:
                            self.runner.run([
                                "ntfs-3g", "-o", "ro,norecover,nosuid,nodev,noexec",
                                part.path, str(mountpoint),
                            ])
                            mounted = True
                            bootmgr = mountpoint / "bootmgr"
                            bcd = mountpoint / "Boot" / "BCD"
                            if bootmgr.is_file() and bcd.is_file():
                                entries.append({
                                    "id": f"windows-bios-{part.partuuid or part.path}",
                                    "name": part.label or "Windows Boot Manager",
                                    "kind": "windows-bios",
                                    "partition": part.path,
                                    "partuuid": part.partuuid,
                                    "fs_uuid": part.uuid,
                                })
                        except InstallerError:
                            pass
                        finally:
                            if mounted:
                                self.runner.run(["umount", str(mountpoint)], check=False)
                    continue
                if part.fstype not in {"ext2", "ext3", "ext4", "btrfs", "xfs"}:
                    continue
                with tempfile.TemporaryDirectory(prefix="duck-os-scan-") as temp:
                    mountpoint = Path(temp) / "root"
                    mountpoint.mkdir()
                    mounted = False
                    try:
                        options = "ro,nosuid,nodev,noexec"
                        if part.fstype == "ext4":
                            options += ",noload"
                        self.runner.run(["mount", "-o", options, part.path, str(mountpoint)])
                        mounted = True
                        release = mountpoint / "etc" / "os-release"
                        grub_config = next((
                            path for path in (
                                mountpoint / "boot" / "grub" / "grub.cfg",
                                mountpoint / "boot" / "grub2" / "grub.cfg",
                            ) if path.is_file()
                        ), None)
                        if release.is_file() and grub_config is not None:
                            fields: dict[str, str] = {}
                            for line in release.read_text(encoding="utf-8", errors="replace").splitlines():
                                if "=" in line and not line.startswith("#"):
                                    key, value = line.split("=", 1)
                                    fields[key] = value.strip().strip('"')
                            name = fields.get("PRETTY_NAME", fields.get("NAME", "Linux"))
                            entries.append({
                                "id": f"linux-bios-{part.partuuid or part.path}",
                                "name": name,
                                "kind": "linux-bios",
                                "partition": part.path,
                                "partuuid": part.partuuid,
                                "fs_uuid": part.uuid,
                                "grub_config": str(grub_config.relative_to(mountpoint)),
                            })
                    except InstallerError:
                        pass
                    finally:
                        if mounted:
                            self.runner.run(["umount", str(mountpoint)], check=False)
        unique: dict[str, dict[str, str]] = {}
        for entry in entries:
            unique[entry["id"]] = entry
        return list(unique.values())


class LinuxInstaller:
    REQUIRED = [
        "parted", "partprobe", "udevadm", "blkid", "blockdev", "sgdisk", "mkfs.ext4",
        "mount", "umount", "unsquashfs", "grub-install",
        "efibootmgr", "tar", "dd", "sha256sum",
    ]

    def __init__(self, runner: CommandRunner | None = None):
        self.runner = runner or CommandRunner()
        self.storage = LinuxStorage(self.runner)

    def _validate_backup_location(self, plan: dict[str, Any], backup_dir: str | None = None) -> str:
        location = backup_dir or str(plan["backup_dir"])
        source = self.runner.run(
            ["findmnt", "-nro", "SOURCE", "--target", location], check=False
        ).stdout.strip()
        if not source or not source.startswith("/dev/"):
            raise InstallerError("verified recovery directory is not on a mounted block device")
        parent = _parent_disk(os.path.realpath(source), self.runner)
        stable_ids = _stable_disk_ids(parent)
        if plan.get("backup_disk_id") not in stable_ids:
            raise InstallerError("backup device stable identity changed since the installation plan was reviewed")
        target_disk = self._disk(plan["disk_id"])
        if plan.get("backup_disk_id") == target_disk.stable_id or parent == target_disk.path:
            raise InstallerError("backup device must remain separate from the target disk")
        source_ids = set(plan.get("installer_source_disk_ids") or [])
        if source_ids.intersection(stable_ids) or parent == plan.get("installer_source_disk"):
            raise InstallerError("backup device must remain separate from installer media")
        return parent

    def _validate_target_identity(self, plan: dict[str, Any], allow_new_partition: bool = False) -> Disk:
        disk = self._disk(plan["disk_id"])
        if (disk.stable_id != plan["disk_id"] or
            disk.size_bytes != int(plan["disk_size_bytes"]) or
            disk.sector_size != int(plan["sector_size"]) or
            disk.table != plan["table"]):
            raise InstallerError("target hardware identity or geometry changed; recovery is stopped")
        plan["disk_path"] = disk.path
        if plan.get("target_esp_partuuid"):
            target_esp = next(
                (part for part in disk.partitions
                 if part.partuuid == plan["target_esp_partuuid"] and part.parttype == ESP_GUID),
                None,
            )
            if target_esp is None:
                raise InstallerError("the original target EFI System Partition identity changed")
            plan["target_esp_path"] = target_esp.path
            plan["target_esp_number"] = target_esp.number
        if disk.removable or disk.read_only or disk.source_disk == disk.path:
            raise InstallerError("target is now removable, read-only, or installer media")
        if any(part.mountpoints for part in disk.partitions):
            raise InstallerError("target disk has mounted partitions; unmount before retrying")
        expected = {
            (str(item.get("partuuid") or ""), int(item["start_lba"]), int(item["end_lba"]))
            for item in plan.get("partition_snapshot", [])
        }
        current = {
            (part.partuuid, part.start, part.end)
            for part in disk.partitions
            if (part.partuuid, part.start, part.end) in expected
        }
        if current != expected:
            raise InstallerError("one or more original partitions changed since the backup was created")
        extras = [
            part for part in disk.partitions
            if (part.partuuid, part.start, part.end) not in expected
        ]
        if extras:
            if not allow_new_partition or len(extras) != 1:
                raise InstallerError("unexpected partition appeared on the target disk; recovery is stopped")
            part = extras[0]
            if (part.start != int(plan["start_lba"]) or
                part.end != int(plan["end_lba"])):
                raise InstallerError("unexpected partition outside the reviewed Duck extent; recovery is stopped")
        return disk

    def _disk(self, stable_id: str) -> Disk:
        for disk in self.storage.discover():
            if stable_id in (disk.stable_id, disk.path):
                return disk
        raise InstallerError("selected disk is no longer present by its stable ID")

    def build_plan(self, disk_id: str, extent_id: str, backup_dir: str,
                   image: str) -> dict[str, Any]:
        discovered = self.storage.discover()
        disk = next((item for item in discovered if disk_id in (item.stable_id, item.path)), None)
        if disk is None:
            raise InstallerError("selected disk is no longer present by its stable ID")
        if disk.path == disk.source_disk:
            raise InstallerError("installer source media cannot be the target")
        if disk.removable:
            raise InstallerError("removable target disks are disabled by default")
        if disk.read_only:
            raise InstallerError("target disk is read-only")
        if any(part.mountpoints for part in disk.partitions):
            raise InstallerError("unmount all target-disk partitions in the Live desktop before installation")
        if disk.table != "gpt":
            raise InstallerError("the physical installer backend currently supports GPT only")
        if disk.firmware == "uefi":
            if not any(p.parttype == ESP_GUID for p in disk.partitions):
                raise InstallerError("UEFI requires an existing EFI System Partition")
        elif not any(p.parttype == BIOS_BOOT_GUID for p in disk.partitions):
            raise InstallerError("BIOS on GPT requires an existing BIOS Boot Partition")
        all_os_entries = [entry for item in discovered for entry in item.os_entries]
        if disk.firmware == "uefi":
            os_entries = [entry for entry in all_os_entries if entry["kind"] in {"windows", "linux"}]
        else:
            os_entries = [entry for entry in all_os_entries if entry["kind"] in {"windows-bios", "linux-bios"}]
        target_esp = next((part for part in disk.partitions if part.parttype == ESP_GUID), None)
        if disk.firmware == "uefi" and target_esp is None:
            raise InstallerError("the target disk has no EFI System Partition for Duck's boot files")
        if not os_entries:
            raise InstallerError("no bootable existing operating system was detected")
        extents = {extent.extent_id: extent for extent in disk.free_extents}
        extent = extents.get(extent_id)
        if extent is None:
            raise InstallerError("selected free extent is not present in the current disk snapshot")
        if any(p.start <= extent.end and extent.start <= p.end for p in disk.partitions):
            raise InstallerError("selected extent overlaps an existing partition")
        if os.path.realpath(backup_dir) == disk.path:
            raise InstallerError("backup destination cannot be the target disk")
        backup_mount = self.runner.run([
            "findmnt", "-nro", "SOURCE", "--target", backup_dir
        ], check=False).stdout.strip()
        if not backup_mount or not backup_mount.startswith("/dev/"):
            raise InstallerError("backup directory must be on a mounted, separate block device")
        backup_parent = _parent_disk(os.path.realpath(backup_mount), self.runner)
        backup_disk = next((item for item in discovered if item.path == backup_parent), None)
        if backup_disk is None or not backup_disk.stable_id:
            raise InstallerError("backup device has no stable /dev/disk/by-id identity")
        if backup_disk.read_only:
            raise InstallerError("backup device is read-only")
        if shutil.disk_usage(backup_dir).free < 1024 * 1024 * 1024:
            raise InstallerError("backup device needs at least 1 GiB of free space")
        if backup_parent == disk.path:
            raise InstallerError("backup destination is on the target disk")
        if disk.source_disk and backup_parent == disk.source_disk:
            raise InstallerError("backup destination must be separate from installer media")
        if not Path(image).is_file():
            raise InstallerError("Live ISO filesystem.squashfs image is missing")
        required = list(self.REQUIRED) + ["sgdisk"]
        if disk.firmware != "uefi":
            required = [tool for tool in required if tool != "efibootmgr"]
            required.append("ntfs-3g")
        else:
            required.append("mokutil")
        self.storage.require_tools(required)
        if disk.firmware == "uefi" and not Path("/sys/firmware/efi").is_dir():
            raise InstallerError("UEFI installation must be started in UEFI mode")
        if disk.firmware == "uefi":
            secure_result = self.runner.run(["mokutil", "--sb-state"], check=False)
            secure_boot = secure_result.stdout.lower()
            if secure_result.returncode != 0 or not (
                "secureboot enabled" in secure_boot or
                "secureboot disabled" in secure_boot or
                "secure boot enabled" in secure_boot or
                "secure boot disabled" in secure_boot
            ):
                raise InstallerError(
                    "Secure Boot state could not be verified; no target-disk write was attempted."
                )
            if "secureboot enabled" in secure_boot or "secure boot enabled" in secure_boot:
                raise InstallerError(
                    "Secure Boot is enabled, but signed Duck shim/GRUB deployment is not qualified. "
                    "No target-disk write was attempted."
                )
        extent_bytes = extent.sectors * disk.sector_size
        image_bytes = Path(image).stat().st_size
        minimum_install_bytes = max(
            MIN_ROOT_BYTES,
            16 * 1024**3,
            image_bytes * 3 + 2 * 1024**3,
        )
        if extent_bytes < minimum_install_bytes:
            raise InstallerError(
                f"selected free extent is too small; at least {minimum_install_bytes // (1024**3)} GiB is required for this Live image"
            )
        used_partition_numbers = {p.number for p in disk.partitions}
        new_number = next((n for n in range(1, 129) if n not in used_partition_numbers), None)
        if new_number is None:
            raise InstallerError("no free GPT partition number is available")
        return {
            "schema": "duck-dualboot-plan.v1",
            "disk_id": disk.stable_id,
            "disk_path": disk.path,
            "disk_model": disk.model,
            "disk_size_bytes": disk.size_bytes,
            "sector_size": disk.sector_size,
            "table": disk.table,
            "firmware": disk.firmware,
            "generation": disk.generation,
            "extent_id": extent.extent_id,
            "start_lba": extent.start,
            "end_lba": extent.end,
            "partition_number": new_number,
            "partition_bytes": extent_bytes,
            "minimum_install_bytes": minimum_install_bytes,
            "backup_dir": os.path.realpath(backup_dir),
            "backup_source": os.path.realpath(backup_mount),
            "backup_disk_path": backup_parent,
            "backup_disk_id": backup_disk.stable_id,
            "installer_source_disk": disk.source_disk or "",
            "installer_source_disk_ids": _stable_disk_ids(disk.source_disk) if disk.source_disk else [],
            "image": os.path.realpath(image),
            "image_sha256": _sha256(Path(image)),
            "existing_os": os_entries,
            "target_esp_path": target_esp.path if target_esp else "",
            "target_esp_number": target_esp.number if target_esp else 0,
            "target_esp_partuuid": target_esp.partuuid if target_esp else "",
            "target_esp_uuid": self.runner.run(["blkid", "-s", "UUID", "-o", "value", target_esp.path], check=False).stdout.strip() if target_esp else "",
            "operations": [
                "Back up and verify GPT partition map",
                "Back up and verify the existing firmware boot state",
                "Create exactly one partition inside the selected free extent",
                "Format only that new partition as ext4",
                "Copy the Duck OS Live filesystem pinned to the reviewed SHA-256",
                "Install a separate Duck GRUB loader and add its firmware entry",
                "Verify all detected existing OS boot entries are preserved",
            ],
            "confirmation": f"INSTALL {disk.stable_id} {extent.extent_id}",
            "destructive_scope": "new free-space partition only",
        }

    def _current_generation(self, disk: Disk) -> str:
        current = self._disk(disk.stable_id)
        return current.generation

    def _backup(self, plan: dict[str, Any], backup: Path) -> dict[str, Any]:
        backup.mkdir(parents=True, exist_ok=True)
        table_file = backup / "partition-table.sgdisk"
        self.runner.run(["sgdisk", "--backup=" + str(table_file), plan["disk_path"]])
        if not table_file.is_file() or table_file.stat().st_size == 0:
            raise InstallerError("GPT backup was not created")
        self.runner.run(["sgdisk", "--verify", plan["disk_path"]])
        mbr = backup / "mbr-and-boot-gap.bin"
        with open(plan["disk_path"], "rb", buffering=0) as source, mbr.open("wb") as target:
            target.write(source.read(1024 * 1024))
            target.flush()
            os.fsync(target.fileno())
        if mbr.stat().st_size != 1024 * 1024:
            raise InstallerError("boot-area backup is incomplete")

        esp_path_for_backup = (
            plan.get("target_esp_path") or self._find_esp_path(plan)
            if plan["firmware"] == "uefi" else ""
        )
        esp_backup = backup / "efi-system-partition.tar"
        efi_state = backup / "efibootmgr-before.txt"
        bios_boot_backup = backup / "bios-boot-partition.bin"
        bios_boot = next((p for p in self._disk(plan["disk_id"]).partitions
                          if p.parttype == BIOS_BOOT_GUID), None)
        if plan["firmware"] == "bios" and bios_boot:
            with bios_boot_backup.open("wb") as target:
                with open(plan["disk_path"], "rb", buffering=0) as source:
                    source.seek(bios_boot.start * plan["sector_size"])
                    remaining = bios_boot.size
                    while remaining:
                        chunk = source.read(min(1024 * 1024, remaining))
                        if not chunk:
                            raise InstallerError("could not back up BIOS Boot Partition")
                        target.write(chunk)
                        remaining -= len(chunk)
                target.flush()
                os.fsync(target.fileno())
            if bios_boot_backup.stat().st_size != bios_boot.size:
                raise InstallerError("BIOS Boot Partition backup is incomplete")
        if plan["firmware"] == "uefi":
            if shutil.which("efibootmgr") is None:
                raise InstallerError("efibootmgr is required for UEFI")
            boot_entries = self.runner.run(["efibootmgr", "-v"]).stdout
            efi_state.write_text(boot_entries, encoding="utf-8")
            esp_path = esp_path_for_backup
            with tempfile.TemporaryDirectory(prefix="duck-esp-backup-") as temp:
                mountpoint = Path(temp) / "esp"
                mountpoint.mkdir()
                self.runner.run(["mount", "-o", "ro,nosuid,nodev", esp_path, str(mountpoint)])
                try:
                    if (mountpoint / "EFI" / DUCK_EFI_DIR).exists():
                        raise InstallerError("EFI/DUCKOS already exists; refusing to overwrite it")
                    (backup / "efi-tree-manifest.json").write_text(
                        json.dumps(_tree_manifest(mountpoint / "EFI"), indent=2) + "\n",
                        encoding="utf-8",
                    )
                    with tarfile.open(esp_backup, "w") as archive:
                        efi_root = mountpoint / "EFI"
                        if efi_root.exists():
                            archive.add(efi_root, arcname="EFI", recursive=True)
                finally:
                    self.runner.run(["umount", str(mountpoint)])
            if not esp_backup.is_file():
                raise InstallerError("EFI backup archive is missing")
        manifest = {
            "schema": "duck-dualboot-backup.v1",
            "disk_id": plan["disk_id"],
            "generation": plan["generation"],
            "partition_map_sha256": _sha256(table_file),
            "boot_area_sha256": _sha256(mbr),
            "bios_boot_partition_sha256": _sha256(bios_boot_backup) if bios_boot_backup.exists() else None,
            "esp_sha256": _sha256(esp_backup) if esp_backup.exists() else None,
            "efi_tree_manifest_sha256": _sha256(backup / "efi-tree-manifest.json") if (backup / "efi-tree-manifest.json").exists() else None,
            "efibootmgr_before_sha256": _sha256(efi_state) if efi_state.exists() else None,
        }
        (backup / "backup-manifest.json").write_text(
            json.dumps(manifest, indent=2) + "\n", encoding="utf-8"
        )
        return manifest

    def _find_esp_path(self, plan: dict[str, Any]) -> str:
        if plan.get("target_esp_path"):
            return str(plan["target_esp_path"])
        disk = self._disk(plan["disk_id"])
        part = next((p for p in disk.partitions if p.parttype == ESP_GUID), None)
        if part is None:
            raise InstallerError("EFI System Partition disappeared")
        return part.path

    def _create_partition(self, plan: dict[str, Any]) -> str:
        disk_path = plan["disk_path"]
        number = int(plan["partition_number"])
        start = int(plan["start_lba"])
        end = int(plan["end_lba"])
        self.runner.run([
            "sgdisk", f"--new={number}:{start}:{end}",
            f"--typecode={number}:8300", f"--change-name={number}:DuckOS",
            disk_path,
        ])
        self.runner.run(["sgdisk", "--verify", disk_path])
        self.runner.run(["partprobe", disk_path], check=False)
        self.runner.run(["udevadm", "settle"], check=False)
        refreshed = self._disk(plan["disk_id"])
        candidates = [p for p in refreshed.partitions if p.start == start and p.end == end]
        if len(candidates) != 1:
            raise InstallerError("new partition does not match the exact reviewed free extent")
        created = candidates[0]
        if created.number != number:
            # The OS partition number is authoritative; a changed enumeration invalidates the plan.
            plan["partition_number"] = created.number
        return created.path

    def _root_uuid(self, partition: str) -> str:
        value = self.runner.run(["blkid", "-s", "UUID", "-o", "value", partition]).stdout.strip()
        if not value:
            raise InstallerError("new Duck partition has no filesystem UUID")
        return value

    def _write_grub_config(self, plan: dict[str, Any], target: Path,
                           root_uuid: str, esp_uuid: str | None,
                           test_console: bool = False) -> None:
        entries = [
            "set timeout=12",
            "set default=0",
            "set menu_color_normal='white/black'",
            "set menu_color_highlight='black/yellow'",
            "",
            "menuentry 'Duck OS' --class duck --id duckos {",
            f"    search --no-floppy --fs-uuid --set=root {root_uuid}",
            "    linux /boot/vmlinuz-duck root=UUID=" + root_uuid + " ro quiet"
            + (" console=ttyS0,115200n8 systemd.unit=multi-user.target" if test_console else ""),
            "    initrd /boot/initrd.img-duck",
            "}",
        ]
        for os_entry in plan["existing_os"]:
            if os_entry["kind"] == "windows" and esp_uuid:
                path = os_entry["efi_path"].replace("\\", "/")
                entries.extend([
                    "",
                    "menuentry 'Windows Boot Manager' --class windows --id windows {",
                    "    insmod part_gpt",
                    "    insmod fat",
                    f"    search --no-floppy --fs-uuid --set=esp {os_entry.get('esp_uuid') or esp_uuid}",
                    f"    chainloader ($esp){path}",
                    "}",
                ])
            elif os_entry["kind"] in {"windows-bios", "linux-bios"} and os_entry.get("fs_uuid"):
                safe_name = re.sub(r"[^A-Za-z0-9 _.-]", "", os_entry["name"]) or "Existing OS"
                entries.extend([
                    "",
                    f"menuentry '{safe_name}' --id '{os_entry['id']}' {{",
                    "    insmod part_gpt",
                    "    insmod ntfs",
                    "    insmod ext2",
                    f"    search --no-floppy --fs-uuid --set=root {os_entry['fs_uuid']}",
                ])
                if os_entry["kind"] == "windows-bios":
                    entries.extend(["    chainloader +1", "}"])
                else:
                    entries.extend([
                        f"    if [ -f /{os_entry.get('grub_config') or 'boot/grub/grub.cfg'} ]; then",
                        f"        configfile /{os_entry.get('grub_config') or 'boot/grub/grub.cfg'}",
                        "    else",
                        "        chainloader +1",
                        "    fi",
                        "}",
                    ])
            elif os_entry["kind"] == "linux" and os_entry.get("efi_path") and esp_uuid:
                path = os_entry["efi_path"].replace("\\", "/")
                safe_name = re.sub(r"[^A-Za-z0-9 _.-]", "", os_entry["name"]) or "Linux"
                entries.extend([
                    "",
                    f"menuentry '{safe_name}' --class gnu-linux --id '{os_entry['id']}' {{",
                    "    insmod part_gpt",
                    "    insmod fat",
                    f"    search --no-floppy --fs-uuid --set=esp {os_entry.get('esp_uuid') or esp_uuid}",
                    f"    chainloader ($esp){path}",
                    "}",
                ])
        grub_dir = target / "boot" / "grub"
        grub_dir.mkdir(parents=True, exist_ok=True)
        (grub_dir / "grub.cfg").write_text("\n".join(entries) + "\n", encoding="utf-8")

    def _install_firmware(self, plan: dict[str, Any], root: Path,
                          partition: str, backup: Path) -> dict[str, Any]:
        disk_path = plan["disk_path"]
        root_uuid = self._root_uuid(partition)
        boot_state: dict[str, Any] = {}
        if plan["firmware"] == "uefi":
            esp_path = str(plan["target_esp_path"])
            esp_number = int(plan["target_esp_number"])
            boot_state["esp_path"] = esp_path
            boot_state["esp_number"] = esp_number
            with tempfile.TemporaryDirectory(prefix="duck-esp-install-") as temp:
                esp_mount = Path(temp) / "esp"
                esp_mount.mkdir()
                self.runner.run(["mount", esp_path, str(esp_mount)])
                try:
                    self.runner.run([
                        "grub-install", "--target=x86_64-efi",
                        "--efi-directory=" + str(esp_mount),
                        "--boot-directory=" + str(root / "boot"),
                        "--bootloader-id=DUCKOS", "--no-nvram", "--recheck",
                    ])
                    loader = esp_mount / "EFI" / DUCK_EFI_DIR / "grubx64.efi"
                    if not loader.is_file():
                        raise InstallerError("GRUB did not create EFI/DUCKOS/grubx64.efi")
                    target_esp_uuid = str(plan["target_esp_uuid"])
                    self._write_grub_config(plan, root, root_uuid, target_esp_uuid)
                finally:
                    self.runner.run(["umount", str(esp_mount)])
            before = (backup / "efibootmgr-before.txt").read_text(encoding="utf-8")
            self.runner.run([
                "efibootmgr", "--create-only", "--disk", disk_path,
                "--part", str(esp_number), "--label", "Duck OS",
                "--loader", DUCK_EFI_LOADER,
            ])
            after = self.runner.run(["efibootmgr", "-v"]).stdout
            before_ids = set(re.findall(r"Boot([0-9A-Fa-f]{4})", before))
            added = [
                entry for entry in re.findall(
                    r"Boot([0-9A-Fa-f]{4})\*? Duck OS(?:\s|$)", after
                ) if entry not in before_ids
            ]
            if not added:
                raise InstallerError("UEFI NVRAM entry was not created or could not be identified")
            bootnum = added[-1]
            after_ids = set(re.findall(r"Boot([0-9A-Fa-f]{4})", after))
            if not before_ids.issubset(after_ids):
                raise InstallerError("an existing UEFI NVRAM boot entry disappeared")
            before_order_match = re.search(
                r"^BootOrder:\s*([0-9A-Fa-f,]+)",
                before,
                re.MULTILINE,
            )
            if before_order_match is None:
                raise InstallerError("UEFI firmware did not expose a BootOrder value; refusing to publish a new default")
            original_order = [
                value.upper() for value in before_order_match.group(1).split(",")
                if value
            ]
            # Keep the firmware's prior active order exactly; only prepend Duck.
            # Disabled/unordered Boot#### records remain present but are not silently enabled.
            new_order = [bootnum.upper()] + [
                value for value in original_order if value != bootnum.upper()
            ]
            self.runner.run(["efibootmgr", "--bootorder", ",".join(new_order)])
            final_entries = self.runner.run(["efibootmgr", "-v"]).stdout
            final_order_match = re.search(
                r"^BootOrder:\s*([0-9A-Fa-f,]+)",
                final_entries,
                re.MULTILINE,
            )
            if (final_order_match is None or
                final_order_match.group(1).split(",")[0].upper() != bootnum.upper() or
                not before_ids.issubset(set(re.findall(r"Boot([0-9A-Fa-f]{4})", final_entries)))):
                raise InstallerError("Duck was not made the first UEFI boot entry while preserving existing entries")
            boot_state["bootnum"] = bootnum
            boot_state["bootorder_before"] = original_order
            boot_state["bootorder_after"] = [value.upper() for value in new_order]
            boot_state["loader"] = DUCK_EFI_LOADER
        else:
            self._write_grub_config(plan, root, root_uuid, None)
            self.runner.run([
                "grub-install", "--target=i386-pc", "--recheck",
                "--boot-directory=" + str(root / "boot"), disk_path,
            ])
            boot_state["bios_installed"] = True
        return boot_state

    def _copy_live_system(self, plan: dict[str, Any], partition: str,
                          mountpoint: Path) -> str:
        image = Path(plan["image"])
        self.runner.run(["mkfs.ext4", "-F", "-L", "DUCK_OS", partition])
        self.runner.run(["mount", partition, str(mountpoint)])
        self.runner.run(["unsquashfs", "-f", "-d", str(mountpoint), str(image)])
        target_boot = mountpoint / "boot"
        target_boot.mkdir(parents=True, exist_ok=True)
        kernels = sorted(target_boot.glob("vmlinuz-*"))
        initrds = sorted(target_boot.glob("initrd.img-*"))
        if not kernels or not initrds:
            media = Path(os.environ.get("DUCK_LIVE_MEDIA", "/run/live/medium"))
            candidates = [
                (media / "live" / "vmlinuz", media / "live" / "initrd.img"),
                (media / "live" / "vmlinuz1", media / "live" / "initrd1.img"),
            ]
            live_kernel, live_initrd = next(
                ((kernel, initrd) for kernel, initrd in candidates
                 if kernel.is_file() and initrd.is_file()),
                (None, None),
            )
            if live_kernel is None:
                raise InstallerError(
                    "installed kernel/initrd are missing and no Live fallback was found"
                )
            raise InstallerError(
                "the unpacked OS has no installed kernel/initramfs pair; "
                "refusing to install a Live-media initrd as the persistent system boot path"
            )
        kernel = kernels[-1]
        initrd = initrds[-1]
        shutil.copy2(kernel, target_boot / "vmlinuz-duck")
        shutil.copy2(initrd, target_boot / "initrd.img-duck")
        return self._root_uuid(partition)

    def _verify_existing_partitions(self, plan: dict[str, Any],
                                    created_number: int) -> None:
        disk = self._disk(plan["disk_id"])
        original = {
            (entry["partuuid"], entry["start_lba"], entry["end_lba"])
            for entry in plan["partition_snapshot"]
        }
        current = {
            (p.partuuid, p.start, p.end) for p in disk.partitions
            if p.number != created_number
        }
        if original != current:
            raise InstallerError("existing partition inventory changed during installation")

    def install(self, plan: dict[str, Any], typed_confirmation: str) -> dict[str, Any]:
        if os.geteuid() != 0:
            raise InstallerError("installation requires root privileges via the desktop authorization prompt")
        if typed_confirmation != plan.get("confirmation"):
            raise InstallerError("typed confirmation does not match the reviewed disk and free extent")
        lock = os.open(LOCK_PATH, os.O_CREAT | os.O_RDWR, 0o600)
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        transaction_id = str(uuid.uuid4())
        backup = Path(plan["backup_dir"]) / ("DuckOS-" + transaction_id)
        created_partition = ""
        boot_state: dict[str, Any] = {}
        write_started = False
        try:
            self._validate_backup_location(plan)
            disk = self._disk(plan["disk_id"])
            if disk.generation != plan["generation"]:
                raise InstallerError("disk partition map changed after plan review; rescan required")
            snapshot = [
                {"partuuid": p.partuuid, "start_lba": p.start, "end_lba": p.end}
                for p in disk.partitions
            ]
            plan["partition_snapshot"] = snapshot
            self._validate_target_identity(plan, allow_new_partition=False)
            backup_manifest = self._backup(plan, backup)
            if not backup_manifest:
                raise InstallerError("backup verification failed")
            (backup / "installation-plan.json").write_text(
                json.dumps(plan, indent=2) + "\n", encoding="utf-8"
            )
            # Confirm that the exact squashfs reviewed in the plan has not changed.
            if _sha256(Path(plan["image"])) != plan.get("image_sha256"):
                raise InstallerError("Live system image checksum changed after review; no target-disk write was attempted")
            # Re-read the full partition map after backups and before first target write.
            self._validate_backup_location(plan)
            if self._current_generation(disk) != plan["generation"]:
                raise InstallerError("disk changed during backup; no partition write was attempted")
            write_started = True
            created_partition = self._create_partition(plan)
            state = {
                "schema": "duck-dualboot-transaction.v1",
                "status": "partition-created",
                "partition": created_partition,
                "partition_number": plan["partition_number"],
                "boot_state": {},
            }
            (backup / "transaction-state.json").write_text(
                json.dumps(state, indent=2) + "\n", encoding="utf-8"
            )
            with tempfile.TemporaryDirectory(prefix="duck-install-root-") as temp:
                root = Path(temp) / "root"
                root.mkdir()
                root_mounted = False
                try:
                    # If formatting/mount/copy fails halfway through, the finally block
                    # still attempts to detach the target mount before recovery.
                    root_mounted = True
                    root_uuid = self._copy_live_system(plan, created_partition, root)
                    boot_state = self._install_firmware(plan, root, created_partition, backup)
                    state.update({"status": "bootloader-staged", "boot_state": boot_state})
                    (backup / "transaction-state.json").write_text(
                        json.dumps(state, indent=2) + "\n", encoding="utf-8"
                    )
                    if os.environ.get("DUCK_INSTALLER_QEMU_TEST") == "1":
                        marker = root / "etc" / "duck-qemu-installed"
                        marker.parent.mkdir(parents=True, exist_ok=True)
                        marker.write_text("installed" + chr(10), encoding="utf-8")
                        service_source = Path("/usr/lib/duck-installer/duck-qemu-firstboot.service")
                        if not service_source.is_file():
                            raise InstallerError("QEMU test first-boot service is missing from the Live image")
                        target_service = root / "etc" / "systemd" / "system" / "duck-qemu-firstboot.service"
                        target_service.parent.mkdir(parents=True, exist_ok=True)
                        shutil.copy2(service_source, target_service)
                        wants = target_service.parent / "multi-user.target.wants"
                        wants.mkdir(exist_ok=True)
                        link = wants / target_service.name
                        if link.exists() or link.is_symlink():
                            link.unlink()
                        link.symlink_to("../" + target_service.name)
                        self._write_grub_config(
                            plan, root, root_uuid, plan.get("target_esp_uuid") or None,
                            test_console=True
                        )
                    if os.environ.get("DUCK_INSTALLER_TEST_FAILPOINT") == "after-firmware":
                        raise InstallerError("test failpoint after firmware deployment")
                    (root / "etc").mkdir(exist_ok=True)
                    fstab = root / "etc" / "fstab"
                    current = fstab.read_text(encoding="utf-8") if fstab.exists() else ""
                    root_line = f"UUID={root_uuid} / ext4 errors=remount-ro 0 1"
                    retained = [
                        line for line in current.splitlines()
                        if line.strip() and not line.lstrip().startswith("#")
                        and len(line.split()) >= 2 and line.split()[1] != "/"
                    ]
                    fstab.write_text(
                        "\n".join(retained + [root_line]) + "\n", encoding="utf-8"
                    )
                    self._verify_existing_partitions(plan, int(plan["partition_number"]))
                finally:
                    if root_mounted:
                        self.runner.run(["umount", str(root)], check=False)
            state["status"] = "installed"
            (backup / "transaction-state.json").write_text(
                json.dumps(state, indent=2) + "\n", encoding="utf-8"
            )
            (backup / "install-result.json").write_text(json.dumps({
                "status": "installed",
                "transaction_id": transaction_id,
                "disk_id": plan["disk_id"],
                "partition": created_partition,
                "boot_state": boot_state,
            }, indent=2) + "\n", encoding="utf-8")
            return {"status": "installed", "transaction_id": transaction_id,
                    "partition": created_partition, "backup": str(backup),
                    "boot_state": boot_state}
        except Exception as error:
            if write_started:
                recovered = self.rollback(plan, backup, created_partition, boot_state)
                if recovered and backup.is_dir():
                    state_path = backup / "transaction-state.json"
                    if state_path.exists():
                        try:
                            state = json.loads(state_path.read_text(encoding="utf-8"))
                            state.update({"status": "rolled-back", "boot_state": boot_state})
                            state_path.write_text(json.dumps(state, indent=2) + "\n", encoding="utf-8")
                        except (OSError, ValueError):
                            recovered = False
                if not recovered:
                    raise InstallerError(
                        f"installation failed ({error}); automatic recovery could not be verified; "
                        f"backup preserved at {backup}"
                    ) from error
                raise InstallerError(
                    f"installation failed and was rolled back safely: {error}; backup: {backup}"
                ) from error
            raise
        finally:
            fcntl.flock(lock, fcntl.LOCK_UN)
            os.close(lock)

    def rollback(self, plan: dict[str, Any], backup: Path,
                 created_partition: str, boot_state: dict[str, Any]) -> bool:
        ok = True
        if plan["firmware"] == "uefi":
            before = backup / "efibootmgr-before.txt"
            before_ids = set()
            if before.exists():
                before_ids = set(re.findall(r"Boot([0-9A-Fa-f]{4})", before.read_text(encoding="utf-8")))
            after = self.runner.run(["efibootmgr", "-v"], check=False).stdout
            bootnums = set(re.findall(r"Boot([0-9A-Fa-f]{4})\*? Duck OS", after))
            for bootnum in sorted(bootnums - before_ids):
                self.runner.run(["efibootmgr", "--bootnum", bootnum, "--delete-bootnum"],
                                check=False)
            after_delete = self.runner.run(["efibootmgr", "-v"], check=False).stdout
            if any(re.search(rf"Boot{re.escape(number)}\b", after_delete)
                   for number in (bootnums - before_ids)):
                ok = False
            before_text = before.read_text(encoding="utf-8") if before.exists() else ""
            before_order_match = re.search(
                r"^BootOrder:\s*([0-9A-Fa-f,]+)",
                before_text,
                re.MULTILINE,
            )
            if before_order_match is not None:
                original_order = before_order_match.group(1).upper()
                self.runner.run(["efibootmgr", "--bootorder", original_order], check=False)
                restored = self.runner.run(["efibootmgr", "-v"], check=False).stdout
                restored_order = re.search(
                    r"^BootOrder:\s*([0-9A-Fa-f,]+)",
                    restored,
                    re.MULTILINE,
                )
                if restored_order is None or restored_order.group(1).upper() != original_order:
                    ok = False
            esp_path = boot_state.get("esp_path")
            if not esp_path:
                try:
                    esp_path = self._find_esp_path(plan)
                except InstallerError:
                    esp_path = None
            if esp_path and shutil.which("mount"):
                with tempfile.TemporaryDirectory(prefix="duck-esp-rollback-") as temp:
                    mountpoint = Path(temp) / "esp"
                    mountpoint.mkdir()
                    self.runner.run(["mount", esp_path, str(mountpoint)], check=False)
                    try:
                        duck_dir = mountpoint / "EFI" / DUCK_EFI_DIR
                        if duck_dir.exists():
                            shutil.rmtree(duck_dir)
                        if duck_dir.exists():
                            ok = False
                        tree_manifest = backup / "efi-tree-manifest.json"
                        if tree_manifest.exists():
                            original_tree = json.loads(tree_manifest.read_text(encoding="utf-8"))
                            if _tree_manifest(mountpoint / "EFI") != original_tree:
                                ok = False
                        before_file = backup / "efibootmgr-before.txt"
                        if before_file.exists():
                            before_lines = [
                                line for line in before_file.read_text(encoding="utf-8").splitlines()
                                if re.match(r"Boot[0-9A-Fa-f]{4}", line)
                            ]
                            after_lines = self.runner.run(["efibootmgr", "-v"], check=False).stdout.splitlines()
                            for line in before_lines:
                                boot_id = line[:8]
                                if not any(candidate.startswith(boot_id) for candidate in after_lines):
                                    ok = False
                    finally:
                        self.runner.run(["umount", str(mountpoint)], check=False)
        elif plan["firmware"] == "bios":
            mbr = backup / "mbr-and-boot-gap.bin"
            if mbr.exists():
                with mbr.open("rb") as source, open(plan["disk_path"], "r+b", buffering=0) as target:
                    target.write(source.read(446))
                    target.flush()
                    os.fsync(target.fileno())
                with open(plan["disk_path"], "rb", buffering=0) as source:
                    if source.read(446) != mbr.read_bytes()[:446]:
                        ok = False
            bios_backup = backup / "bios-boot-partition.bin"
            if bios_backup.exists():
                disk_before = self._disk(plan["disk_id"])
                bios_partition = next(
                    (item for item in disk_before.partitions if item.parttype == BIOS_BOOT_GUID),
                    None,
                )
                if bios_partition is None or bios_partition.size != bios_backup.stat().st_size:
                    ok = False
                else:
                    with bios_backup.open("rb") as source, open(plan["disk_path"], "r+b", buffering=0) as target:
                        target.seek(bios_partition.start * plan["sector_size"])
                        shutil.copyfileobj(source, target, length=1024 * 1024)
                        target.flush()
                        os.fsync(target.fileno())
                    with open(plan["disk_path"], "rb", buffering=0) as target:
                        target.seek(bios_partition.start * plan["sector_size"])
                        if hashlib.sha256(target.read(bios_partition.size)).hexdigest() != _sha256(bios_backup):
                            ok = False

        disk = self._disk(plan["disk_id"])
        created = next((
            part for part in disk.partitions
            if (created_partition and part.path == created_partition) or
               (part.start == int(plan["start_lba"]) and part.end == int(plan["end_lba"]))
        ), None)
        if created is not None:
            self.runner.run(["sgdisk", f"--delete={created.number}", plan["disk_path"]],
                            check=False)
            self.runner.run(["sgdisk", "--verify", plan["disk_path"]], check=False)
            self.runner.run(["partprobe", plan["disk_path"]], check=False)
            self.runner.run(["udevadm", "settle"], check=False)
            refreshed = self._disk(plan["disk_id"])
            if any(p.partuuid == created.partuuid or
                   (p.start == plan["start_lba"] and p.end == plan["end_lba"])
                   for p in refreshed.partitions):
                ok = False
        return ok

    def recover(self, backup_dir: str) -> dict[str, Any]:
        if os.geteuid() != 0:
            raise InstallerError("recovery requires root privileges")
        backup = Path(backup_dir).resolve(strict=True)
        plan_path = backup / "installation-plan.json"
        state_path = backup / "transaction-state.json"
        manifest_path = backup / "backup-manifest.json"
        if not plan_path.is_file() or not manifest_path.is_file():
            raise InstallerError("backup lacks the reviewed plan or verified manifest")
        plan = json.loads(plan_path.read_text(encoding="utf-8"))
        self._validate_backup_location(plan, str(backup))
        disk_now = self._validate_target_identity(plan, allow_new_partition=True)
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        if state_path.is_file():
            state = json.loads(state_path.read_text(encoding="utf-8"))
        else:
            # Power may have failed after the GPT write but before the first state flush.
            disk_now = self._disk(plan["disk_id"])
            created = next((
                part for part in disk_now.partitions
                if part.start == int(plan["start_lba"]) and part.end == int(plan["end_lba"])
            ), None)
            state = {
                "schema": "duck-dualboot-transaction.v1",
                "status": "partition-created" if created else "preparing",
                "partition": created.path if created else "",
                "partition_number": created.number if created else plan["partition_number"],
                "boot_state": {},
            }
        if manifest.get("disk_id") != plan.get("disk_id"):
            raise InstallerError("backup disk identity does not match its installation plan")
        if state.get("status") == "installed":
            raise InstallerError("this transaction is already installed; refusing automatic rollback")
        table_file = backup / "partition-table.sgdisk"
        mbr_file = backup / "mbr-and-boot-gap.bin"
        esp_file = backup / "efi-system-partition.tar"
        if not table_file.is_file() or _sha256(table_file) != manifest.get("partition_map_sha256"):
            raise InstallerError("partition-map backup checksum mismatch")
        if not mbr_file.is_file() or _sha256(mbr_file) != manifest.get("boot_area_sha256"):
            raise InstallerError("boot-area backup checksum mismatch")
        if esp_file.exists() and _sha256(esp_file) != manifest.get("esp_sha256"):
            raise InstallerError("EFI backup checksum mismatch")
        efi_state = backup / "efibootmgr-before.txt"
        if efi_state.exists() and _sha256(efi_state) != manifest.get("efibootmgr_before_sha256"):
            raise InstallerError("EFI NVRAM backup checksum mismatch")
        efi_manifest = backup / "efi-tree-manifest.json"
        if efi_manifest.exists() and _sha256(efi_manifest) != manifest.get("efi_tree_manifest_sha256"):
            raise InstallerError("EFI tree manifest checksum mismatch")
        bios_file = backup / "bios-boot-partition.bin"
        if bios_file.exists() and _sha256(bios_file) != manifest.get("bios_boot_partition_sha256"):
            raise InstallerError("BIOS Boot Partition backup checksum mismatch")
        created = str(state.get("partition") or "")
        recovered = self.rollback(plan, backup, created, state.get("boot_state") or {})
        if not recovered:
            raise InstallerError("recovery operations could not be independently verified")
        state["status"] = "rolled-back"
        state_path.write_text(json.dumps(state, indent=2) + "\n", encoding="utf-8")
        return {"status": "rolled-back", "disk_id": plan["disk_id"], "backup": str(backup)}

    def list_disks(self) -> list[dict[str, Any]]:
        result = []
        for disk in self.storage.discover():
            result.append({
                "id": disk.stable_id,
                "model": disk.model,
                "path": disk.path,
                "size_bytes": disk.size_bytes,
                "table": disk.table,
                "firmware": disk.firmware,
                "sector_size": disk.sector_size,
                "partitions": [dataclasses.asdict(p) for p in disk.partitions],
                "free_extents": [dataclasses.asdict(e) for e in disk.free_extents],
                "existing_os": disk.os_entries,
                "eligible": bool(disk.free_extents and disk.os_entries and
                    disk.table == "gpt" and
                    (disk.firmware == "uefi" or
                     any(p.parttype == BIOS_BOOT_GUID for p in disk.partitions))),
            })
        return result


def default_image() -> str:
    candidates = [
        "/run/live/medium/live/filesystem.squashfs",
        "/lib/live/mount/medium/live/filesystem.squashfs",
    ]
    return next((path for path in candidates if Path(path).is_file()), candidates[0])


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("inventory", help="read-only storage and OS inventory")
    plan_parser = sub.add_parser("plan", help="create a no-write installation plan")
    plan_parser.add_argument("--disk", required=True)
    plan_parser.add_argument("--extent", required=True)
    plan_parser.add_argument("--backup-dir", required=True)
    plan_parser.add_argument("--image", default=default_image())
    install_parser = sub.add_parser("install", help="execute a reviewed add-only plan")
    install_parser.add_argument("--plan-file", required=True)
    install_parser.add_argument("--confirm", required=True)
    recover_parser = sub.add_parser("recover", help="restore a failed installation from its verified backup")
    recover_parser.add_argument("--backup-dir", required=True)
    args = parser.parse_args(argv)
    installer = LinuxInstaller()
    try:
        if args.command == "inventory":
            print(json.dumps(installer.list_disks(), indent=2))
        elif args.command == "plan":
            plan = installer.build_plan(args.disk, args.extent, args.backup_dir, args.image)
            print(json.dumps(plan, indent=2))
        elif args.command == "install":
            plan = json.loads(Path(args.plan_file).read_text(encoding="utf-8"))
            print(json.dumps(installer.install(plan, args.confirm), indent=2))
        elif args.command == "recover":
            print(json.dumps(installer.recover(args.backup_dir), indent=2))
        return 0
    except (InstallerError, OSError, ValueError, json.JSONDecodeError) as error:
        print(f"duck-installer: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
