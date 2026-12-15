"""Privileged Linux installation backend for DAK Setup.

The backend is deliberately strict: it accepts only a signed, installable
Linux root-filesystem archive; it re-identifies the target immediately before
writing; it requires an external recovery directory and an exact destructive
confirmation; and it journals every irreversible phase.

This is a user-space installer backend, not a disk driver and not a substitute
for the still-incomplete native DAK kernel/runtime. The installed payload must
provide a bootable Linux kernel + initramfs + GRUB userspace until DAK's native
kernel can mount a root filesystem and launch its service manager.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
import fcntl
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import pwd
import re
import shutil
import stat
import subprocess
import tarfile
import tempfile
import time
from typing import Callable, Iterable, Sequence

from .core import (
    Disk,
    GIB,
    MIB,
    InstallationPlan,
    Partition,
    PlanError,
    build_partition_layout,
    validate_language,
    validate_timezone,
)

EFI_TYPE_GUID = "C12A7328-F81F-11D2-BA4B-00A0C93EC93B"
LINUX_TYPE_GUID = "0FC63DAF-8483-4772-8E79-3D69D8477DE4"
BIOS_BOOT_TYPE_GUID = "21686148-6449-6E6F-744E-656564454649"
GPT_RESERVE_BYTES = 16 * MIB
ROOTFS_SCHEMA = "dak.install-rootfs/v1"
MAX_MANIFEST_BYTES = 1024 * 1024
MAX_ARCHIVE_MEMBERS = 2_000_000
MAX_PATH_BYTES = 4096
TRUSTED_KEY_DEFAULT = Path("/usr/share/dak/keys/installer-release.pem")
INSTALL_LOCK = Path("/run/lock/dak-installer.lock")

ProgressCallback = Callable[[str, str], None]
CommandRunner = Callable[..., subprocess.CompletedProcess[str]]


class InstallerError(RuntimeError):
    """A safe-to-display installer failure."""


@dataclass(frozen=True, slots=True)
class DiskIdentity:
    path: str
    size_bytes: int
    serial: str
    wwn: str
    major_minor: str
    logical_sector_bytes: int
    model: str
    transport: str
    removable: bool
    read_only: bool

    def confirmation_phrase(self) -> str:
        serial = self.serial or "NO-SERIAL"
        return f"ERASE {self.path} {serial} {self.size_bytes}"


@dataclass(frozen=True, slots=True)
class ImageManifest:
    manifest_path: Path
    payload_path: Path
    payload_sha256: str
    payload_unpacked_bytes: int
    architecture: str
    firmware: tuple[str, ...]
    product_version: str
    signature_path: Path
    trusted_key_path: Path


@dataclass(frozen=True, slots=True)
class InstallPlan:
    disk: DiskIdentity
    allocation_bytes: int
    firmware: str
    language: str
    timezone: str
    keyboard: str
    partitions: tuple[Partition, ...]
    schema: str = "dak.install-plan/v1"

    def to_json(self) -> str:
        data = {
            "schema": self.schema,
            "disk": asdict(self.disk),
            "allocation_bytes": self.allocation_bytes,
            "firmware": self.firmware,
            "language": self.language,
            "timezone": self.timezone,
            "keyboard": self.keyboard,
            "partitions": [asdict(partion for partion in self.partitions],
        }
        return json.dumps(data, ensure_ascii=False, indent=2) + "\n"

    @classmethod
    def from_json(cls, payload: str) -> "InstallPlan:
        try:
            raw = json.loads(payload)
            if not isinstance(raw, dict) or raw.get("schema") != "dak.install-plan/v1":
                raise ValueError("wrong plan schema")
            disk = DiskIdentity(**raw["disk"])
            parts = tuple(Partition(**part) for part in raw["partitions"])
            result = cls(
                disk=disk,
                allocation_bytes=int(raw["allocation_bytes"]),
                firmware=str(raw["firmware"]),
                language=str(raw["language"]),
                timezone=str(raw["timezone"]),
                keyboard=str(raw["keyboard"]),
                partitions=parts,
            )
        except (KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
            raise InstallerError(f"Invalid installation plan: {error}") from error
        validate_install_plan(result)
        return result


def _run(
    args: Sequence[str],
    *,
    input_text: str | None = None,
    check: bool = True,
    runner: CommandRunner = subprocess.run,
    timeout: int = 120,
) -> subprocess.CompletedProcess[str]:
    try:
        result = runner(
            list(args),
            input=input_text,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
            timeout=timeout,
            env={**os.environ, "LC_ALL": "C"},
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise InstallerError(f"Cannot run {args[0]}: {error}") from error
    if check and result.returncode != 0:
        detail = (result.stderr or result.stdout or "no diagnostic").strip()
        raise InstallerError("{args[0]} failed ({result.returncode}): {detail-2000:}")
    return result


def _require_tools(names: Iterable[str]) -> None:
    missing = [name for name in names if shutil.which(name) is None]
    if missing:
        raise InstallerError("Missing live-environment tools: " + ", ".join(missing))


def _str(value: object) -> str:
    return value.strip() if isinstance(value, str) else ""


def _collect_mountpoints(node: dict) -> tuple[str, ...]:
    values: set[str] = set()
    raw = node.get("mountpoints")
    if isinstance(raw, list):
        values.update(value for value in raw if isinstance(value, str) and value)
    elif isinstance(raw, str) and raw:
        values.add(raw)
    point = node.get("mountpoint")
    if isinstance(point, str) and point:
        values.add(point)
    children = node.get("children")
    if isinstance(children, list):
        for child in children:
            if isinstance(child, dict):
                values.update(_collect_mountpoints(child))
    return tuple(sorted(values))


def _disk_from_lsblk(node: dict) -> Disk:
    size = node.get("size")
    sector = node.get("log-sec", node.get("log_sec", 512))
    if isinstance(size, bool) or not isinstance(size, int) or size <= 0:
        raise PlanError("lsblk returned an invalid disk capacity")
    if isinstance(sector, bool) or not isinstance(sector, int) or sector not in (512, 4096):
        raise PlanError("Disk logical sector size must be 512 or 4096 bytes")
    path = _str(node.get("path")) or _str(node.get("name"))
    if not path.startswith("/"):
        raise PlanError("lsblk returned a non-absolute disk path")
    return Disk(
        path=path,
        size_bytes=size,
        model=_str(node.get("model")) or "Unknown device",
        transport=_str(node.get("tran")).lower(),
        removable=bool(node.get("rm", False)),
        read_only=bool(node.get("ro", False)),
        mountpoints=_collect_mountpoints(node),
        serial=_str(node.get("serial")),
        wwn=_str(node.get("wwn")),
        major_minor=_str(node.get("maj:min")),
        logical_sector_bytes=sector,
    )


def discover_disks(*, runner: CommandRunner = subprocess.run) -> list[Disk]:
    """Return real whole-disk devices; no synthetic or UI-derived devices."""
    result = _run(
        [
            "lsblk", "--json", "--bytes", "--paths",
            "--output", "NAME,PATH,TYPE,SIZE,MODEL,SERIAL,WWN,TRAN,RM,RO,MAJ:MIN,LOG-SEC,MOUNTPOINTS,PKNAME,FSTYPE,PTTYPE",
        ],
        runner=runner,
    )
    try:
        payload = json.loads(result.stdout)
    except json.JSONDecodeError as error:
        raise InstallerError("lsblk returned malformed JSON") from error
    nodes = payload.get("blockdevices") if isinstance(payload, dict) else None
    if not isinstance(nodes, list):
        raise InstallerError("lsblk response has no blockdevices list")
    disks: list[Disk] = []
    for node in nodes:
        if not isinstance(node, dict) or node.get("type") != "disk":
            continue
        try:
            disks.append(_disk_from_lsblk(node))
        except PlanError:
            continue
    return sorted(disks, key=lambda disk: (disk.removable, disk.path))


def disk_identity(disk: Disk) -> DiskIdentity:
    return DiskIdentity(
        path=disk.path,
        size_bytes=disk.size_bytes,
        serial=disk.serial,
        wwn=disk.wwn,
        major_minor=disk.major_minor,
        logical_sector_bytes=disk.logical_sector_bytes,
        model=disk.model,
        transport=disk.transport,
        removable=disk.removable,
        read_only=disk.read_only,
    )


def build_install_plan(
    disk: Disk,
    *,
