"""Host-side QEMU and Android Emulator management for DAK.

This module manages external emulator processes. It does not claim that the
experimental DAK kernel contains a hypervisor, process manager or driver stack.
All subprocess calls use argv arrays with shell execution disabled.
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import platform
import re
import secrets
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any

SCHEMA = "dak.vm-profile.v1"
_NAME_RE = re.compile(r"^[a-z][a-z0-9-]{0,47}$")
_AVD_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_. ()-]{0,63}$")
_SERIAL_RE = re.compile(r"^emulator-[1-9][0-9]{0,5}$")
_GUEST_OSES = {"linux", "windows", "bsd", "android", "other"}
_ARCHITECTURES = {"x86_64", "aarch64"}
_MIN_MEMORY_MB = 1024
_MIN_ANDROID_MEMORY_MB = 2048
_MAX_MEMORY_MB = 65536
_MIN_CPUS = 1
_MAX_CPUS = 32
_MIN_DISK_BYTES = 8 * 1024**3
_MAX_DISK_BYTES = 4 * 1024**4
_MAX_PROFILE_BYTES = 64 * 1024


class VMManagerError(ValueError):
    """A validation, discovery or host-operation error safe to show to a user."""


def _utc_now() -> str:
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")


def vm_store_root() -> Path:
    override = os.environ.get("DAK_VM_HOME")
    if override:
        return Path(override).expanduser()
    if os.name == "nt":
        base = os.environ.get("LOCALAPPDATA")
        if base:
            return Path(base) / "DAK" / "VirtualMachines"
        return Path.home() / "AppData" / "Local" / "DAK" / "VirtualMachines"
    state_home = os.environ.get("XDG_STATE_HOME")
    base = Path(state_home).expanduser() if state_home else Path.home() / ".local" / "state"
    return base / "dak" / "virtual-machines"


def _ensure_store(root: Path | None = None) -> Path:
    store = (root or vm_store_root()).expanduser()
    if store.is_symlink():
        raise VMManagerError("VM store must not be a symbolic link.")
    try:
        store.mkdir(parents=True, exist_ok=True, mode=0o700)
    except OSError as error:
        raise VMManagerError(f"Cannot create VM store {store}: {error}") from error
    if not store.is_dir():
        raise VMManagerError("VM store path is not a directory.")
    return store.resolve()


def _safe_name(name: str) -> str:
    if not isinstance(name, str) or not _NAME_RE.fullmatch(name):
        raise VMManagerError("VM name must match ^[a-z][a-z0-9-]{0,47}$.")
    return name


def _safe_avd_name(name: str) -> str:
    if not isinstance(name, str) or not _AVD_RE.fullmatch(name):
        raise VMManagerError("Invalid Android AVD name.")
    return name


def _vm_directory(name: str, *, create: bool = False, root: Path | None = None) -> Path:
    safe_name = _safe_name(name)
    store = _ensure_store(root)
    directory = store / safe_name
    if directory.is_symlink():
        raise VMManagerError("VM directory must not be a symbolic link.")
    if not directory.exists() and create:
        directory.mkdir(mode=0o700)
    if not directory.is_dir():
        raise VMManagerError(f"VM does not exist: {safe_name}")
    resolved = directory.resolve()
    try:
        resolved.relative_to(store)
    except ValueError as error:
        raise VMManagerError("VM directory resolves outside the managed store.") from error
    return resolved


def _atomic_json(path: Path, payload: dict[str, Any]) -> None:
    if path.is_symlink():
        raise VMManagerError(f"Refusing to replace symbolic link: {path.name}")
    data = (json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n").encode("utf-8")
    descriptor = -1
    temporary = None
    try:
        descriptor, temporary = tempfile.mkstemp(prefix=".dak-state-", dir=str(path.parent))
        if os.name != "nt":
            os.fchmod(descriptor, 0o600)
        with os.fdopen(descriptor, "wb") as output:
            descriptor = -1
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temporary, path)
        temporary = None
    except (OSError, TypeError, ValueError) as error:
        raise VMManagerError(f"Cannot save VM state: {error}") from error
    finally:
        if descriptor >= 0:
            os.close(descriptor)
        if temporary:
            try:
                os.unlink(temporary)
            except OSError:
                pass


def _read_json(path: Path, *, maximum: int = _MAX_PROFILE_BYTES) -> dict[str, Any]:
    if path.is_symlink() or not path.is_file():
        raise VMManagerError(f"Expected a regular state file: {path.name}")
    try:
        if path.stat().st_size > maximum:
            raise VMManagerError(f"State file exceeds {maximum} bytes.")
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise VMManagerError(f"Cannot read state file {path.name}: {error}") from error
    if not isinstance(value, dict):
        raise VMManagerError("State file must contain a JSON object.")
    return value


def _validate_profile(profile: dict[str, Any], directory: Path) -> dict[str, Any]:
    if profile.get("schema") != SCHEMA:
        raise VMManagerError("Unsupported VM profile schema.")
    name = _safe_name(profile.get("name"))
    if directory.name != name:
        raise VMManagerError("VM profile name does not match its managed directory.")
    guest_os = profile.get("guest_os")
    architecture = profile.get("architecture")
    if not isinstance(guest_os, str) or guest_os not in _GUEST_OSES:
        raise VMManagerError("Unsupported guest OS profile.")
    if not isinstance(architecture, str) or architecture not in _ARCHITECTURES:
        raise VMManagerError("Unsupported guest architecture.")
    memory = profile.get("memory_mb")
    cpus = profile.get("cpus")
    disk_bytes = profile.get("disk_size_bytes")
    if type(memory) is not int or memory < (_MIN_ANDROID_MEMORY_MB if guest_os == "android" else _MIN_MEMORY_MB) or memory > _MAX_MEMORY_MB:
        raise VMManagerError("VM memory is outside the supported range.")
    if type(cpus) is not int or not _MIN_CPUS <= cpus <= _MAX_CPUS:
        raise VMManagerError("VM CPU count is outside the supported range.")
    if type(disk_bytes) is not int or not _MIN_DISK_BYTES <= disk_bytes <= _MAX_DISK_BYTES:
        raise VMManagerError("VM disk size is outside the supported range.")
    if profile.get("disk_format") != "qcow2":
        raise VMManagerError("Only qcow2 system disks are supported by this VM manager.")
    if type(profile.get("network_enabled")) is not bool:
        raise VMManagerError("network_enabled must be a boolean.")
    if type(profile.get("installed")) is not bool:
        raise VMManagerError("installed must be a boolean.")
    disk_value = profile.get("disk_path")
    if not isinstance(disk_value, str) or not disk_value.strip():
        raise VMManagerError("Managed VM disk path must be a non-empty string.")
    disk = Path(disk_value).expanduser()
    if disk.is_symlink() or not disk.is_file():
        raise VMManagerError("Managed VM disk is missing or is not a regular file.")
    resolved_disk = disk.resolve()
    expected_disk = (directory / "disk.qcow2").resolve()
    if resolved_disk != expected_disk:
        raise VMManagerError("VM disk path must resolve to the managed disk.qcow2 file.")
    created_at = profile.get("created_at")
    if not isinstance(created_at, str):
        raise VMManagerError("VM creation timestamp is missing.")
    try:
        created = dt.datetime.fromisoformat(created_at.replace("Z", "+00:00"))
        if created.tzinfo is None or created.utcoffset() is None:
            raise ValueError("timestamp has no timezone")
    except ValueError as error:
        raise VMManagerError("VM creation timestamp must be an ISO-8601 date-time with a timezone.") from error
    return profile


def load_profile(name: str, *, root: Path | None = None) -> tuple[Path, dict[str, Any]]:
    directory = _vm_directory(name, root=root)
    profile = _read_json(directory / "vm.json")
    return directory, _validate_profile(profile, directory)


def _find_program(names: tuple[str, ...]) -> str | None:
    for name in names:
        found = shutil.which(name)
        if found:
            candidate = Path(found)
            if candidate.is_file():
                return str(candidate.resolve())
    return None


def _qemu_system(architecture: str) -> str | None:
    return _find_program(("qemu-system-x86_64", "qemu-system-x86_64.exe")) if architecture == "x86_64" else _find_program(("qemu-system-aarch64", "qemu-system-aarch64.exe"))


def _supported_accelerators(binary: str) -> set[str]:
    try:
        result = subprocess.run(
            [binary, "-accel", "help"],
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=5,
            check=False,
            shell=False,
        )
    except (OSError, subprocess.SubprocessError):
        return {"tcg"}
    output = (result.stdout or "") + "\n" + (result.stderr or "")
    found = {value for value in ("tcg", "kvm", "hvf", "whpx") if re.search(rf"\b{value}\b", output, re.IGNORECASE)}
    return found or {"tcg"}


def _host_architecture() -> str:
    value = platform.machine().casefold()
    if value in {"amd64", "x86_64", "x64"}:
        return "x86_64"
    if value in {"arm64", "aarch64"}:
        return "aarch64"
    return value


def _select_acceleration(requested: str, architecture: str, binary: str) -> str:
    allowed = {"auto", "kvm", "hvf", "whpx", "tcg"}
    if requested not in allowed:
        raise VMManagerError("Unknown QEMU accelerator.")
    supported = _supported_accelerators(binary)
    host_arch = _host_architecture()
    same_arch = host_arch == architecture
    if requested != "auto":
        if requested not in supported:
            raise VMManagerError(f"QEMU does not report support for the requested accelerator: {requested}.")
        if requested != "tcg" and not same_arch:
            raise VMManagerError("Hardware acceleration requires the guest architecture to match the host.")
        if requested == "kvm" and not (platform.system() == "Linux" and os.access("/dev/kvm", os.R_OK | os.W_OK)):
            raise VMManagerError("KVM requires accessible /dev/kvm on the Linux host.")
        if requested == "hvf" and platform.system() != "Darwin":
            raise VMManagerError("HVF is available only on macOS hosts.")
        if requested == "whpx" and platform.system() != "Windows":
            raise VMManagerError("WHPX is available only on Windows hosts.")
        return requested
    if same_arch:
        system = platform.system()
        preferred = {"Linux": "kvm", "Darwin": "hvf", "Windows": "whpx"}.get(system)
        if preferred and preferred in supported:
            if preferred != "kvm" or os.access("/dev/kvm", os.R_OK | os.W_OK):
                return preferred
    if "tcg" in supported:
        return "tcg"
    raise VMManagerError("No usable QEMU accelerator was detected.")


def _regular_file(value: str | Path, label: str) -> Path:
    path = Path(value).expanduser()
    if path.is_symlink() or not path.is_file():
        raise VMManagerError(f"{label} must be an existing regular file, not a symbolic link.")
    return path.resolve(strict=True)


def _qemu_value(path: Path) -> str:
    # QEMU key-value options escape a literal comma by doubling it.
    return str(path).replace(",", ",,")


def build_qemu_plan(
    name: str,
    *,
    iso: str | Path | None = None,
    network: bool | None = None,
    persistent: bool = False,
    acceleration: str = "auto",
    uefi_code: str | Path | None = None,
    uefi_vars: str | Path | None = None,
    display: str = "default",
    root: Path | None = None,
) -> dict[str, Any]:
    directory, profile = load_profile(name, root=root)
    binary = _qemu_system(profile["architecture"])
    if not binary:
        tool = "qemu-system-x86_64" if profile["architecture"] == "x86_64" else "qemu-system-aarch64"
        raise VMManagerError(f"{tool} was not found on PATH. Install QEMU for the host OS first.")
    if display not in {"default", "none"}:
        raise VMManagerError("Display must be default or none.")
    if bool(uefi_code) != bool(uefi_vars):
        raise VMManagerError("UEFI requires both a firmware code image and a writable variables template.")
    selected_accel = _select_acceleration(acceleration, profile["architecture"], binary)
    guest_arch = profile["architecture"]
    machine = "q35" if guest_arch == "x86_64" else "virt"
    block_device = "virtio-blk-pci"
    network_device = "virtio-net-pci"
    disk = Path(profile["disk_path"])
    snapshot_overlay = None
    active_disk = disk
    if not persistent:
        snapshot_overlay = directory / "snapshots" / f"run-{secrets.token_hex(8)}.qcow2"
        active_disk = snapshot_overlay
    argv = [
        binary,
        "-name", f"DAK-VM-{profile['name']}",
        "-machine", machine,
        "-accel", selected_accel,
        "-cpu", "host" if selected_accel != "tcg" else "max",
        "-smp", f"cpus={profile['cpus']}",
        "-m", f"{profile['memory_mb']}M",
        "-blockdev", json.dumps({
            "driver": "qcow2",
            "node-name": "dak-system",
            "file": {"driver": "file", "filename": str(active_disk)},
        }, ensure_ascii=False, separators=(",", ":")),
        "-device", f"{block_device},drive=dak-system",
        "-nic", f"user,model={network_device}" if (profile["network_enabled"] if network is None else network) else "none",
        "-display", display,
        "-boot", "order=d,menu=on" if iso else "order=c",
    ]
    if iso:
        media = _regular_file(iso, "Installation ISO")
        argv.extend(["-cdrom", str(media)])
    else:
        media = None
        if not profile["installed"]:
            raise VMManagerError("This VM has no installed guest OS yet. Start it once with --iso, install the OS, then run mark-installed.")
    vars_destination = None
    if uefi_code and uefi_vars:
        code = _regular_file(uefi_code, "UEFI firmware code")
        vars_template = _regular_file(uefi_vars, "UEFI variables template")
        vars_destination = directory / "firmware-vars.fd"
        if vars_destination.is_symlink():
            raise VMManagerError("UEFI variables destination must not be a symbolic link.")
        argv.extend([
            "-drive", f"if=pflash,format=raw,readonly=on,file={_qemu_value(code)}",
            "-drive", f"if=pflash,format=raw,file={_qemu_value(vars_destination)}",
        ])
    else:
        code = None
        vars_template = None
    if display == "default":
        argv.extend(["-device", "qemu-xhci", "-device", "usb-tablet"])
    return {
        "schema": "dak.vm-launch-plan.v1",
        "name": profile["name"],
        "guest_os": profile["guest_os"],
        "architecture": guest_arch,
        "binary": binary,
        "machine": machine,
        "acceleration": selected_accel,
        "memory_mb": profile["memory_mb"],
        "cpus": profile["cpus"],
        "disk_path": str(disk),
        "active_disk_path": str(active_disk),
        "snapshot_overlay_path": str(snapshot_overlay) if snapshot_overlay else None,
        "installation_iso": str(media) if media else None,
        "warnings": (["Disk writes use a temporary qcow2 overlay and are discarded when the VM stops."] if not persistent else []),
        "network_enabled": profile["network_enabled"] if network is None else network,
        "network_mode": "QEMU user-mode NAT only" if (profile["network_enabled"] if network is None else network) else "disabled",
        "snapshot_mode": not persistent,
        "uefi_code": str(code) if code else None,
        "uefi_variables_template": str(vars_template) if vars_template else None,
        "uefi_variables_destination": str(vars_destination) if vars_destination else None,
        "argv": argv,
        "shell": False,
        "execution_started": False,
    }


def create_vm(
    name: str,
    *,
    guest_os: str = "linux",
    architecture: str = "x86_64",
    memory_mb: int = 4096,
    cpus: int = 4,
    disk_gb: int = 64,
    network_enabled: bool = False,
    root: Path | None = None,
) -> dict[str, Any]:
    safe_name = _safe_name(name)
    if guest_os not in _GUEST_OSES:
        raise VMManagerError("guest_os must be linux, windows, bsd, android or other.")
    if architecture not in _ARCHITECTURES:
        raise VMManagerError("architecture must be x86_64 or aarch64.")
    if type(memory_mb) is not int or memory_mb < (_MIN_ANDROID_MEMORY_MB if guest_os == "android" else _MIN_MEMORY_MB) or memory_mb > _MAX_MEMORY_MB:
        raise VMManagerError("Memory must be within the supported guest OS range.")
    if type(cpus) is not int or not _MIN_CPUS <= cpus <= _MAX_CPUS:
        raise VMManagerError("CPU count must be between 1 and 32.")
    if type(disk_gb) is not int or not 8 <= disk_gb <= 4096:
        raise VMManagerError("Disk size must be between 8 and 4096 GiB.")
    if type(network_enabled) is not bool:
        raise VMManagerError("Network setting must be a boolean.")
    qemu_img = _find_program(("qemu-img", "qemu-img.exe"))
    if not qemu_img:
        raise VMManagerError("qemu-img was not found on PATH. Install QEMU before creating a VM.")
    store = _ensure_store(root)
    directory = store / safe_name
    if directory.exists() or directory.is_symlink():
        raise VMManagerError(f"VM already exists: {safe_name}")
    directory.mkdir(mode=0o700)
    disk = directory / "disk.qcow2"
    command = [qemu_img, "create", "-f", "qcow2", str(disk), f"{disk_gb}G"]
    try:
        result = subprocess.run(
            command,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=180,
            check=False,
            shell=False,
        )
        if result.returncode != 0 or not disk.is_file() or disk.is_symlink():
            detail = (result.stderr or result.stdout or "qemu-img did not create a disk").strip()
            raise VMManagerError(f"qcow2 disk creation failed: {detail[:1200]}")
        profile = {
            "schema": SCHEMA,
            "name": safe_name,
            "guest_os": guest_os,
            "architecture": architecture,
            "memory_mb": memory_mb,
            "cpus": cpus,
            "disk_path": str(disk.resolve()),
            "disk_format": "qcow2",
            "disk_size_bytes": disk_gb * 1024**3,
            "network_enabled": network_enabled,
            "installed": False,
            "created_at": _utc_now(),
        }
        _validate_profile(profile, directory.resolve())
        _atomic_json(directory / "vm.json", profile)
    except Exception:
        try:
            shutil.rmtree(directory)
        except OSError:
            pass
        raise
    return {"created": True, "profile": profile, "disk_created": True, "disk_written_bytes": disk.stat().st_size}


def list_vms(*, root: Path | None = None) -> dict[str, Any]:
    store = _ensure_store(root)
    machines = []
    for directory in sorted(store.iterdir(), key=lambda item: item.name.casefold()):
        if directory.is_symlink() or not directory.is_dir() or not _NAME_RE.fullmatch(directory.name):
            continue
        try:
            _, profile = load_profile(directory.name, root=store)
            machines.append({
                "name": profile["name"],
                "guest_os": profile["guest_os"],
                "architecture": profile["architecture"],
                "memory_mb": profile["memory_mb"],
                "cpus": profile["cpus"],
                "disk_size_bytes": profile["disk_size_bytes"],
                "installed": profile["installed"],
                "running": _vm_is_running(directory, profile),
            })
        except VMManagerError as error:
            machines.append({"name": directory.name, "state": "invalid", "error": str(error)})
        if len(machines) >= 500:
            break
    return {"schema": "dak.vm-list.v1", "store": str(store), "machines": machines}


def _process_info(pid: int) -> dict[str, Any] | None:
    if pid <= 0:
        return None
    system = platform.system()
    if system == "Linux":
        proc = Path("/proc") / str(pid)
        if not proc.exists():
            return None
        try:
            executable = str((proc / "exe").resolve(strict=True))
            arguments = [part.decode("utf-8", "replace") for part in (proc / "cmdline").read_bytes().split(b"\0") if part]
            return {"executable": executable, "arguments": arguments, "command_line": " ".join(arguments)}
        except (OSError, RuntimeError):
            return {"unknown": True}
    if system == "Windows":
        powershell = _find_program(("powershell.exe", "pwsh.exe"))
        if not powershell:
            return {"unknown": True}
        script = (
            "$p = Get-CimInstance Win32_Process -Filter 'ProcessId = " + str(pid) + "'; "
            "if ($null -eq $p) { exit 3 }; "
            "$p | Select-Object -Property ExecutablePath,CommandLine | ConvertTo-Json -Compress"
        )
        try:
            result = subprocess.run(
                [powershell, "-NoLogo", "-NoProfile", "-NonInteractive", "-Command", script],
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                timeout=8,
                check=False,
                shell=False,
            )
            if result.returncode == 3:
                return None
            if result.returncode != 0 or not result.stdout.strip():
                return {"unknown": True}
            data = json.loads(result.stdout)
            if not isinstance(data, dict):
                return {"unknown": True}
            return {"executable": data.get("ExecutablePath", ""), "arguments": None, "command_line": data.get("CommandLine", "")}
        except (OSError, subprocess.SubprocessError, json.JSONDecodeError):
            return {"unknown": True}
    ps = _find_program(("ps",))
    if not ps:
        return {"unknown": True}
    try:
        result = subprocess.run(
            [ps, "-ww", "-p", str(pid), "-o", "command="],
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=5,
            check=False,
            shell=False,
        )
        command_line = result.stdout.strip()
        if result.returncode != 0:
            try:
                os.kill(pid, 0)
            except ProcessLookupError:
                return None
            except OSError:
                return {"unknown": True}
            return {"unknown": True}
        if not command_line:
            return {"unknown": True}
        return {"executable": "", "arguments": None, "command_line": command_line}
    except (OSError, subprocess.SubprocessError):
        return {"unknown": True}


def _run_matches(info: dict[str, Any] | None, run: dict[str, Any], profile: dict[str, Any]) -> bool:
    if not info:
        return False
    expected_exe = os.path.normcase(str(Path(run.get("executable", "")).resolve()))
    actual_exe = os.path.normcase(str(Path(info.get("executable", "")).resolve())) if info.get("executable") else ""
    if actual_exe and actual_exe != expected_exe:
        return False
    command_line = info.get("command_line", "")
    arguments = info.get("arguments")
    if isinstance(arguments, list):
        if "-name" not in arguments:
            return False
        position = arguments.index("-name")
        if position + 1 >= len(arguments) or arguments[position + 1] != f"DAK-VM-{profile['name']}":
            return False
        return any(profile["disk_path"] in argument for argument in arguments)
    normalized = command_line.casefold().replace("/", "\\")
    expected_disk = profile["disk_path"].casefold().replace("/", "\\")
    while "\\\\" in normalized:
        normalized = normalized.replace("\\\\", "\\")
    while "\\\\" in expected_disk:
        expected_disk = expected_disk.replace("\\\\", "\\")
    return (
        expected_exe.casefold() in normalized
        and f"DAK-VM-{profile['name']}".casefold() in normalized
        and expected_disk in normalized
    )


def _load_run_state(directory: Path) -> dict[str, Any] | None:
    path = directory / "run.json"
    if not path.exists() and not path.is_symlink():
        return None
    if path.is_symlink():
        raise VMManagerError("VM run state must not be a symbolic link.")
    return _read_json(path)


def _vm_is_running(directory: Path, profile: dict[str, Any]) -> bool:
    run = _load_run_state(directory)
    if not run or type(run.get("pid")) is not int:
        return False
    info = _process_info(run["pid"])
    if info is None:
        return False
    if info.get("unknown"):
        return True
    return _run_matches(info, run, profile)


def _prepare_uefi_variables(plan: dict[str, Any], directory: Path) -> None:
    template_value = plan.get("uefi_variables_template")
    destination_value = plan.get("uefi_variables_destination")
    if not template_value or not destination_value:
        return
    template = _regular_file(template_value, "UEFI variables template")
    destination = Path(destination_value)
    if destination.is_symlink():
        raise VMManagerError("UEFI variables destination must not be a symbolic link.")
    if destination.exists():
        if not destination.is_file():
            raise VMManagerError("UEFI variables destination is not a regular file.")
        return
    temporary = directory / ".firmware-vars.tmp"
    try:
        shutil.copyfile(template, temporary)
        if os.name != "nt":
            os.chmod(temporary, 0o600)
        os.replace(temporary, destination)
    except OSError as error:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass
        raise VMManagerError(f"Cannot prepare private UEFI variables file: {error}") from error



def _prepare_snapshot_overlay(plan: dict[str, Any], directory: Path) -> None:
    overlay_value = plan.get("snapshot_overlay_path")
    if not overlay_value:
        return
    overlay = Path(overlay_value)
    try:
        if overlay.parent.is_symlink():
            raise VMManagerError("Snapshot overlay directory must not be a symbolic link.")
        overlay.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        if overlay.parent.resolve() != (directory / "snapshots").resolve():
            raise VMManagerError("Snapshot overlay must use the managed snapshots directory.")
    except (OSError, ValueError) as error:
        raise VMManagerError("Snapshot overlay must stay inside the VM directory.") from error
    if overlay.exists() or overlay.is_symlink():
        raise VMManagerError("Snapshot overlay path already exists; refusing to overwrite it.")
    qemu_img = _find_program(("qemu-img", "qemu-img.exe"))
    if not qemu_img:
        raise VMManagerError("qemu-img is required to create the temporary snapshot overlay.")
    command = [qemu_img, "create", "-f", "qcow2", "-b", plan["disk_path"], "-F", "qcow2", str(overlay)]
    try:
        result = subprocess.run(
            command,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=180,
            check=False,
            shell=False,
        )
    except (OSError, subprocess.SubprocessError) as error:
        if overlay.is_file() and not overlay.is_symlink():
            overlay.unlink(missing_ok=True)
        raise VMManagerError(f"Cannot create QEMU snapshot overlay: {error}") from error
    if result.returncode != 0 or overlay.is_symlink() or not overlay.is_file():
        detail = (result.stderr or result.stdout or "qemu-img did not create the overlay").strip()
        if overlay.is_file() and not overlay.is_symlink():
            overlay.unlink(missing_ok=True)
        raise VMManagerError(f"Snapshot overlay creation failed: {detail[:1200]}")


def _cleanup_run_artifacts(directory: Path, run: dict[str, Any]) -> None:
    value = run.get("snapshot_overlay_path")
    if not value:
        return
    if not isinstance(value, str) or not value:
        raise VMManagerError("Snapshot overlay state path must be a non-empty string.")
    overlay = Path(value)
    if overlay.is_symlink():
        raise VMManagerError("Refusing to remove a symbolic-link snapshot overlay.")
    try:
        resolved = overlay.resolve(strict=False)
        expected_parent = (directory / "snapshots").resolve()
        if resolved.parent != expected_parent or not re.fullmatch(r"run-[0-9a-f]{16}\.qcow2", resolved.name):
            raise ValueError("unexpected overlay location or filename")
    except (OSError, ValueError) as error:
        raise VMManagerError("Snapshot overlay cleanup path is not a managed snapshot file.") from error
    if resolved.exists():
        if not resolved.is_file():
            raise VMManagerError("Snapshot overlay cleanup target is not a regular file.")
        resolved.unlink()

def start_vm(name: str, **options: Any) -> dict[str, Any]:
    directory, profile = load_profile(name, root=options.get("root"))
    run_path = directory / "run.json"
    prior = _load_run_state(directory)
    if prior and type(prior.get("pid")) is int and _vm_is_running(directory, profile):
        raise VMManagerError(f"VM is already running with PID {prior['pid']}.")
    if prior and not run_path.is_symlink():
        _cleanup_run_artifacts(directory, prior)
        run_path.unlink(missing_ok=True)
    network = options.get("network")
    plan = build_qemu_plan(
        name,
        iso=options.get("iso"),
        network=network,
        persistent=bool(options.get("persistent", False)),
        acceleration=options.get("acceleration", "auto"),
        uefi_code=options.get("uefi_code"),
        uefi_vars=options.get("uefi_vars"),
        display=options.get("display", "default"),
        root=options.get("root"),
    )
    _prepare_snapshot_overlay(plan, directory)
    try:
        _prepare_uefi_variables(plan, directory)
        log_dir = directory / "logs"
        if log_dir.is_symlink():
            raise VMManagerError("VM log directory must not be a symbolic link.")
        log_dir.mkdir(exist_ok=True, mode=0o700)
        log_path = log_dir / "qemu.log"
        if log_path.is_symlink():
            raise VMManagerError("VM log file must not be a symbolic link.")
        with log_path.open("ab") as log:
            kwargs: dict[str, Any] = {
                "stdin": subprocess.DEVNULL,
                "stdout": log,
                "stderr": subprocess.STDOUT,
                "close_fds": True,
                "shell": False,
            }
            if os.name == "nt":
                kwargs["creationflags"] = getattr(subprocess, "DETACHED_PROCESS", 0x00000008) | getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0x00000200)
            else:
                kwargs["start_new_session"] = True
            process = subprocess.Popen(plan["argv"], **kwargs)
    except (OSError, subprocess.SubprocessError, VMManagerError) as error:
        _cleanup_run_artifacts(directory, plan)
        if isinstance(error, VMManagerError):
            raise
        raise VMManagerError(f"QEMU failed to start: {error}") from error
    time.sleep(0.25)
    if process.poll() is not None:
        _cleanup_run_artifacts(directory, plan)
        try:
            detail = log_path.read_text(encoding="utf-8", errors="replace")[-2000:]
        except OSError:
            detail = ""
        raise VMManagerError(f"QEMU exited during startup with code {process.returncode}. {detail}")
    run = {
        "schema": "dak.vm-run.v1",
        "name": profile["name"],
        "pid": process.pid,
        "executable": plan["binary"],
        "disk_path": profile["disk_path"],
        "snapshot_overlay_path": plan.get("snapshot_overlay_path"),
        "started_at": _utc_now(),
        "log_path": str(log_path),
        "acceleration": plan["acceleration"],
    }
    try:
        _atomic_json(run_path, run)
    except Exception:
        try:
            if os.name == "nt":
                taskkill = _find_program(("taskkill.exe",))
                if taskkill:
                    subprocess.run([taskkill, "/PID", str(process.pid), "/T"], timeout=10, check=False, shell=False)
            else:
                os.kill(process.pid, signal.SIGTERM)
        except OSError:
            pass
        _cleanup_run_artifacts(directory, run)
        raise
    return {"started": True, "pid": process.pid, "name": profile["name"], "plan": plan, "log_path": str(log_path)}


def mark_installed(name: str, *, root: Path | None = None) -> dict[str, Any]:
    directory, profile = load_profile(name, root=root)
    if _vm_is_running(directory, profile):
        raise VMManagerError("Stop the VM before marking its guest installation complete.")
    profile["installed"] = True
    _atomic_json(directory / "vm.json", profile)
    return {"name": profile["name"], "installed": True}


def stop_vm(name: str, *, root: Path | None = None) -> dict[str, Any]:
    directory, profile = load_profile(name, root=root)
    run_path = directory / "run.json"
    run = _load_run_state(directory)
    if not run:
        return {"stopped": False, "state": "not-running", "name": profile["name"]}
    pid = run.get("pid")
    if type(pid) is not int or pid <= 0:
        raise VMManagerError("VM process state is malformed; refusing to signal a process.")
    info = _process_info(pid)
    if info is None:
        _cleanup_run_artifacts(directory, run)
        run_path.unlink(missing_ok=True)
        return {"stopped": False, "state": "stale-process-record-removed", "name": profile["name"]}
    if info.get("unknown"):
        raise VMManagerError("Cannot verify process identity on this host; refusing to signal or remove snapshot files.")
    if not _run_matches(info, run, profile):
        raise VMManagerError("PID no longer identifies this exact DAK VM process; refusing to terminate it.")
    if os.name == "nt":
        taskkill = _find_program(("taskkill.exe",))
        if not taskkill:
            raise VMManagerError("taskkill.exe is unavailable; close the VM window manually.")
        result = subprocess.run(
            [taskkill, "/PID", str(pid), "/T"],
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=10,
            check=False,
            shell=False,
        )
        if result.returncode != 0:
            raise VMManagerError(f"Windows could not stop the VM process: {(result.stderr or result.stdout).strip()[:800]}")
    else:
        try:
            os.kill(pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
        except OSError as error:
            raise VMManagerError(f"Cannot signal VM process: {error}") from error
    deadline = time.monotonic() + 8.0
    while time.monotonic() < deadline:
        current = _process_info(pid)
        if current is None:
            _cleanup_run_artifacts(directory, run)
            run_path.unlink(missing_ok=True)
            return {"stopped": True, "name": profile["name"], "pid": pid}
        if current.get("unknown"):
            time.sleep(0.2)
            continue
        if not _run_matches(current, run, profile):
            _cleanup_run_artifacts(directory, run)
            run_path.unlink(missing_ok=True)
            return {"stopped": True, "name": profile["name"], "pid": pid}
        time.sleep(0.2)
    raise VMManagerError("Stop was requested, but QEMU is still present. Close the guest window or stop it from the host process manager.")


def _android_cli_path() -> str | None:
    # The new Android CLI currently exposes emulator management on Linux/macOS.
    # Its emulator subcommand is documented as disabled on Windows, so Windows
    # hosts use the long-standing SDK Emulator executable fallback.
    if platform.system() == "Windows":
        return None
    return _find_program(("android",))


def _android_cli_arguments() -> list[str]:
    android = _android_cli_path()
    if not android:
        raise VMManagerError("Android CLI is not available on this host.")
    arguments = [android]
    sdk = os.environ.get("ANDROID_SDK_ROOT") or os.environ.get("ANDROID_HOME")
    if sdk:
        arguments.append(f"--sdk={Path(sdk).expanduser()}")
    arguments.append("--no-metrics")
    return arguments


def _android_emulator_path() -> str | None:
    candidates: list[Path] = []
    for key in ("ANDROID_SDK_ROOT", "ANDROID_HOME"):
        value = os.environ.get(key)
        if value:
            sdk = Path(value).expanduser()
            candidates.append(sdk / "emulator" / ("emulator.exe" if os.name == "nt" else "emulator"))
    found = _find_program(("emulator.exe", "emulator"))
    if found:
        return found
    for candidate in candidates:
        if candidate.is_file() and not candidate.is_symlink():
            return str(candidate.resolve())
    return None


def _android_adb_path() -> str | None:
    found = _find_program(("adb.exe", "adb"))
    if found:
        return found
    for key in ("ANDROID_SDK_ROOT", "ANDROID_HOME"):
        value = os.environ.get(key)
        if value:
            candidate = Path(value).expanduser() / "platform-tools" / ("adb.exe" if os.name == "nt" else "adb")
            if candidate.is_file() and not candidate.is_symlink():
                return str(candidate.resolve())
    return None


def _parse_android_cli_avds(output: str) -> list[str]:
    avds: list[str] = []
    for line in output.splitlines():
        clean = re.sub(r"\x1b\[[0-9;]*m", "", line).strip()
        if not clean or clean.casefold().startswith("avd id"):
            continue
        fields = clean.split()
        if len(fields) < 4:
            continue
        has_api = any(re.fullmatch(r"android-[A-Za-z0-9._-]+", field, re.IGNORECASE) for field in fields)
        has_status = any(field.casefold() in {"online", "offline", "running", "stopped"} for field in fields)
        candidate = fields[0]
        if has_api and has_status and _AVD_RE.fullmatch(candidate) and candidate not in avds:
            avds.append(candidate)
        if len(avds) >= 200:
            break
    return avds


def android_list_avds() -> dict[str, Any]:
    android = _android_cli_path()
    if android:
        command = _android_cli_arguments() + ["emulator", "list", "--long"]
        try:
            result = subprocess.run(
                command,
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                timeout=30,
                check=False,
                shell=False,
            )
        except (OSError, subprocess.SubprocessError) as error:
            result = None
            cli_error = str(error)
        else:
            cli_error = (result.stderr or result.stdout).strip()[:1000]
        if result is not None and result.returncode == 0:
            avds = _parse_android_cli_avds(result.stdout)
            if avds:
                return {
                    "schema": "dak.android-avd-list.v1",
                    "backend": "android-cli",
                    "android_cli": android,
                    "avds": avds,
                }
            # A successful empty result may mean there are no AVDs. Still try
            # the SDK Emulator fallback if installed, which is useful on
            # systems with independently managed Android SDK roots.
        elif not _android_emulator_path():
            raise VMManagerError(f"Android CLI could not list AVDs: {cli_error}")

    emulator = _android_emulator_path()
    if not emulator:
        raise VMManagerError(
            "No Android AVD manager was found. Install Android CLI on Linux/macOS, "
            "or Android Studio SDK Emulator and set ANDROID_SDK_ROOT."
        )
    try:
        result = subprocess.run(
            [emulator, "-list-avds"],
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=20,
            check=False,
            shell=False,
        )
    except (OSError, subprocess.SubprocessError) as error:
        raise VMManagerError(f"Cannot query Android AVDs: {error}") from error
    if result.returncode != 0:
        raise VMManagerError(f"Android Emulator could not list AVDs: {(result.stderr or result.stdout).strip()[:1000]}")
    avds = []
    for line in result.stdout.splitlines():
        value = line.strip()
        if value and _AVD_RE.fullmatch(value) and value not in avds:
            avds.append(value)
        if len(avds) >= 200:
            break
    return {"schema": "dak.android-avd-list.v1", "backend": "sdk-emulator", "emulator": emulator, "avds": avds}


def android_start(avd: str, *, headless: bool = False, cold: bool = False) -> dict[str, Any]:
    selected = _safe_avd_name(avd)
    listing = android_list_avds()
    if selected not in listing["avds"]:
        raise VMManagerError(f"Android AVD was not found: {selected}")

    store = _ensure_store()
    log_dir = store / "android"
    if log_dir.is_symlink():
        raise VMManagerError("Android emulator log directory must not be a symbolic link.")
    log_dir.mkdir(exist_ok=True, mode=0o700)
    log_path = log_dir / f"{selected}.log"
    if log_path.is_symlink():
        raise VMManagerError("Android emulator log file must not be a symbolic link.")

    android = _android_cli_path()
    if android:
        argv = _android_cli_arguments() + ["emulator", "start"]
        if cold:
            argv.append("--cold")
        if headless:
            argv.append("--headless")
        argv.append(selected)
        try:
            with log_path.open("a", encoding="utf-8") as log:
                kwargs: dict[str, Any] = {
                    "stdin": subprocess.DEVNULL,
                    "stdout": log,
                    "stderr": subprocess.STDOUT,
                    "close_fds": True,
                    "shell": False,
                }
                if os.name == "nt":
                    kwargs["creationflags"] = getattr(subprocess, "DETACHED_PROCESS", 0x00000008) | getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0x00000200)
                else:
                    kwargs["start_new_session"] = True
                process = subprocess.Popen(argv, **kwargs)
        except OSError as error:
            raise VMManagerError(f"Android CLI failed to launch AVD {selected}: {error}") from error
        time.sleep(0.25)
        return_code = process.poll()
        if return_code is not None and return_code != 0:
            try:
                detail = log_path.read_text(encoding="utf-8", errors="replace")[-1600:]
            except OSError:
                detail = ""
            raise VMManagerError(f"Android CLI could not start {selected}: {detail}")
        return {
            "started": True,
            "avd": selected,
            "backend": "android-cli",
            "pid": process.pid,
            "headless": headless,
            "cold_boot": cold,
            "log_path": str(log_path),
            "boot_state": "Android CLI start command is running detached and will wait until the AVD is ready.",
            "networking": "uses the Android Emulator's AVD network configuration",
        }

    emulator = _android_emulator_path()
    if not emulator:
        raise VMManagerError("Android Emulator was not found. Install Android Studio SDK Emulator and set ANDROID_SDK_ROOT.")
    argv = [emulator, "-avd", selected, "-no-boot-anim"]
    if cold:
        argv.append("-no-snapshot")
    if headless:
        argv.append("-no-window")
    try:
        with log_path.open("ab") as log:
            kwargs: dict[str, Any] = {
                "stdin": subprocess.DEVNULL,
                "stdout": log,
                "stderr": subprocess.STDOUT,
                "close_fds": True,
                "shell": False,
            }
            if os.name == "nt":
                kwargs["creationflags"] = getattr(subprocess, "DETACHED_PROCESS", 0x00000008) | getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0x00000200)
            else:
                kwargs["start_new_session"] = True
            process = subprocess.Popen(argv, **kwargs)
    except OSError as error:
        raise VMManagerError(f"Android Emulator failed to start: {error}") from error
    time.sleep(0.25)
    if process.poll() is not None:
        raise VMManagerError(f"Android Emulator exited during startup with code {process.returncode}. See {log_path}.")
    return {
        "started": True,
        "avd": selected,
        "backend": "sdk-emulator",
        "pid": process.pid,
        "argv": argv,
        "headless": headless,
        "cold_boot": cold,
        "log_path": str(log_path),
        "boot_state": "Emulator process started; Android is still booting.",
        "networking": "uses the Android Emulator's AVD network configuration",
    }


def android_stop(serial: str) -> dict[str, Any]:
    if not isinstance(serial, str) or not _SERIAL_RE.fullmatch(serial):
        raise VMManagerError("Android Emulator serial must look like emulator-5554.")
    android = _android_cli_path()
    if android:
        command = _android_cli_arguments() + ["emulator", "stop", serial]
        try:
            result = subprocess.run(
                command,
                stdin=subprocess.DEVNULL,
                capture_output=True,
                text=True,
                timeout=90,
                check=False,
                shell=False,
            )
        except (OSError, subprocess.SubprocessError) as error:
            raise VMManagerError(f"Android CLI could not stop {serial}: {error}") from error
        if result.returncode != 0:
            raise VMManagerError(f"Android CLI could not stop {serial}: {(result.stderr or result.stdout).strip()[:800]}")
        return {"stopped": True, "serial": serial, "backend": "android-cli"}

    adb = _android_adb_path()
    if not adb:
        raise VMManagerError("adb was not found. Install Android SDK Platform Tools.")
    try:
        result = subprocess.run(
            [adb, "-s", serial, "emu", "kill"],
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=10,
            check=False,
            shell=False,
        )
    except (OSError, subprocess.SubprocessError) as error:
        raise VMManagerError(f"Cannot stop Android Emulator {serial}: {error}") from error
    if result.returncode != 0:
        raise VMManagerError(f"adb could not stop {serial}: {(result.stderr or result.stdout).strip()[:800]}")
    return {"stopped": True, "serial": serial, "backend": "adb"}

def doctor() -> dict[str, Any]:
    report: dict[str, Any] = {
        "schema": "dak.vm-doctor.v1",
        "host_os": platform.system(),
        "host_architecture": _host_architecture(),
        "vm_store": str(vm_store_root()),
        "qemu_img": _find_program(("qemu-img", "qemu-img.exe")),
        "qemu_system": {
            "x86_64": _qemu_system("x86_64"),
            "aarch64": _qemu_system("aarch64"),
        },
        "android_cli": _android_cli_path(),
        "android_emulator": _android_emulator_path(),
        "android_adb": _android_adb_path(),
        "hardware_acceleration_hint": {
            "Linux": "KVM requires accessible /dev/kvm and matching guest/host architecture.",
            "Windows": "WHPX must be enabled in Windows Features and supported by this QEMU build.",
            "Darwin": "HVF requires a supported macOS host and QEMU build.",
        }.get(platform.system(), "QEMU TCG software emulation is the portable fallback."),
        "network_default": "disabled for QEMU virtual machines",
        "guest_images_downloaded": False,
        "host_packages_installed": False,
    }
    return report


def _emit(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True))


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="dak-vm", description="Manage DAK host-side QEMU VMs and Android Emulator AVDs.")
    commands = parser.add_subparsers(dest="command", required=True)

    commands.add_parser("doctor", help="inspect installed QEMU, Android SDK tools and host acceleration hints")
    commands.add_parser("list", help="list managed QEMU guest machines")

    create = commands.add_parser("create", help="create a qcow2-backed virtual machine profile")
    create.add_argument("name")
    create.add_argument("--guest-os", choices=sorted(_GUEST_OSES), default="linux")
    create.add_argument("--architecture", choices=sorted(_ARCHITECTURES), default="x86_64")
    create.add_argument("--memory-mb", type=int, default=4096)
    create.add_argument("--cpus", type=int, default=4)
    create.add_argument("--disk-gb", type=int, default=64)
    create.add_argument("--network-enabled", action="store_true", help="make user-mode NAT the VM's saved network default")

    def add_launch_options(command: argparse.ArgumentParser) -> None:
        command.add_argument("name")
        command.add_argument("--iso", help="local installation ISO; never downloaded by DAK")
        network = command.add_mutually_exclusive_group()
        network.add_argument("--network", action="store_true", help="enable QEMU user-mode NAT for this run")
        network.add_argument("--no-network", action="store_true", help="disable guest networking for this run")
        command.add_argument("--persistent", action="store_true", help="write guest changes to the qcow2 disk instead of a temporary snapshot")
        command.add_argument("--acceleration", choices=("auto", "kvm", "hvf", "whpx", "tcg"), default="auto")
        command.add_argument("--uefi-code", help="local OVMF/AAVMF firmware code image")
        command.add_argument("--uefi-vars", help="local writable firmware variables template; copied into the VM directory")
        command.add_argument("--display", choices=("default", "none"), default="default")

    plan = commands.add_parser("plan", help="show the exact full-system QEMU argv without launching a guest")
    add_launch_options(plan)
    start = commands.add_parser("start", help="start a QEMU full-system guest in a detached host process")
    add_launch_options(start)

    installed = commands.add_parser("mark-installed", help="mark the guest OS as installed after completing its installer")
    installed.add_argument("name")

    stop = commands.add_parser("stop", help="stop a managed QEMU guest after verifying its process identity")
    stop.add_argument("name")

    avds = commands.add_parser("android-list", help="list Android Emulator virtual devices already installed on this host")
    android = commands.add_parser("android-start", help="launch an existing Android Emulator AVD")
    android.add_argument("--avd", required=True)
    android.add_argument("--headless", action="store_true")
    android.add_argument("--cold", action="store_true", help="request a cold boot instead of loading the saved quick-boot snapshot")
    android_stop_parser = commands.add_parser("android-stop", help="stop an Android Emulator through adb")
    android_stop_parser.add_argument("--serial", required=True)

    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "doctor":
            result = doctor()
        elif args.command == "list":
            result = list_vms()
        elif args.command == "create":
            result = create_vm(
                args.name,
                guest_os=args.guest_os,
                architecture=args.architecture,
                memory_mb=args.memory_mb,
                cpus=args.cpus,
                disk_gb=args.disk_gb,
                network_enabled=args.network_enabled,
            )
        elif args.command in {"plan", "start"}:
            network = True if args.network else False if args.no_network else None
            options = {
                "iso": args.iso,
                "network": network,
                "persistent": args.persistent,
                "acceleration": args.acceleration,
                "uefi_code": args.uefi_code,
                "uefi_vars": args.uefi_vars,
                "display": args.display,
            }
            result = build_qemu_plan(args.name, **options) if args.command == "plan" else start_vm(args.name, **options)
        elif args.command == "mark-installed":
            result = mark_installed(args.name)
        elif args.command == "stop":
            result = stop_vm(args.name)
        elif args.command == "android-list":
            result = android_list_avds()
        elif args.command == "android-start":
            result = android_start(args.avd, headless=args.headless, cold=args.cold)
        elif args.command == "android-stop":
            result = android_stop(args.serial)
        else:
            raise VMManagerError("Unsupported command.")
        _emit(result)
        return 0
    except (VMManagerError, OSError, subprocess.SubprocessError, ValueError) as error:
        print(f"dak-vm: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
