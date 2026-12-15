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
    allocation_bytes: int,
    firmware: str,
    language: str,
    timezone: str,
    keyboard: str,
) -> InstallPlan:
    if not disk.safe_for_preview:
        raise InstallerError("Selected disk is mounted or read-only")
    if disk.logical_sector_bytes not in (512, 4096):
        raise InstallerError("Unsupported logical sector geometry")
    validate_language(language)
    validate_timezone(timezone)
    if keyboard not in {"us", "ua", "ru", "uk,us", "us,ua"}:
        raise InstallerError("Unsupported keyboard layout")
    if firmware not in {"uefi", "bios"}:
        raise InstallerError("Firmware mode must be uefi or bios")
    usable_bytes = (disk.size_bytes - GPT_RESERVE_BYTES) // MIB * MIB
    if allocation_bytes > usable_bytes:
        raise InstallerError("Selected allocation leaves no room for backup GPT metadata")
    partitions = tuple(build_partition_layout(usable_bytes, allocation_bytes, firmware))
    for part in partitions:
        if part.start_byte % disk.logical_sector_bytes or part.length_bytes % disk.logical_sector_bytes:
            raise InstallerError("Partition plan is not aligned to this disk's logical sectors")
    result = InstallPlan(
        disk=disk_identity(disk),
        allocation_bytes=allocation_bytes,
        firmware=firmware,
        language=language,
        timezone=timezone,
        keyboard=keyboard,
        partitions=partitions,
    )
    validate_install_plan(result)
    return result


def validate_install_plan(plan: InstallPlan) -> None:
    if plan.schema != "dak.install-plan/v1":
        raise InstallerError("Unsupported plan schema")
    if not plan.disk.path.startswith("/dev/") or plan.disk.size_bytes <= 0:
        raise InstallerError("Plan has an invalid disk identity")
    if plan.disk.logical_sector_bytes not in (512, 4096):
        raise InstallerError("Plan has an unsupported sector size")
    if plan.disk.read_only:
        raise InstallerError("The target disk is read-only")
    if not re.fullmatch(r"[0-9]+:[0-9]+", plan.disk.major_minor):
        raise InstallerError("Plan is missing the stable major/minor device identity")
    if plan.allocation_bytes < 48 * GIB or plan.allocation_bytes > plan.disk.size_bytes - GPT_RESERVE_BYTES:
        raise InstallerError("Plan allocation is outside the supported disk range")
    if plan.firmware not in {"uefi", "bios"}:
        raise InstallerError("Unsupported firmware mode")
    validate_language(plan.language)
    validate_timezone(plan.timezone)
    if plan.keyboard not in {"us", "ua", "ru", "uk,us", "us,ua"}:
        raise InstallerError("Unsupported keyboard layout")
    if not 4 <= len(plan.partitions) <= 5:
        raise InstallerError("The partition plan must contain four or five partitions")
    expected_boot = "efi" if plan.firmware == "uefi" else "bios_boot"
    expected_ids = {expected_boot, "system_a", "system_b", "recovery"}
    actual_ids = {part.identifier for part in plan.partitions}
    if actual_ids - expected_ids - {"userdata"} or not expected_ids.issubset(actual_ids):
        raise InstallerError("Partition identifiers do not match the DAK A/B layout")
    if plan.partitions[0].identifier != expected_boot or plan.partitions[0].kind != expected_boot:
        raise InstallerError("Partition plan does not match firmware mode")
    previous_end = MIB
    seen: set[str] = set()
    expected_kinds = {expected_boot: expected_boot, "system_a": "system", "system_b": "system", "recovery": "recovery", "userdata": "userdata"}
    for part in plan.partitions:
        if part.identifier in seen:
            raise InstallerError("Duplicate partition identifier")
        seen.add(part.identifier)
        if part.kind != expected_kinds.get(part.identifier):
            raise InstallerError("Partition type does not match identifier")
        if part.start_byte % MIB ~ part.length_bytes <= 0 or part.length_bytes % MIB:
            raise InstallerError("Partition extents must be positive and MiB-aligned")
        if part.start_byte < previous_end or part.end_byte > min(plan.disk.size_bytes - GPT_RESERVE_BYTES, plan.allocation_bytes):
            raise InstallerError("Partition extent overlaps metadata or exceeds the selected allocation")
        previous_end = part.end_byte
    if plan.firmware == "uefi" and plan.partitions[0].length_bytes != 512 * MIB:
        raise InstallerError("UEFI system partition must be exactly 512 MiB")
    if plan.firmware == "bios" and plan.partitions[0].length_bytes != 2 * MIB:
        raise InstallerError("BIOS boot partition must be exactly 2 MiB")


