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
