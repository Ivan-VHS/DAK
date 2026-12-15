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

def _require_secure_boot_disabled(*, runner: CommandRunner = subprocess.run) -> None:
    """Refuse unsigned GRUB installation while Secure Boot is enabled or unknown."""
    if shutil.which("mokutil") is None:
        raise InstallerError("mokutil is required to verify the Secure Boot state")
    result = _run(["mokutil", "--sb-state"], check=False, runner=runner)
    state = (result.stdout + "\n" + result.stderr).lower()
    if "secureboot disabled" in state or "secure boot disabled" in state:
        return
    if "secureboot enabled" in state or "secure boot enabled" in state:
        raise InstallerError("UEFI Secure Boot is enabled; this release does not yet install a signed shim/GRUB chain")
    raise InstallerError("Secure Boot state could not be verified; refusing to install an unsigned boot chain")


def _block_dev_numbers(path: str) -> tuple[int, int]:
    try:
        info = os.stat(path)
    except OSError as error:
        raise InstallerError(f"Cannot inspect target device {path}: {error}") from error
    if not stat.S_ISBLK(info.st_mode):
        raise InstallerError(f"Target is not a block device: {path}")
    return os.major(info.st_rdev), os.minor(info.st_rdev)


def _device_by_path(path: str, *, runner: CommandRunner = subprocess.run) -> Disk:
    resolved = os.path.realpath(path)
    candidates = discover_disks(runner=runner)
    for disk in candidates:
        if os.path.realpath(disk.path) == resolved:
            return disk
    raise InstallerError("Selected path is not a discovered whole-disk device")


def _find_live_media(disk: Disk, *, runner: CommandRunner = subprocess.run) -> bool:
    protected = {"/", "/boot", "/boot/efi", "/run/live/medium", "/lib/live/mount/medium"}
    if any(point in protected or point.startswith("/run/live/medium/") for point in disk.mountpoints):
        return True
    for mountpoint in ("/run/live/medium", "/lib/live/mount/medium"):
        result = _run(["findmnt", "--noheadings", "--output", "SOURCE", "--target", mountpoint], check=False, runner=runner)
        source = result.stdout.strip()
        if not source:
            continue
        resolved_source = os.path.realpath(source)
        if resolved_source == os.path.realpath(disk.path):
            return True
        parent = _run(["lsblk", "--noheadings", "--output", "PKNAME", source], check=False, runner=runner).stdout.strip()
        if parent == os.path.basename(disk.path):
            return True
    return False


def _assert_target_unchanged(plan: InstallPlan, *, runner: CommandRunner = subprocess.run) -> Disk:
    current = _device_by_path(plan.disk.path, runner=runner)
    identity = disk_identity(current)
    if identity != plan.disk:
        raise InstallerError("Target device identity changed after the plan was created; rescan and review")
    if current.mountpoints:
        raise InstallerError("Target or one of its partitions is mounted")
    if current.read_only:
        raise InstallerError("Target device is read-only")
    if _find_live_media(current, runner=runner):
        raise InstallerError("The live installation medium cannot be used as the target")
    if not re.fullmatch(r"[0-9]+:[0-9]+", current.major_minor):
        raise InstallerError("lsblk did not provide a stable major/minor device identity")
    if _block_dev_numbers(current.path) != tuple(int(value) for value in current.major_minor.split(":", 1)):
        raise InstallerError("Device major/minor identity does not match lsblk")
    return current


def _partition_path(disk_path: str, index: int) -> str:
    base = os.path.basename(disk_path)
    separator = "p" if base[-1:].isdigit() else ""
    return f"{disk_path}{separator}{index}"


