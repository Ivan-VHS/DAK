#!/usr/bin/env python3
"""Safe Duck disk-layout and EFI staging utility.

This tool intentionally writes only regular disk-image files. It does not
open block devices, format a root filesystem, or claim to install a runnable
Duck system while the kernel storage/VFS/userspace path is incomplete.
"""
from __future__ import annotations

import argparse
import binascii
import json
import os
import stat
import struct
import sys
import uuid
from dataclasses import asdict, dataclass
from pathlib import Path
from shutil import copy2

SECTOR = 512
ALIGN_SECTORS = 2048
ENTRY_COUNT = 128
ENTRY_SIZE = 128
TABLE_BYTES = ENTRY_COUNT * ENTRY_SIZE
TABLE_SECTORS = TABLE_BYTES // SECTOR
HEADER_SIZE = 92
ESP_TYPE = uuid.UUID("C12A7328-F81F-11D2-BA4B-00A0C93EC93B")
LINUX_TYPE = uuid.UUID("0FC63DAF-8483-4772-8E79-3D69D8477DE4")


class InstallerError(RuntimeError):
    pass


@dataclass(frozen=True)
class Partition:
    index: int
    name: str
    type_guid: str
    unique_guid: str
    first_lba: int
    last_lba: int
    attributes: int = 0


def align_up(value: int, alignment: int) -> int:
    if alignment <= 0 or alignment & (alignment - 1):
        raise InstallerError("alignment must be a positive power of two")
    return (value + alignment - 1) & ~(alignment - 1)


def layout_for_bytes(image_bytes: int, esp_mib: int = 512) -> list[Partition]:
    if image_bytes <= 0 or image_bytes % SECTOR:
        raise InstallerError("image size must be a positive multiple of 512 bytes")
    if esp_mib < 128 or esp_mib > 4096:
        raise InstallerError("EFI system partition size must be between 128 and 4096 MiB")
    sectors = image_bytes // SECTOR
    if sectors < 4 * 1024 * 1024:
        raise InstallerError("target image must be at least 2 GiB")
    first_usable = 2 + TABLE_SECTORS
    last_usable = sectors - TABLE_SECTORS - 2
    esp_start = align_up(first_usable, ALIGN_SECTORS)
    esp_count = (esp_mib * 1024 * 1024) // SECTOR
    esp_last = esp_start + esp_count - 1
    root_start = align_up(esp_last + 1, ALIGN_SECTORS)
    if root_start > last_usable:
        raise InstallerError("target image is too small for the selected EFI partition")
    disk_guid = uuid.uuid4()
    return [
        Partition(1, "Duck EFI", str(ESP_TYPE), str(uuid.uuid4()),
                  esp_start, esp_last),
        Partition(2, "Duck System", str(LINUX_TYPE), str(uuid.uuid4()),
                  root_start, last_usable),
    ]


def _entry_bytes(partitions: list[Partition]) -> bytes:
    table = bytearray(TABLE_BYTES)
    for part in partitions:
        offset = (part.index - 1) * ENTRY_SIZE
        name = part.name.encode("utf-16le")
        if len(name) > 72:
            raise InstallerError("GPT partition name is too long")
        entry = struct.pack(
            "<16s16sQQQ",
            uuid.UUID(part.type_guid).bytes_le,
            uuid.UUID(part.unique_guid).bytes_le,
            part.first_lba,
            part.last_lba,
            part.attributes,
        ) + name.ljust(72, b"\0")
        table[offset:offset + ENTRY_SIZE] = entry
    return bytes(table)


def _header(current: int, backup: int, first_usable: int, last_usable: int,
            disk_guid: uuid.UUID, table_lba: int, table_crc: int) -> bytes:
    raw = struct.pack(
        "<8sIIIIQQQQ16sQIII",
        b"EFI PART", 0x00010000, HEADER_SIZE, 0, 0,
        current, backup, first_usable, last_usable,
        disk_guid.bytes_le, table_lba, ENTRY_COUNT, ENTRY_SIZE, table_crc,
    )
    checksum = binascii.crc32(raw) & 0xFFFFFFFF
    raw = raw[:16] + struct.pack("<I", checksum) + raw[20:]
    return raw.ljust(SECTOR, b"\0")