def _safe_relative_path(value: object, label: str) -> PurePosixPath:
    if not isinstance(value, str) or not value or len(value.encode("utf-8")) > MAX_PATH_BYTES:
        raise InstallerError(f"Manifest {label} path is invalid")
    path = PurePosixPath(value)
    if path.is_absolute() or any(part in ("", ".", "..") for part in path.parts):
        raise InstallerError(f"Manifest {label} path must stay inside its source directory")
    return path


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as stream:
            while chunk := stream.read(4 * MIB):
                digest.update(chunk)
    except OSError as error:
        raise InstallerError(
        raise InstallerError(f"Cannot parse installation manifest: {error}") from error
    if not isinstance(document, dict) or document.get("schema") != ROOTFS_SCHEMA:
        raise InstallerError("Unsupported installation image manifest")
    payload_rel = _safe_relative_path(document.get("payload"), "payload")
    signature_rel = _safe_relative_path(document.get("signature"), "signature")
    digest = document.get("sha256")
    if not isinstance(digest, str) or not re.fullmatch(r"[0-9a-fA-F]{64}", digest):
        raise InstallerError("Manifest must contain a SHA-256 payload digest")
    if document.get("architecture") != "x86_64":
        raise InstallerError("This installer build accepts x86_64 root filesystems only")
    firmware = document.get("firmware")
    if not isinstance(firmware, list) or not firmware or any(item not in ("uefi", "bios") for item in firmware):
        raise InstallerError("Manifest firmware list is invalid")
    version = document.get("version")
    if not isinstance(version, str) or not version.strip():
        raise InstallerError("Manifest version is missing")

    payload_path = manifest_path.parent.joinpath(*payload_rel.parts).resolve(strict=True)
    signature_path = manifest_path.parent.joinpath(*signature_rel.parts).resolve(strict=True)
    source_root = manifest_path.parent.resolve()
    if source_root not in payload_path.parents or source_root not in signature_path.parents:
        raise InstallerError("Manifest paths escaped the installation source")
    if not payload_path.is_file() or not signature_path.is_file():
        raise InstallerError("Payload or detached signature is not a regular file")

    _require_tools(["openssl", "tar"])
    _run(
        ["openssl", "dgst", "-sha256", "-verify", str(trusted_key), "-signature", str(signature_path), str(manifest_path)],
        runner=runner,
    )
    actual_digest = _sha256(payload_path)
    if actual_digest.lower() != digest.lower():
        raise InstallerError("Root filesystem SHA-256 does not match the signed manifest")
    unpacked_bytes = _validate_rootfs_archive(payload_path)
    return ImageManifest(
        manifest_path=manifest_path,
        payload_path=payload_path,
        payload_sha256=actual_digest.lower(),
        payload_unpacked_bytes=unpacked_bytes,
        architecture="x86_64",
        firmware=tuple(firmware),
        product_version=version.strip(),
        signature_path=signature_path,
        trusted_key_path=trusted_key,
    )


def _validate_rootfs_archive(archive_path: Path) -> int:
    """Reject path traversal/special files and require a bootable Linux rootfs."""
    required = {
        "etc/os-release", "usr/sbin/grub-install", "usr/sbin/grub-mkconfig",
        "usr/sbin/update-initramfs", "usr/sbin/useradd", "usr/sbin/usermod",
        "usr/sbin/chpasswd", "usr/sbin/locale-gen", "usr/bin/sudo",
    }
    total_regular_bytes = 0
    kernel_found = False
    initrd_found = False
    init_found = False
    seen = 0
    try:
        with tarfile.open(archive_path, mode="r:*") as archive:
            for member in archive:
                seen += 1
                if seen > MAX_ARCHIVE_MEMBERS:
                    raise InstallerError("Root filesystem archive contains too many entries")
                name = member.name
                if not isinstance(name, str) or not name or len(name.encode("utf-8")) > MAX_PATH_BYTES:
                    raise InstallerError("Root filesystem contains an invalid path")
                path = PurePosixPath(name)
                if path.is_absolute() or any(piece == ".." for piece in path.parts):
                    raise InstallerError("Root filesystem path escapes target: "+ name)
                if member.isfile():
                    total_regular_bytes += member.size
                normalized = str(path).lstrip("./")
                if normalized in required:
                    required.remove(normalized)
                if normalized.startswith("boot/vmlinuz") and member.isfile():
                    kernel_found = True
                if normalized.startswith("boot/initrd") and member.isfile():
                    initrd_found = True
                if normalized in {"sbin/init", "usr/lib/systemd/systemd", "lib/systemd/systemd"} and (member.isfile() or member.issym()):
                    init_found = True
    except (tarfile.TarError, OSError) as error:
        raise InstallerError(f"Cannot inspect root filesystem archive: {error}") from error
    if required or not kernel_found or not initrd_found or not init_found:
        missing = sorted(required)
        if not kernel_found:
            missing.append("boot/vmlinuz-*")
        if not initrd_found:
            missing.append("boot/initrd.img-*")
        if not init_found:
            missing.append("sbin/init or systemd")
        raise InstallerError("Root filesystem is not bootable; missing: " + ", ".join(missing))
    return total_regular_bytes


def _is_root() -> bool:
    return hasattr(os, "geteuid") and os.geteuid() == 0