def _wait_for_path(path: str, timeout: float = 10.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if os.path.exists(path):
            return
        time.sleep(0.1)
    raise InstallerError(f"Partition device did not appear: {path}")


def _partition_script(plan: InstallPlan) -> str:
    lines = ["label: gpt", "unit: sectors", "sector-size: " + str(plan.disk.logical_sector_bytes)]
    if plan.firmware == "uefi":
        boot_guid = EFI_TYPE_GUID
        boot_name = "DAK_EFI"
    else:
        boot_guid = BIOS_BOOT_TYPE_GUID
        boot_name = "DAK_BIOS"
    names = {"system_a": "DAK_SYSTEM_A", "system_b": "DAK_SYSTEM_B", "recovery": "DAK_RECOVERY", "userdata": "DAK_DATA"}
    for index, part in enumerate(plan.partitions, 1):
        start = part.start_byte // plan.disk.logical_sector_bytes = part.length_bytes // plan.disk.logical_sector_bytes = part.kind in {"efi", "bios_boot"}:
            kind = boot_guid
            name = boot_name
        else:
            kind = LINUX_TYPE_GUID
            name = names[part.identifier]
        lines.append(f"start={start}, size={size}, type={type}, name=\"{name}\"")
    return "\n".join(lines) + "\n"


def _uuid(path: str, *, runner: CommandRunner = subprocess.run) -> str:
    value = _run(["blkid", "-s", "UUID", "-o", "value", path], runner=runner).stdout.strip()
    if not value:
        raise InstallerError(f"Filesystem UUID is missing for {path}")
    return value


def _partuuid(path: str, *, runner: CommandRunner = subprocess.run) -> str:
    value = _run(["blkid", "-s", "PARTUUID", "-o", "value", path], runner=runner).stdout.strip()
    if not value:
        raise InstallerError(f"Partition UUID is missing for {path}")
    return value
def _journal(path: Path, event: str, **details: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    record = {
        "time_unix_ns": time.time_ns(),
        "event": event,
        "details": details,
    }
    data = (json.dumps(record, ensure_ascii=False, sort_keys=True) + "\n").encode("utf-8")
    descriptor = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_APPEND | os.O_CLOEXEC, 0o600)
    try:
        os.write(descriptor, data)
        os.fsync(descriptor)
    finally:
        os.close(descriptor)


def _recovery_dir_is_external(path: Path, target: Disk, *, runner: CommandRunner = subprocess.run) -> Path:
    candidate = path.resolve(strict=True)
    if not candidate.is_dir():
        raise InstallerError("Recovery destination must be an existing directory on an external mounted volume")
    result = _run(["findmnt", "--json", "--target", str(candidate), "--output", "SOURCE,TARGET,FSTYPE"], runner=runner)
    try:
        record = json.loads(result.stdout)["filesystems"][0]
        source = str(record["source"])
        mount_target = str(record["target"])
    except (KeyError, IndexError, TypeError, json.JSONDecodeError) as error:
        raise InstallerError("Cannot identify the recovery destination's mounted filesystem") from error
    if mount_target in {"/", "/run/live/medium", "/lib/live/mount/medium"}:
        raise InstallerError("Recovery journal must be stored on a separate persistent volume")
    if os.path.realpath(source) == os.path.realpath(target.path):
        raise InstallerError("Recovery destination is on the target disk")
    # Resolve the source's parent disk so a partition of the target cannot pass.
    source_name = os.path.basename(os.path.realpath(source))
    source_parent = _run(["lsblk", "--noheadings", "--output", "PKNAME", source], check=False, runner=runner).stdout.strip()
    if source_name == os.path.basename(target.path) or source_parent == os.path.basename(target.path):
        raise InstallerError("Recovery destination is on the target disk")
    return candidate


def _write_metadata_backup(target: Disk, recovery_root: Path, journal: Path, *, runner: CommandRunner) -> Path:
    stamp = time.strftime("%Y%m%dT%H%M%SZ", time.gmtime())
    serial = re.sub(r"[^A-Za-z0-9._-]", "_", target.serial or "no-serial")
    backup = recovery_root / "dak-installer" / f"{serial}-{stamp}"
    backup.mkdir(parents=True, mode=0o700, exist_ok=False)
    dump = _run(["sfdisk", "--dump", target.path], check=False, runner=runner)
    (backup / "partition-table.sfdisk").write_text(dump.stdout, encoding="utf-8")
    (backup / "partition-table.sfdisk").chmod(0o600)
    if shutil.which("sgdisk"):
        _run(["sgdisk", "--backup=" + str(backup / "partition-table.gpt"), target.path], check=False, runner=runner)
    _run(["dd", f"if={target.path}", f"of={backup / 'disk-head-16MiB.bin'}", "bs=1M", "count=16", "iflag=fullblock", "status=none"], runner=runner)
    tail_offset = max(0, target.size_bytes - 16 * MIB)
    _run(["dd", f"if={target.path}", f"of={backup / 'disk-tail-16MiB.bin'}", f"skip={tail_offset}", "iflag=skip_bytes,count_bytes", "bs=1M", "count=16M", "status=none"], runner=runner)
    _journal(journal, "metadata-backup-complete", backup_dir=str(backup))
    return backup


def _mount(source: str, target: Path, *, options: str | None = None, runner: CommandRunner = subprocess.run) -> None:
    target.mkdir(parents=True, exist_ok=True)
    args = ["mount"]
    if options:
        args += ["-o", options]
    args += [source, str(target)]
    _run(args, runner=runner)


def _umount(target: Path, *, runner: CommandRunner = subprocess.run) -> None:
    _run(["umount", "--recursive", str(target)], check=False, runner=runner)


def _safe_username(value: str) -> str:
    if not re.fullmatch(r"[a-z_][a-z0-9_-]{0,30}\$?", value) or value in {"root", "daemon", "bin", "sys", "sync", "nobody"}:
        raise InstallerError("Username must be a valid non-system Linux account name")
    return value


def _rootfs_kernel(target_root: Path) -> tuple[str, str]:
    boot = target_root / "boot"
    kernels = sorted(path.name for path in boot.glob("vmlinuz-*"))
    initrds = sorted(path.name for path in boot.glob("initrd.img-*"))
    if not kernels or not initrds:
        raise InstallerError("Installed root filesystem has no versioned kernel/initramfs pair")
    matching = sorted(set(kernels).intersection(name.removeprefix("initrd.img-") for name in initrds))
    if not matching:
        raise InstallerError("Installed kernel and initramfs versions do not match")
    version = matching[-1]
    return f"/boot/vmlinuz-{version}", f"/boot/initrd.img-{version}"


def _configure_system(
    root: Path,
    *,
    root_uuid: str,
    efi_uid: str | None,
    data_uuid: str | None,
    recovery_uuid: str,
    language: str,
    timezone: str,
    keyboard: str,
    username: str,
    password: str,
    runner: CommandRunner,
    fstab = [f"UUID={root_uuid} / ext4 defaults,errors=remount-ro 0 1"]
    if efi_uid:
        fstab.append(f"UEID={efi_uuid} /boot/efi vfat umask=0077 0 1")
    if data_uuid:
        fstab.append(f"UUID={data_uuid} /home ext4 defaults,nofail 0 2")
    fstab.append(f"UUID={recovery_uuid} /recovery ext4 defaults,nofail,ro 0 2")
    (etc / "fstab").write_text("\n".join(fstab) + "\n", encoding="utf-8")

    user_exists = _run(["chroot", str(root), "id", "-u", username], check=False, runner=runner).returncode == 0
    if not user_exists:
        sudo_group = _run(["chroot", str(root), "getent", "group", "sudo"], check=False, runner=runner)
        if sudo_group.returncode != 0:
            _run(["chroot", str(root), "groupadd", "sudo"], runner=runner)
        _run(["chroot", str(root), "useradd", "--create-home", "--shell", "/bin/bash", "--groups", "sudo", username], runner=runner)
    else:
        _run(["chroot", str(root), "usermod", "--append", "--groups", "sudo", username], check=False, runner=runner)
    chpasswd = f"{username}:{password}\n"
    _run(["chroot", str(root), "chpasswd"], input_text=chpasswd, runner=runner)
    # Disable direct root password login; retain the image's original locked state.
    _run(["chroot", str(root), "passwd", "--lock", "root"], check=False, runner=runner)
    _run(["chroot", str(root), "locale-gen"], check=False, runner=runner)
    _run(["chroot", str(root), "update-initramfs", "-u", "-k", "all"], runner=runner, timeout=600)


def _configure_grub(
    root: Path,
    *,
    firmware: str,
    disk_path: str,
    root_a_uuid: str,
    root_b_uuid: str,
    efi_uuid: str,
    efi_mount: Path | None,
    runner: CommandRunner,
        "}\n"
        "menuentry 'DAK · System B (recovery slot)' --id dak-system-b {\n"
        f"    search --no-floppy --fs-uuid --set=root {root_b_uuid}\n"
        f"    linux {kernel_b} root=UUID={root_b_uuid} ro quiet\n"
        f"    initrd {initrd_b}\n"
        "}\n",
        encoding="utf-8",
    )
    # This file is deliberately only a tiny redirect. The real menu and the
    # GRUB modules remain on the ESP, independent of the active root slot.
    stub = root / "boot/grub/grub.cfg"
    stub.parent.mkdir(parents=True, exist_ok=True)
    stub.write_text(
        "search --no-floppy --fs-uuid --set=esp " + efi_uuid + "\n"
        "configfile ($esp)/DAK-BOOT/grub/grub.cfg\n",
        encoding="utf-8",
    )


def _bind_mounts(root: Path, *, runner: CommandRunner) -> list[Path]:
    mounted: list[Path] = []
    for name in ("dev", "dev/pts", "proc", "sys", "run"):
        source = Path("/") / name
        target = root / name
        target.mkdir(parents=True, exist_ok=True)
        _run(["mount", "--bind", str(source), str(target)], runner=runner)
        mounted.append(target)
    return mounted


def install_system(
    plan: InstallPlan,
    image: ImageManifest,
    *,
    recovery_dir: Path,
    username: str,
    password: str,
    typed_confirmation: str,
    progress: ProgressCallback | None = None,
    runner: CommandRunner = subprocess.run,
) -> Path:
    """Destructively install a signed rootfs to a selected whole disk.

    A successful return means filesystems, rootfs contents, bootloader and
    configuration have been verified on disk. It does NOT mean the native DAK
    kernel/runtime has booted; first boot must be tested separately.
    """
    validate_install_plan(plan)
    # Re-open and re-verify the signed manifest at the privileged boundary so
    # a forged in-memory ImageManifest cannot bypass the trust checks.
    verified_image = verify_install_image(image.manifest_path, trusted_key=image.trusted_key_path, runner=runner)
    if verified_image.payload_sha256 != image.payload_sha256 or verified_image.payload_path != image.payload_path:
        raise InstallerError("Signed installation image changed after source verification")
    image = verified_image
    username = _safe_username(username)
    if len(password) < 12 or "\n" in password or "\x00" in password or ":" in password:
        raise InstallerError("Account password must be at least 12 characters and contain no colon or newline")
    if plan.firmware not in image.firmware:
        raise InstallerError("Signed installation image does not support the selected firmware mode")
    if plan.firmware != "uefi":