def write_gpt_image(image_path: Path, esp_mib: int = 512) -> list[Partition]:
    image_path = image_path.resolve(strict=True)
    info = image_path.stat()
    if not stat.S_ISREG(info.st_mode):
        raise InstallerError("refusing to write a block device or non-regular target")
    if info.st_size == 0:
        raise InstallerError("target image is empty")
    parts = layout_for_bytes(info.st_size, esp_mib)
    sectors = info.st_size // SECTOR
    first_usable = 2 + TABLE_SECTORS
    last_usable = sectors - TABLE_SECTORS - 2
    table = _entry_bytes(parts)
    table_crc = binascii.crc32(table) & 0xFFFFFFFF
    disk_guid = uuid.uuid4()
    primary = _header(1, sectors - 1, first_usable, last_usable,
                      disk_guid, 2, table_crc)
    backup_table_lba = sectors - 1 - TABLE_SECTORS
    backup = _header(sectors - 1, 1, first_usable, last_usable,
                     disk_guid, backup_table_lba, table_crc)

    mbr = bytearray(SECTOR)
    mbr[446:462] = struct.pack(
        "<B3sB3sII", 0, b"\0\x02\0", 0xEE, b"\xff\xff\xff",
        1, min(sectors - 1, 0xFFFFFFFF),
    )
    mbr[510:512] = b"\x55\xaa"

    with image_path.open("r+b", buffering=0) as stream:
        stream.seek(0)
        stream.write(mbr)
        stream.seek(SECTOR)
        stream.write(primary)
        stream.seek(2 * SECTOR)
        stream.write(table)
        stream.seek(backup_table_lba * SECTOR)
        stream.write(table)
        stream.seek((sectors - 1) * SECTOR)
        stream.write(backup)
        stream.flush()
        os.fsync(stream.fileno())
    return parts


def verify_gpt_image(image_path: Path) -> dict:
    image_path = image_path.resolve(strict=True)
    info = image_path.stat()
    if not stat.S_ISREG(info.st_mode) or info.st_size % SECTOR:
        raise InstallerError("verification target must be a regular sector-aligned image")
    sectors = info.st_size // SECTOR
    with image_path.open("rb") as stream:
        mbr = stream.read(SECTOR)
        if mbr[510:512] != b"\x55\xaa" or mbr[450] != 0xEE:
            raise InstallerError("protective MBR is missing or invalid")

        def read_header(lba: int) -> tuple[bytes, tuple]:
            stream.seek(lba * SECTOR)
            block = stream.read(SECTOR)
            if len(block) != SECTOR or block[:8] != b"EFI PART":
                raise InstallerError(f"GPT header missing at LBA {lba}")
            fields = struct.unpack("<8sIIIIQQQQ16sQIII", block[:HEADER_SIZE])
            if fields[2] != HEADER_SIZE:
                raise InstallerError("unsupported GPT header size")
            expected = fields[3]
            candidate = bytearray(block[:HEADER_SIZE])
            candidate[16:20] = b"\0" * 4
            actual = binascii.crc32(candidate) & 0xFFFFFFFF
            if expected != actual:
                raise InstallerError(f"GPT header CRC mismatch at LBA {lba}")
            count, size, table_crc = fields[11], fields[12], fields[13]
            if count != ENTRY_COUNT or size != ENTRY_SIZE:
                raise InstallerError("unsupported GPT partition-entry geometry")
            stream.seek(fields[10] * SECTOR)
            table = stream.read(count * size)
            if len(table) != count * size or (binascii.crc32(table) & 0xFFFFFFFF) != table_crc:
                raise InstallerError("GPT partition-entry table CRC mismatch")
            return block, fields

        _, primary = read_header(1)
        _, backup = read_header(sectors - 1)
        if primary[5] != 1 or primary[6] != sectors - 1:
            raise InstallerError("primary GPT header LBA relationship is invalid")
        if backup[5] != sectors - 1 or backup[6] != 1:
            raise InstallerError("backup GPT header LBA relationship is invalid")
        if primary[9] != backup[9]:
            raise InstallerError("primary and backup GPT disk identifiers differ")
        return {
            "image": str(image_path),
            "bytes": info.st_size,
            "sectors": sectors,
            "disk_guid": str(uuid.UUID(bytes_le=primary[9])),
            "partition_table_crc32": f"{primary[13]:08x}",
            "primary_header_crc32": f"{primary[3]:08x}",
            "backup_header_crc32": f"{backup[3]:08x}",
            "status": "gpt-verified",
        }


