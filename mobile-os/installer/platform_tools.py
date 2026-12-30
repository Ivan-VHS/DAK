"""Read-only Android Platform Tools discovery and gated dual-boot writer."""

from __future__ import annotations

import os
import re
import shutil
import subprocess
import tempfile
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable

from bundle import BundleInfo


class DeviceError(RuntimeError):
    """A platform-tools operation failed or returned an unsupported state."""


@dataclass(frozen=True)
class DeviceInfo:
    serial: str
    transport: str
    state: str
    manufacturer: str = ""
    model: str = ""
    codename: str = ""
    product: str = ""
    unlocked: bool | None = None
    current_slot: str = ""

    @property
    def display_name(self) -> str:
        identity = " ".join(part for part in (self.manufacturer, self.model) if part).strip()
        return f"{identity or self.serial} [{self.transport}: {self.state}]"


def _run(args: list[str], timeout: int = 12) -> subprocess.CompletedProcess[str]:
    try:
        return subprocess.run(
            args, check=False, capture_output=True, text=True, encoding="utf-8",
            errors="replace", timeout=timeout, shell=False,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise DeviceError(str(exc)) from exc


def locate_tool(name: str) -> str | None:
    env_name = "DAK_ADB_PATH" if name == "adb" else "DAK_FASTBOOT_PATH"
    explicit = os.environ.get(env_name)
    if explicit and Path(explicit).is_file():
        return explicit
    platform_tools = os.environ.get("DAK_PLATFORM_TOOLS")
    if platform_tools:
        candidate = Path(platform_tools) / (name + (".exe" if os.name == "nt" else ""))
        if candidate.is_file():
            return str(candidate)
    return shutil.which(name)


def _getprop(adb: str, serial: str, prop: str) -> str:
    result = _run([adb, "-s", serial, "shell", "getprop", prop])
    return result.stdout.strip()[:256] if result.returncode == 0 else ""


def _parse_fastboot_value(output: str, name: str) -> str:
    pattern = re.compile(rf"(?:\(bootloader\)\s*)?{re.escape(name)}\s*:\s*(\S+)", re.IGNORECASE)
    match = pattern.search(output)
    return match.group(1).strip().lower() if match else ""


def discover_devices(adb: str | None = None, fastboot: str | None = None) -> list[DeviceInfo]:
    devices: dict[str, DeviceInfo] = {}
    if adb:
        result = _run([adb, "devices", "-l"])
        if result.returncode == 0:
            for line in result.stdout.splitlines()[1:]:
                parts = line.strip().split()
                if len(parts) < 2 or parts[0].startswith("*"):
                    continue
                serial, state = parts[0], parts[1]
                if state != "device":
                    devices[serial] = DeviceInfo(serial, "adb", state)
                    continue
                devices[serial] = DeviceInfo(
                    serial=serial, transport="adb", state=state,
                    manufacturer=_getprop(adb, serial, "ro.product.manufacturer"),
                    model=_getprop(adb, serial, "ro.product.model"),
                    codename=_getprop(adb, serial, "ro.product.device"),
                    product=_getprop(adb, serial, "ro.build.product"),
                )

    if fastboot:
        result = _run([fastboot, "devices"])
        if result.returncode == 0:
            for line in result.stdout.splitlines():
                parts = line.strip().split()
                if len(parts) < 2:
                    continue
                serial = parts[0]
                product_result = _run([fastboot, "-s", serial, "getvar", "product"])
                unlocked_result = _run([fastboot, "-s", serial, "getvar", "unlocked"])
                slot_result = _run([fastboot, "-s", serial, "getvar", "current-slot"])
                unlocked_value = _parse_fastboot_value(
                    unlocked_result.stdout + unlocked_result.stderr, "unlocked"
                )
                devices[serial] = DeviceInfo(
                    serial=serial, transport="fastboot", state="fastboot",
                    product=_parse_fastboot_value(product_result.stdout + product_result.stderr, "product"),
                    unlocked=True if unlocked_value in {"yes", "true", "1"} else (
                        False if unlocked_value in {"no", "false", "0"} else None
                    ),
                    current_slot=_parse_fastboot_value(slot_result.stdout + slot_result.stderr, "current-slot"),
                )
    return list(devices.values())


def load_device_profiles(path: str) -> dict[str, dict[str, Any]]:
    import json
    try:
        data = json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise DeviceError(f"Cannot read device support matrix: {exc}") from exc
    if data.get("contract") != "dak-anthem.device-support.v1" or data.get("version") != 1:
        raise DeviceError("Unsupported device support matrix contract")
    entries = data.get("devices")
    if not isinstance(entries, list):
        raise DeviceError("Device support matrix must contain a devices array")
    profiles: dict[str, dict[str, Any]] = {}
    for entry in entries:
        if not isinstance(entry, dict):
            raise DeviceError("Invalid device profile")
        codename = entry.get("device_codename")
        if not isinstance(codename, str) or not codename or codename in profiles:
            raise DeviceError("Device profile has a missing or duplicate codename")
        profiles[codename] = entry
    return profiles


def check_install_eligibility(
    device: DeviceInfo, bundle: BundleInfo, profiles: dict[str, dict[str, Any]]
) -> tuple[bool, str, dict[str, Any] | None]:
    profile = profiles.get(bundle.device_codename)
    if profile is None:
        return False, f"No release-qualified profile exists for {bundle.device_codename}", None
    if profile.get("status") != "release-verified":
        return False, "Device profile is not release-verified", profile
    if profile.get("install_mode") != "dual_boot" or bundle.install_mode != "dual_boot":
        return False, "This profile does not qualify dual-boot installation", profile
    if profile.get("device_codename") != bundle.device_codename or profile.get("soc") != bundle.soc:
        return False, "Bundle device identity does not match the qualified profile", profile
    if profile.get("fastboot_product") != device.product:
        return False, "Fastboot product does not match the qualified device", profile
    if device.transport != "fastboot":
        return False, "Phone must be in its supported fastboot mode", profile
    if device.unlocked is not True:
        return False, "Bootloader is not confirmed unlocked; use the manufacturer's documented method", profile
    if device.current_slot not in {"a", "b"}:
        return False, "Device does not report a supported A/B slot", profile
    if profile.get("boot_menu_status") != "release-verified":
        return False, "A verified on-device OS selector is not qualified for this profile", profile
    if profile.get("rollback_status") != "release-verified":
        return False, "Rollback/recovery path is not release-verified", profile
    partition_map = profile.get("partition_map")
    if not isinstance(partition_map, dict):
        return False, "Device profile has no partition map", profile
    for image in bundle.images:
        if not isinstance(partition_map.get(image.partition), str):
            return False, f"Device profile does not map partition {image.partition}", profile
    return True, "Device and signed bundle passed the configured install gates", profile


def flash_inactive_slot(
    fastboot: str, serial: str, device: DeviceInfo, bundle_path: str,
    bundle: BundleInfo, profile: dict[str, Any],
    progress: Callable[[str], None] | None = None,
) -> str:
    """Flash only the inactive qualified slot. Never unlock, erase or activate it."""
    eligible, reason, _ = check_install_eligibility(
        device, bundle, {bundle.device_codename: profile}
    )
    if not eligible:
        raise DeviceError(reason)

    active_slot = device.current_slot
    target_slot = "b" if active_slot == "a" else "a"
    partition_map = profile["partition_map"]

    with tempfile.TemporaryDirectory(prefix="dak-anthem-install-") as temporary:
        with zipfile.ZipFile(bundle_path, "r") as archive:
            for index, image in enumerate(bundle.images, start=1):
                template = partition_map[image.partition]
                if "{slot}" not in template:
                    raise DeviceError(f"Partition mapping for {image.partition} must include {{slot}}")
                target_partition = template.format(slot=target_slot)
                if not re.fullmatch(r"[a-zA-Z0-9_]+", target_partition):
                    raise DeviceError("Invalid target partition name from device profile")
                image_path = Path(temporary) / f"{image.partition}.img"
                with archive.open(image.archive_path, "r") as source, image_path.open("wb") as target:
                    shutil.copyfileobj(source, target, length=1024 * 1024)
                if progress:
                    progress(f"Writing {target_partition} ({index}/{len(bundle.images)})")
                result = _run(
                    [fastboot, "-s", serial, "flash", target_partition, str(image_path)],
                    timeout=900,
                )
                if result.returncode != 0:
                    detail = (result.stdout + "\n" + result.stderr).strip()[-1600:]
                    raise DeviceError(f"fastboot flash {target_partition} failed: {detail}")
    return target_slot