def stage_efi(esp_root: Path, efi_loader: Path, limine_conf: Path,
              kernel: Path | None = None, initramfs: Path | None = None) -> list[str]:
    esp_root.mkdir(parents=True, exist_ok=True)
    if not esp_root.is_dir():
        raise InstallerError("ESP staging root is not a directory")
    loader = efi_loader.resolve(strict=True)
    config = limine_conf.resolve(strict=True)
    efi_dir = esp_root / "EFI" / "BOOT"
    boot_dir = esp_root / "boot"
    efi_dir.mkdir(parents=True, exist_ok=True)
    boot_dir.mkdir(parents=True, exist_ok=True)
    copy2(loader, efi_dir / "BOOTX64.EFI")
    copy2(config, esp_root / "limine.conf")
    staged = ["EFI/BOOT/BOOTX64.EFI", "limine.conf"]
    if kernel is not None:
        copy2(kernel.resolve(strict=True), boot_dir / "dak.elf")
        staged.append("boot/dak.elf")
    if initramfs is not None:
        copy2(initramfs.resolve(strict=True), boot_dir / "duck-initramfs.cpio")
        staged.append("boot/duck-initramfs.cpio")
    return staged


def command_plan(args: argparse.Namespace) -> int:
    target = Path(args.image)
    size = target.stat().st_size if target.exists() else args.size_mib * 1024 * 1024
    parts = layout_for_bytes(size, args.esp_mib)
    print(json.dumps({
        "target": str(target),
        "bytes": size,
        "mode": "plan-only",
        "partitions": [asdict(part) for part in parts],
        "limitations": [
            "regular disk-image files only; block devices are refused",
            "GPT only: partition formatting and root filesystem population are not implemented",
            "AHCI/NVMe kernel drivers, kernel VFS and PID 1 are not yet integrated",
        ],
    }, indent=2))
    return 0


def command_partition(args: argparse.Namespace) -> int:
    target = Path(args.image)
    if not args.apply:
        raise InstallerError("partitioning is dry-run by default; pass --apply explicitly")
    if not args.confirm_image_write:
        raise InstallerError("pass --confirm-image-write to acknowledge image modification")
    if not target.exists():
        if not args.create_image:
            raise InstallerError("image does not exist; use --create-image with --size-mib")
        if args.size_mib < 2048:
            raise InstallerError("--size-mib must be at least 2048")
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as stream:
            stream.truncate(args.size_mib * 1024 * 1024)
    elif args.create_image:
        raise InstallerError("--create-image refuses to overwrite an existing file")
    parts = write_gpt_image(target, args.esp_mib)
    print(json.dumps({
        "verification": verify_gpt_image(target),
        "partitions": [asdict(part) for part in parts],
        "next_required_steps": [
            "format ESP as FAT32 using a separately qualified formatter",
            "stage Limine UEFI files and signed release manifest",
            "format and populate a Duck-supported root filesystem",
            "install a boot entry and verify a reboot from the installed disk",
        ],
    }, indent=2))
    return 0


def command_verify(args: argparse.Namespace) -> int:
    print(json.dumps(verify_gpt_image(Path(args.image)), indent=2))
    return 0


def command_stage_efi(args: argparse.Namespace) -> int:
    staged = stage_efi(Path(args.esp_root), Path(args.efi_loader),
                       Path(args.limine_conf),
                       Path(args.kernel) if args.kernel else None,
                       Path(args.initramfs) if args.initramfs else None)
    print(json.dumps({"status": "efi-files-staged", "files": staged}, indent=2))
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    plan = sub.add_parser("plan", help="print a non-destructive partition plan")
    plan.add_argument("--image", required=True)
    plan.add_argument("--size-mib", type=int, default=8192)
    plan.add_argument("--esp-mib", type=int, default=512)
    plan.set_defaults(func=command_plan)

    partition = sub.add_parser("partition-image", help="write GPT to a regular image file")
    partition.add_argument("--image", required=True)
    partition.add_argument("--size-mib", type=int, default=8192)
    partition.add_argument("--esp-mib", type=int, default=512)
    partition.add_argument("--create-image", action="store_true")
    partition.add_argument("--apply", action="store_true")
    partition.add_argument("--confirm-image-write", action="store_true")
    partition.set_defaults(func=command_partition)

    verify = sub.add_parser("verify-image", help="verify protective MBR and primary/backup GPT")
    verify.add_argument("--image", required=True)
    verify.set_defaults(func=command_verify)

    stage = sub.add_parser("stage-efi", help="stage Limine UEFI files into a mounted ESP directory")
    stage.add_argument("--esp-root", required=True)
    stage.add_argument("--efi-loader", required=True)
    stage.add_argument("--limine-conf", required=True)
    stage.add_argument("--kernel")
    stage.add_argument("--initramfs")
    stage.set_defaults(func=command_stage_efi)
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except (OSError, InstallerError, ValueError) as error:
        print(f"duck-installer: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
