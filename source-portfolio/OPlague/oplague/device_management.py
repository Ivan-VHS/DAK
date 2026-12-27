"""Capability-gated Windows device and driver management for OPlague.

Inspection remains non-mutating. This module is the separate, explicit write
path: exact targets, expiring plans, typed confirmation, signed INF packages,
backups, documented PnPUtil commands, post-state checks and an audit journal.
"""
from __future__ import annotations

import ctypes
import hashlib
import json
import os
import re
import secrets
import subprocess
import sys
import uuid
from dataclasses import asdict, dataclass
from datetime import datetime, timedelta, timezone
from pathlib import Path
from typing import Any, Callable, Mapping

from oplague.inspection import inspect_package
from tools.authenticode import inspect_authenticode_files
from tools.inf_catalog import parse_inf_document
from tools.pnp_inventory import query_windows_pnp_devices

PLAN_SCHEMA = "oplage.device-driver-management-plan.v1"
RESULT_SCHEMA = "oplage.device-driver-transaction.v1"
PLAN_TTL_SECONDS = 600
MAX_PACKAGE_FILES = 10_000
MAX_PACKAGE_BYTES = 2 * 1024 * 1024 * 1024
MAX_COMMAND_OUTPUT = 128 * 1024
_OEM_INF = re.compile(r"^oem[0-9]+\.inf$", re.IGNORECASE)
_DEVICE_ACTIONS = {
    "device.enable": "/enable-device",
    "device.disable": "/disable-device",
    "device.restart": "/restart-device",
}
_CRITICAL_CLASSES = {
    "computer", "system", "processor", "diskdrive", "scsiadapter", "hdc",
}
_HIGH_IMPACT_CLASSES = {"display", "net", "network", "keyboard", "mouse"}


class DeviceManagementError(RuntimeError):
    """A management request failed a platform, policy, trust or verification gate."""


@dataclass(frozen=True, slots=True)
class ManagementPlan:
    schema: str
    transaction_id: str
    operation: str
    target_instance_id: str
    package_reference: str
    package_sha256: str
    before: dict[str, Any]
    affected_devices: tuple[dict[str, Any], ...]
    warnings: tuple[str, ...]
    created_utc: str
    expires_utc: str
    confirmation: str

    def to_dict(self) -> dict[str, Any]:
        value = asdict(self)
        value["affected_devices"] = list(self.affected_devices)
        value["warnings"] = list(self.warnings)
        return value


def _utc_now() -> datetime:
    return datetime.now(timezone.utc)


def _utc_text(value: datetime) -> str:
    return value.astimezone(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")


def _default_state_dir() -> Path:
    root = (
        os.environ.get("LOCALAPPDATA")
        or os.environ.get("APPDATA")
        or str(Path.home() / ".local" / "share")
    )
    return Path(root) / "OPlague" / "transactions"


def _is_admin() -> bool:
    if os.name != "nt":
        return False
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())
    except (AttributeError, OSError):
        return False


def _device_fingerprint(device: Mapping[str, Any]) -> str:
    selected = {
        key: device.get(key)
        for key in (
            "instance_id", "class", "status", "problem_code", "present",
            "driver_version", "driver_provider", "hardware_ids",
        )
    }
    canonical = json.dumps(
        selected, ensure_ascii=False, sort_keys=True, separators=(",", ":"),
        allow_nan=False,
    ).encode("utf-8")
    return hashlib.sha256(canonical).hexdigest()


def _hash_file(path: Path) -> str:
    digest = hashlib.sha256()
    total = 0
    with path.open("rb") as source:
        while chunk := source.read(1024 * 1024):
            total += len(chunk)
            if total > MAX_PACKAGE_BYTES:
                raise DeviceManagementError("The selected package exceeds the 2 GiB limit")
            digest.update(chunk)
    return digest.hexdigest()


def _hash_package_tree(root: Path) -> tuple[str, int, int]:
    digest = hashlib.sha256()
    file_count = 0
    total_bytes = 0
    if root.is_symlink() or not root.is_dir():
        raise DeviceManagementError("Driver package root must be a regular directory")
    for path in sorted(root.rglob("*"), key=lambda item: item.as_posix().casefold()):
        if path.is_symlink():
            raise DeviceManagementError(f"Symbolic links are not allowed in driver packages: {path.name}")
        if path.is_dir():
            continue
        if not path.is_file():
            raise DeviceManagementError(f"Non-regular package entry is not allowed: {path.name}")
        file_count += 1
        if file_count > MAX_PACKAGE_FILES:
            raise DeviceManagementError("Driver package contains too many files")
        relative = path.relative_to(root).as_posix().encode("utf-8")
        digest.update(len(relative).to_bytes(4, "big"))
        digest.update(relative)
        file_digest = hashlib.sha256()
        with path.open("rb") as source:
            while chunk := source.read(1024 * 1024):
                total_bytes += len(chunk)
                if total_bytes > MAX_PACKAGE_BYTES:
                    raise DeviceManagementError("Driver package exceeds the 2 GiB limit")
                file_digest.update(chunk)
        digest.update(file_digest.digest())
    if file_count == 0:
        raise DeviceManagementError("Driver package directory is empty")
    return digest.hexdigest(), file_count, total_bytes


def _normalise_driver_state(payload: Any) -> dict[str, list[dict[str, Any]]]:
    if not isinstance(payload, dict):
        raise DeviceManagementError("Windows driver inventory has an invalid response shape")
    drivers = payload.get("drivers", [])
    bindings = payload.get("bindings", [])
    if isinstance(drivers, dict):
        drivers = [drivers]
    if isinstance(bindings, dict):
        bindings = [bindings]
    if not isinstance(drivers, list) or not isinstance(bindings, list):
        raise DeviceManagementError("Windows driver inventory is incomplete")
    return {
        "drivers": [dict(item) for item in drivers if isinstance(item, dict)],
        "bindings": [dict(item) for item in bindings if isinstance(item, dict)],
    }


_DRIVER_STATE_QUERY = r"""
$ErrorActionPreference = 'Stop'
$drivers = @(Get-WindowsDriver -Online | ForEach-Object {
    [pscustomobject]@{
        published_name = [string]$_.Driver
        original_file_name = [string]$_.OriginalFileName
        provider = [string]$_.ProviderName
        class = [string]$_.ClassName
        version = [string]$_.Version
        date = [string]$_.Date
        boot_critical = [bool]$_.BootCritical
    }
})
$bindings = @(Get-CimInstance -ClassName Win32_PnPSignedDriver | ForEach-Object {
    [pscustomobject]@{
        device_id = [string]$_.DeviceID
        inf_name = [string]$_.InfName
        version = [string]$_.DriverVersion
        provider = [string]$_.Manufacturer
        is_signed = [bool]$_.IsSigned
        signer = [string]$_.Signer
    }
})
[pscustomobject]@{ drivers = @($drivers); bindings = @($bindings) } |
    ConvertTo-Json -Depth 5 -Compress
"""


def query_windows_driver_state(
    *, runner: Callable[..., Any] = subprocess.run, platform_name: str = os.name,
    timeout_seconds: int = 90,
) -> dict[str, list[dict[str, Any]]]:
    """Read the live Driver Store and active PnP bindings through fixed commands."""
    if platform_name != "nt":
        raise DeviceManagementError("Driver management is currently Windows-only")
    completed = runner(
        ["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", _DRIVER_STATE_QUERY],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
        timeout=timeout_seconds, check=False, shell=False,
    )
    if completed.returncode:
        detail = (completed.stderr or "").strip()[:MAX_COMMAND_OUTPUT]
        raise DeviceManagementError(detail or "Windows driver inventory query failed")
    try:
        payload = json.loads((completed.stdout or "").lstrip("\ufeff"))
    except json.JSONDecodeError as error:
        raise DeviceManagementError("Windows driver inventory returned invalid JSON") from error
    return _normalise_driver_state(payload)


def _load_native_guard() -> Callable[[str, str, str], None]:
    candidates: list[Path] = []
    override = os.environ.get("OPLAGUE_DRIVER_GUARD_LIBRARY")
    if override:
        candidates.append(Path(override).expanduser())
    bundle_root = getattr(sys, "_MEIPASS", None)
    if bundle_root:
        candidates.append(Path(bundle_root) / "oplague_driver_guard.dll")
    repository_root = Path(__file__).resolve().parents[1]
    candidates.extend([
        repository_root / "native" / "build" / "oplague_driver_guard.dll",
        repository_root / "native" / "oplague_driver_guard.dll",
    ])
    library_path = next((path for path in candidates if path.is_file()), None)
    if library_path is None:
        raise DeviceManagementError(
            "Native mutation guard is not built. Build native/oplague_driver_guard.c "
            "with the Windows C compiler before enabling device or driver changes."
        )
    try:
        library = ctypes.CDLL(str(library_path))
        validate = library.oplague_validate_mutation_request
        validate.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
        validate.restype = ctypes.c_int
    except (OSError, AttributeError) as error:
        raise DeviceManagementError(f"Cannot load the native mutation guard: {error}") from error

    def guard(operation: str, target: str, package_reference: str) -> None:
        try:
            code = validate(
                operation.encode("utf-8"), target.encode("utf-8"),
                package_reference.encode("utf-8"),
            )
        except (UnicodeEncodeError, OSError) as error:
            raise DeviceManagementError("Mutation request cannot be encoded for native validation") from error
        if code != 0:
            raise DeviceManagementError(f"Native request guard rejected the operation (code {code})")

    return guard


class DeviceManagementService:
    """Prepare and apply explicit, expiring Windows device/driver transactions."""

    def __init__(
        self, *,
        device_provider: Callable[[], list[dict[str, Any]]] = query_windows_pnp_devices,
        driver_provider: Callable[[], dict[str, list[dict[str, Any]]]] = query_windows_driver_state,
        signature_checker: Callable[..., dict[str, Any]] = inspect_authenticode_files,
        runner: Callable[..., Any] = subprocess.run,
        admin_check: Callable[[], bool] = _is_admin,
        platform_name: str = os.name,
        guard: Callable[[str, str, str], None] | None = None,
        pnputil_path: str | os.PathLike[str] | None = None,
        state_dir: str | os.PathLike[str] | None = None,
        clock: Callable[[], datetime] = _utc_now,
    ) -> None:
        self.device_provider = device_provider
        self.driver_provider = driver_provider
        self.signature_checker = signature_checker
        self.runner = runner
        self.admin_check = admin_check
        self.platform_name = platform_name
        self.guard = guard
        self.clock = clock
        self.state_dir = Path(state_dir) if state_dir is not None else _default_state_dir()
        system_root = os.environ.get("SystemRoot", r"C:\Windows")
        self.pnputil_path = str(
            pnputil_path or (Path(system_root) / "System32" / "pnputil.exe")
        )
        self._consumed_plans: set[str] = set()
        self._transactions: dict[str, dict[str, Any]] = {}
        self._load_audit_history()

    def _require_windows(self) -> None:
        if self.platform_name != "nt":
            raise DeviceManagementError("Device and driver changes are currently supported on Windows only")

    def _require_admin(self) -> None:
        self._require_windows()
        if not self.admin_check():
            raise DeviceManagementError(
                "This operation requires an elevated Windows session. "
                "Close OPlague and launch it explicitly with Run as administrator."
            )

    def _device(self, instance_id: str) -> dict[str, Any]:
        if not isinstance(instance_id, str) or not instance_id.strip() or len(instance_id) > 2048:
            raise DeviceManagementError("Select one exact Plug-and-Play instance ID")
        matches = [
            row for row in self.device_provider()
            if str(row.get("instance_id") or row.get("pnp_id") or "").casefold()
            == instance_id.casefold()
        ]
        if len(matches) != 1:
            raise DeviceManagementError("The exact device instance is missing or ambiguous; refresh the inventory")
        return dict(matches[0])

    def _driver_state(self) -> dict[str, list[dict[str, Any]]]:
        return _normalise_driver_state(self.driver_provider())

    def _new_plan(
        self, operation: str, *, target: str = "", package_reference: str = "",
        package_sha256: str = "", before: dict[str, Any] | None = None,
        affected_devices: tuple[dict[str, Any], ...] = (),
        warnings: tuple[str, ...] = (),
    ) -> ManagementPlan:
        now = self.clock()
        transaction_id = uuid.uuid4().hex
        confirmation = f"APPLY {secrets.token_hex(3).upper()}"
        return ManagementPlan(
            schema=PLAN_SCHEMA,
            transaction_id=transaction_id,
            operation=operation,
            target_instance_id=target,
            package_reference=package_reference,
            package_sha256=package_sha256,
            before=dict(before or {}),
            affected_devices=affected_devices,
            warnings=warnings,
            created_utc=_utc_text(now),
            expires_utc=_utc_text(now + timedelta(seconds=PLAN_TTL_SECONDS)),
            confirmation=confirmation,
        )

    def prepare_device_action(self, operation: str, instance_id: str) -> ManagementPlan:
        self._require_windows()
        if operation not in _DEVICE_ACTIONS:
            raise DeviceManagementError("Unsupported device operation")
        device = self._device(instance_id)
        device_class = str(device.get("class") or "").casefold()
        if operation in {"device.disable", "device.restart"} and device_class in _CRITICAL_CLASSES:
            raise DeviceManagementError(
                f"Refusing {operation} for critical system device class {device.get('class')!r}"
            )
        warnings: list[str] = []
        if device_class in _HIGH_IMPACT_CLASSES:
            warnings.append(
                "High-impact device class: the operation may interrupt display, network or input access."
            )
        if not device.get("present", True):
            warnings.append("The selected device is currently not present; verification may require reconnection.")
        return self._new_plan(
            operation, target=instance_id,
            before={"device": device, "device_fingerprint": _device_fingerprint(device)},
            affected_devices=({"instance_id": instance_id, "name": device.get("name"), "class": device.get("class")},),
            warnings=tuple(warnings),
        )

    def _inspect_driver_package(self, inf_path: str | os.PathLike[str]) -> dict[str, Any]:
        path = Path(inf_path).expanduser()
        if path.is_symlink() or path.suffix.casefold() != ".inf" or not path.is_file():
            raise DeviceManagementError("Select a regular, non-symlink .inf driver file")
        resolved = path.resolve(strict=True)
        report = inspect_package(resolved)
        metadata = report.get("inf_metadata", {})
        catalog_name = ""
        if isinstance(metadata, dict):
            catalog_name = str(
                metadata.get("catalogfile")
                or metadata.get("catalogfile.nt")
                or ""
            ).strip().strip('"')
        if (
            not catalog_name or Path(catalog_name).name != catalog_name
            or "/" in catalog_name or "\\" in catalog_name
            or catalog_name in {".", ".."}
            or any(ord(character) < 32 for character in catalog_name)
        ):
            raise DeviceManagementError("INF does not declare a simple, package-local CatalogFile")
        catalog_path = resolved.parent / catalog_name
        if catalog_path.is_symlink() or not catalog_path.is_file():
            raise DeviceManagementError("The INF catalog file is missing or is not a regular file")
        signature = self.signature_checker([catalog_path])
        rows = signature.get("results", []) if isinstance(signature, dict) else []
        if len(rows) != 1 or rows[0].get("status") != "Valid":
            status = rows[0].get("status", "Unknown") if rows else "Unknown"
            raise DeviceManagementError(
                f"Driver catalog signature is not valid (Windows trust status: {status})"
            )
        evidence = parse_inf_document(resolved.read_text(encoding="utf-8-sig", errors="replace"))
        device_ids = evidence.get("device_ids", [])
        if not isinstance(device_ids, list) or not device_ids:
            raise DeviceManagementError("INF contains no directly parseable model Hardware/Compatible IDs")
        package_digest, file_count, total_bytes = _hash_package_tree(resolved.parent)
        return {
            "path": str(resolved),
            "root": str(resolved.parent),
            "sha256": package_digest,
            "file_count": file_count,
            "total_bytes": total_bytes,
            "catalog_path": str(catalog_path),
            "catalog_sha256": _hash_file(catalog_path),
            "inf_sha256": str(report.get("sha256") or ""),
            "device_ids": [str(item) for item in device_ids],
            "metadata": dict(metadata) if isinstance(metadata, dict) else {},
        }

    def prepare_driver_stage(self, inf_path: str | os.PathLike[str]) -> ManagementPlan:
        self._require_windows()
        package = self._inspect_driver_package(inf_path)
        return self._new_plan(
            "driver.stage",
            package_reference=package["path"],
            package_sha256=package["sha256"],
            before={"package": package, "driver_names_before": [
                row.get("published_name") for row in self._driver_state()["drivers"]
            ]},
            warnings=(
                "This stages the signed package in Driver Store but does not bind it to a device.",
                "No package payload is executed by OPlague.",
            ),
        )

    def prepare_driver_install(
        self, inf_path: str | os.PathLike[str]
    ) -> ManagementPlan:
        self._require_windows()
        package = self._inspect_driver_package(inf_path)
        wanted_ids = {value.casefold() for value in package["device_ids"]}
        candidates = []
        for device in self.device_provider():
            device_ids = device.get("hardware_ids", []) + device.get("compatible_ids", [])
            if any(str(value).casefold() in wanted_ids for value in device_ids):
                candidates.append(dict(device))
        if len(candidates) != 1:
            raise DeviceManagementError(
                "Install/update requires exactly one evidence-matched device. "
                f"Found {len(candidates)} candidates; stage the package or narrow the INF first."
            )
        device = candidates[0]
        if str(device.get("class") or "").casefold() in _CRITICAL_CLASSES:
            raise DeviceManagementError("Driver update is blocked for a critical system device class")
        state = self._driver_state()
        device_id = str(device.get("instance_id") or device.get("pnp_id") or "")
        bindings = [
            row for row in state["bindings"]
            if str(row.get("device_id") or "").casefold() == device_id.casefold()
        ]
        if len(bindings) != 1 or not _OEM_INF.fullmatch(str(bindings[0].get("inf_name") or "")):
            raise DeviceManagementError(
                "A verified previous OEM driver package is required before an update can be planned"
            )
        old_inf = str(bindings[0]["inf_name"])
        old_package = next(
            (row for row in state["drivers"]
             if str(row.get("published_name") or "").casefold() == old_inf.casefold()),
            None,
        )
        if not old_package or old_package.get("boot_critical"):
            raise DeviceManagementError("The current driver is missing from Driver Store or is boot-critical")
        return self._new_plan(
            "driver.install",
            target=device_id,
            package_reference=package["path"],
            package_sha256=package["sha256"],
            before={
                "device": device,
                "device_fingerprint": _device_fingerprint(device),
                "binding": bindings[0],
                "old_inf": old_inf,
                "old_package": old_package,
                "package": package,
            },
            affected_devices=({
                "instance_id": device_id,
                "name": device.get("name"),
                "class": device.get("class"),
                "current_inf": old_inf,
            },),
            warnings=(
                "Windows PnPUtil may update any device for which Windows ranks this package as a better match.",
                "The current driver package will be exported before installation.",
                "Automatic rollback is attempted only if the new package is used by this exact target alone.",
            ),
        )

    def prepare_driver_removal(self, published_name: str) -> ManagementPlan:
        self._require_windows()
        if not isinstance(published_name, str) or not _OEM_INF.fullmatch(published_name):
            raise DeviceManagementError("Select one exact Driver Store name such as oem42.inf")
        state = self._driver_state()
        package = next(
            (row for row in state["drivers"]
             if str(row.get("published_name") or "").casefold() == published_name.casefold()),
            None,
        )
        if package is None:
            raise DeviceManagementError("The selected third-party driver package is not present")
        if package.get("boot_critical"):
            raise DeviceManagementError("Boot-critical driver packages cannot be removed by OPlague")
        users = [
            row for row in state["bindings"]
            if str(row.get("inf_name") or "").casefold() == published_name.casefold()
        ]
        if users:
            raise DeviceManagementError(
                f"Driver package is still bound to {len(users)} device(s); "
                "OPlague will not force-uninstall or delete an in-use package."
            )
        return self._new_plan(
            "driver.remove",
            package_reference=published_name,
            before={"package": package, "users": []},
            warnings=(
                "OPlague exports and verifies a local backup before removing this unused package.",
                "PnPUtil is called without /uninstall or /force.",
            ),
        )

    def _guard_request(self, plan: ManagementPlan) -> None:
        guard = self.guard or _load_native_guard()
        package = plan.package_reference if plan.operation in {
            "driver.stage", "driver.install"
        } else plan.package_reference
        guard(plan.operation, plan.target_instance_id, package)

    def _run_pnputil(self, arguments: list[str]) -> dict[str, Any]:
        self._require_windows()
        completed = self.runner(
            [self.pnputil_path, *arguments],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=300,
            check=False,
            shell=False,
        )
        stdout = (completed.stdout or "")[:MAX_COMMAND_OUTPUT]
        stderr = (completed.stderr or "")[:MAX_COMMAND_OUTPUT]
        if completed.returncode:
            detail = stderr.strip() or stdout.strip() or f"PnPUtil exited with code {completed.returncode}"
            raise DeviceManagementError(detail)
        return {"exit_code": completed.returncode, "stdout": stdout, "stderr": stderr}

    def _ensure_package_unchanged(self, plan: ManagementPlan) -> None:
        package = plan.before.get("package")
        if not isinstance(package, dict):
            raise DeviceManagementError("The plan has no verified package manifest")
        digest, file_count, total_bytes = _hash_package_tree(Path(plan.package_reference).parent)
        if (
            digest != plan.package_sha256
            or digest != package.get("sha256")
            or file_count != package.get("file_count")
            or total_bytes != package.get("total_bytes")
        ):
            raise DeviceManagementError("Driver package changed after the plan was prepared")

    def _backup_driver(self, published_name: str, transaction_id: str) -> Path:
        if not _OEM_INF.fullmatch(published_name):
            raise DeviceManagementError("Backup target is not a published third-party INF name")
        destination = self.state_dir / transaction_id / "driver-backup"
        if destination.exists() and destination.is_symlink():
            raise DeviceManagementError("Transaction backup path must not be a symbolic link")
        destination.mkdir(parents=True, exist_ok=True)
        self._run_pnputil(["/export-driver", published_name, str(destination)])
        inf_files = list(destination.rglob("*.inf"))
        if not inf_files or any(path.is_symlink() for path in inf_files):
            raise DeviceManagementError("Driver export completed without a verifiable INF backup")
        _digest, file_count, total_bytes = _hash_package_tree(destination)
        if file_count < 1 or total_bytes < 1:
            raise DeviceManagementError("Driver export is empty and cannot be used for recovery")
        return destination

    def _load_audit_history(self) -> None:
        journal = self.state_dir / "transactions.jsonl"
        if self.state_dir.is_symlink() or journal.is_symlink() or not journal.is_file():
            return
        if journal.stat().st_size > 16 * 1024 * 1024:
            return
        try:
            lines = journal.read_text(encoding="utf-8").splitlines()
        except (OSError, UnicodeError):
            return
        for line in lines[-4000:]:
            try:
                record = json.loads(line)
            except json.JSONDecodeError:
                continue
            if not isinstance(record, dict):
                continue
            transaction_id = record.get("transaction_id")
            if (
                record.get("schema") == RESULT_SCHEMA
                and isinstance(transaction_id, str)
                and re.fullmatch(r"[0-9a-f]{32}", transaction_id)
            ):
                self._transactions[transaction_id] = record

    def recent_transactions(self, limit: int = 50) -> list[dict[str, Any]]:
        if isinstance(limit, bool) or not isinstance(limit, int) or not 1 <= limit <= 500:
            raise ValueError("limit must be an integer in 1..500")
        return list(self._transactions.values())[-limit:]

    def _driver_store_package_matches(
        self, driver_state: dict[str, list[dict[str, Any]]],
        published_name: str, package: dict[str, Any],
    ) -> bool:
        rows = [
            row for row in driver_state["drivers"]
            if str(row.get("published_name") or "").casefold() == published_name.casefold()
        ]
        if len(rows) != 1:
            return False
        inf_path = Path(str(rows[0].get("original_file_name") or ""))
        if inf_path.is_symlink() or not inf_path.is_file():
            return False
        if _hash_file(inf_path) != package.get("inf_sha256"):
            return False
        metadata = package.get("metadata")
        if not isinstance(metadata, dict):
            return False
        catalog_name = str(
            metadata.get("catalogfile") or metadata.get("catalogfile.nt") or ""
        ).strip().strip('"')
        if (
            not catalog_name or Path(catalog_name).name != catalog_name
            or "/" in catalog_name or "\\" in catalog_name
        ):
            return False
        catalog_path = inf_path.parent / catalog_name
        if catalog_path.is_symlink() or not catalog_path.is_file():
            return False
        return _hash_file(catalog_path) == package.get("catalog_sha256")

    def _verified_backup_inf(
        self, backup_root: Path
    ) -> tuple[Path, dict[str, Any]]:
        inf_files = [
            path for path in backup_root.rglob("*.inf")
            if path.is_file() and not path.is_symlink()
        ]
        if len(inf_files) != 1:
            raise DeviceManagementError(
                "The exported driver must contain exactly one regular INF to support verified recovery"
            )
        backup_package = self._inspect_driver_package(inf_files[0])
        return inf_files[0], backup_package

    def _append_audit(self, record: dict[str, Any]) -> None:
        self.state_dir.mkdir(parents=True, exist_ok=True)
        if self.state_dir.is_symlink():
            raise DeviceManagementError("Transaction state directory must not be a symbolic link")
        if not self.state_dir.is_absolute():
            raise DeviceManagementError("Transaction state directory must be absolute")
        journal = self.state_dir / "transactions.jsonl"
        if journal.is_symlink():
            raise DeviceManagementError("Transaction journal must not be a symbolic link")
        encoded = json.dumps(
            record, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
        ) + "\n"
        with journal.open("a", encoding="utf-8", newline="\n") as stream:
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())

    def apply_plan(self, plan: ManagementPlan, confirmation: str) -> dict[str, Any]:
        if not isinstance(plan, ManagementPlan) or plan.schema != PLAN_SCHEMA:
            raise DeviceManagementError("Unsupported or malformed management plan")
        if plan.transaction_id in self._consumed_plans:
            raise DeviceManagementError("This plan has already been consumed")
        now = self.clock()
        expires = datetime.fromisoformat(plan.expires_utc.replace("Z", "+00:00"))
        if now > expires:
            raise DeviceManagementError("The plan expired; refresh evidence and prepare a new plan")
        if not isinstance(confirmation, str) or not secrets.compare_digest(
            confirmation.strip(), plan.confirmation
        ):
            raise DeviceManagementError("Typed confirmation did not match; no system change was made")
        self._require_admin()
        self._guard_request(plan)
        pending = {
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "applying",
            "target_instance_id": plan.target_instance_id,
            "package_reference": plan.package_reference,
            "package_sha256": plan.package_sha256,
            "created_utc": plan.created_utc,
            "started_utc": _utc_text(now),
        }
        # Persist an intent before the first OS write. If the process exits
        # mid-command, the journal still exposes an interrupted transaction.
        self._append_audit(pending)
        self._consumed_plans.add(plan.transaction_id)

        try:
            if plan.operation in _DEVICE_ACTIONS:
                record = self._apply_device_plan(plan)
            elif plan.operation == "driver.stage":
                record = self._apply_driver_stage_plan(plan)
            elif plan.operation == "driver.install":
                record = self._apply_driver_install_plan(plan)
            elif plan.operation == "driver.remove":
                record = self._apply_driver_removal_plan(plan)
            else:
                raise DeviceManagementError("Unsupported management operation")
        except Exception as error:
            failed = {
                **pending,
                "status": "failed_or_interrupted",
                "error": str(error)[:2048],
                "recovery_note": "Re-query device and Driver Store state before retrying; OS-side effects may be unknown.",
                "completed_utc": _utc_text(self.clock()),
            }
            self._transactions[plan.transaction_id] = failed
            self._append_audit(failed)
            raise
        self._transactions[plan.transaction_id] = record
        self._append_audit(record)
        return record

    def _apply_device_plan(self, plan: ManagementPlan) -> dict[str, Any]:
        before = self._device(plan.target_instance_id)
        if _device_fingerprint(before) != plan.before.get("device_fingerprint"):
            raise DeviceManagementError("Device state changed after planning; prepare a fresh transaction")
        operation = _DEVICE_ACTIONS[plan.operation]
        command = self._run_pnputil([operation, plan.target_instance_id])
        after = self._device(plan.target_instance_id)
        problem = after.get("problem_code")
        disabled = problem == 22 or str(after.get("status") or "").casefold() == "disabled"
        if plan.operation == "device.disable":
            verified = disabled
        elif plan.operation == "device.enable":
            verified = not disabled and problem in (None, 0)
        else:
            verified = bool(after.get("present", True)) and problem in (None, 0)
        inverse = {
            "device.enable": "device.disable",
            "device.disable": "device.enable",
        }.get(plan.operation)
        record = {
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "completed" if verified else "verification_required",
            "target_instance_id": plan.target_instance_id,
            "before": before,
            "after": after,
            "command": [operation, plan.target_instance_id],
            "command_result": command,
            "verified": verified,
            "rollback_operation": inverse,
            "recovery_note": (
                "A state inverse is available for enable/disable. Restart has no inverse operation."
                if inverse else "Restart is not reversible; inspect the device state manually if it remains unhealthy."
            ),
            "created_utc": plan.created_utc,
            "completed_utc": _utc_text(self.clock()),
        }
        return record

    def _apply_driver_stage_plan(self, plan: ManagementPlan) -> dict[str, Any]:
        self._ensure_package_unchanged(plan)
        before = self._driver_state()
        command = self._run_pnputil(["/add-driver", plan.package_reference])
        after = self._driver_state()
        existing = {
            str(row.get("published_name") or "").casefold()
            for row in before["drivers"]
        }
        added = [
            str(row.get("published_name") or "")
            for row in after["drivers"]
            if str(row.get("published_name") or "").casefold() not in existing
        ]
        package = plan.before.get("package", {})
        matching = [
            str(row.get("published_name") or "")
            for row in after["drivers"]
            if self._driver_store_package_matches(
                after, str(row.get("published_name") or ""), package
            )
        ]
        verified = len(matching) == 1
        return {
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "staged" if verified else "verification_required",
            "package_path": plan.package_reference,
            "package_sha256": plan.package_sha256,
            "published_names_added": added,
            "published_names_matching_package": matching,
            "command": ["/add-driver", plan.package_reference],
            "command_result": command,
            "verified": verified,
            "rollback_note": (
                "A newly staged package may be deleted only after confirming it is unused by every device."
            ),
            "created_utc": plan.created_utc,
            "completed_utc": _utc_text(self.clock()),
        }

    def _apply_driver_install_plan(self, plan: ManagementPlan) -> dict[str, Any]:
        self._ensure_package_unchanged(plan)
        device = self._device(plan.target_instance_id)
        if _device_fingerprint(device) != plan.before.get("device_fingerprint"):
            raise DeviceManagementError("Target device changed after planning; prepare a fresh transaction")
        before_state = self._driver_state()
        old_inf = str(plan.before.get("old_inf") or "")
        binding = next(
            (row for row in before_state["bindings"]
             if str(row.get("device_id") or "").casefold() == plan.target_instance_id.casefold()),
            None,
        )
        if not binding or str(binding.get("inf_name") or "").casefold() != old_inf.casefold():
            raise DeviceManagementError("Current driver binding changed after planning")
        backup = self._backup_driver(old_inf, plan.transaction_id)
        backup_sha256, backup_file_count, backup_total_bytes = _hash_package_tree(backup)
        backup_inf, backup_package = self._verified_backup_inf(backup)
        self._append_audit({
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "backup_created",
            "target_instance_id": plan.target_instance_id,
            "old_inf": old_inf,
            "backup_directory": str(backup),
            "backup_inf_path": str(backup_inf),
            "backup_sha256": backup_sha256,
            "backup_file_count": backup_file_count,
            "backup_total_bytes": backup_total_bytes,
            "backup_inf_sha256": backup_package["inf_sha256"],
            "backup_catalog_sha256": backup_package["catalog_sha256"],
            "created_utc": plan.created_utc,
        })
        self._ensure_package_unchanged(plan)
        command = self._run_pnputil([
            "/add-driver", plan.package_reference, "/install",
        ])
        after_state = self._driver_state()
        after_binding = next(
            (row for row in after_state["bindings"]
             if str(row.get("device_id") or "").casefold() == plan.target_instance_id.casefold()),
            None,
        )
        new_inf = str(after_binding.get("inf_name") or "") if after_binding else ""
        changed = bool(new_inf and new_inf.casefold() != old_inf.casefold())
        store_package_verified = (
            changed and self._driver_store_package_matches(
                after_state, new_inf, plan.before["package"]
            )
        )
        after_device = self._device(plan.target_instance_id)
        healthy = after_device.get("problem_code") in (None, 0)
        status = "installed" if store_package_verified and healthy else (
            "verification_required" if changed else "staged_not_selected_by_windows_rank"
        )
        record = {
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": status,
            "target_instance_id": plan.target_instance_id,
            "old_inf": old_inf,
            "new_inf": new_inf,
            "before_binding": binding,
            "after_binding": after_binding,
            "after_device": after_device,
            "backup_directory": str(backup),
            "backup_inf_path": str(backup_inf),
            "backup_sha256": backup_sha256,
            "backup_inf_sha256": backup_package["inf_sha256"],
            "backup_catalog_sha256": backup_package["catalog_sha256"],
            "backup_file_count": backup_file_count,
            "backup_total_bytes": backup_total_bytes,
            "package_path": plan.package_reference,
            "package_sha256": plan.package_sha256,
            "command": ["/add-driver", plan.package_reference, "/install"],
            "command_result": command,
            "driver_store_package_verified": store_package_verified,
            "verified": store_package_verified and healthy,
            "rollback_available": store_package_verified,
            "rollback_note": (
                "Rollback is allowed only while this new package is bound to this one target device."
            ),
            "created_utc": plan.created_utc,
            "completed_utc": _utc_text(self.clock()),
        }
        return record

    def _apply_driver_removal_plan(self, plan: ManagementPlan) -> dict[str, Any]:
        published_name = plan.package_reference
        if not _OEM_INF.fullmatch(published_name):
            raise DeviceManagementError("Invalid published driver name")
        state = self._driver_state()
        current = next(
            (row for row in state["drivers"]
             if str(row.get("published_name") or "").casefold() == published_name.casefold()),
            None,
        )
        users = [
            row for row in state["bindings"]
            if str(row.get("inf_name") or "").casefold() == published_name.casefold()
        ]
        if not current or current.get("boot_critical") or users:
            raise DeviceManagementError("Package is missing, boot-critical or now in use; removal cancelled")
        backup = self._backup_driver(published_name, plan.transaction_id)
        backup_sha256, backup_file_count, backup_total_bytes = _hash_package_tree(backup)
        backup_inf, backup_package = self._verified_backup_inf(backup)
        self._append_audit({
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "backup_created",
            "package_reference": published_name,
            "backup_directory": str(backup),
            "backup_inf_path": str(backup_inf),
            "backup_sha256": backup_sha256,
            "backup_file_count": backup_file_count,
            "backup_total_bytes": backup_total_bytes,
            "backup_inf_sha256": backup_package["inf_sha256"],
            "backup_catalog_sha256": backup_package["catalog_sha256"],
            "created_utc": plan.created_utc,
        })
        # Deliberately omit /uninstall, /force and /reboot.
        command = self._run_pnputil(["/delete-driver", published_name])
        after = self._driver_state()
        remains = any(
            str(row.get("published_name") or "").casefold() == published_name.casefold()
            for row in after["drivers"]
        )
        record = {
            "schema": RESULT_SCHEMA,
            "transaction_id": plan.transaction_id,
            "operation": plan.operation,
            "status": "removed" if not remains else "verification_required",
            "package": current,
            "backup_directory": str(backup),
            "backup_inf_path": str(backup_inf),
            "backup_sha256": backup_sha256,
            "backup_inf_sha256": backup_package["inf_sha256"],
            "backup_catalog_sha256": backup_package["catalog_sha256"],
            "backup_file_count": backup_file_count,
            "backup_total_bytes": backup_total_bytes,
            "command": ["/delete-driver", published_name],
            "command_result": command,
            "verified": not remains,
            "rollback_note": "The exported INF can be re-staged with PnPUtil /add-driver.",
            "created_utc": plan.created_utc,
            "completed_utc": _utc_text(self.clock()),
        }
        return record

    def prepare_device_rollback(self, transaction_id: str) -> ManagementPlan:
        record = self._transactions.get(transaction_id)
        if not record or record.get("operation") not in {"device.enable", "device.disable"}:
            raise DeviceManagementError("No reversible device-state transaction is available")
        inverse = record.get("rollback_operation")
        if inverse not in _DEVICE_ACTIONS:
            raise DeviceManagementError("This device operation has no automatic inverse")
        return self.prepare_device_action(inverse, str(record["target_instance_id"]))

    def rollback_driver_install(
        self, transaction_id: str, confirmation: str
    ) -> dict[str, Any]:
        record = self._transactions.get(transaction_id)
        if not record or record.get("operation") != "driver.install" or not record.get("rollback_available"):
            raise DeviceManagementError("No verified, rollback-capable driver update is available in this session")
        expected = f"ROLLBACK {transaction_id[:6].upper()}"
        if not isinstance(confirmation, str) or not secrets.compare_digest(confirmation.strip(), expected):
            raise DeviceManagementError(f"Type {expected!r} to confirm this rollback")
        self._require_admin()
        target = str(record.get("target_instance_id") or "")
        old_inf = str(record.get("old_inf") or "")
        new_inf = str(record.get("new_inf") or "")
        if not _OEM_INF.fullmatch(old_inf) or not _OEM_INF.fullmatch(new_inf):
            raise DeviceManagementError("Rollback package identifiers are invalid")
        state = self._driver_state()
        users = [
            row for row in state["bindings"]
            if str(row.get("inf_name") or "").casefold() == new_inf.casefold()
        ]
        if len(users) != 1 or str(users[0].get("device_id") or "").casefold() != target.casefold():
            raise DeviceManagementError(
                "The updated package is shared by other devices; automatic rollback would affect them. "
                "Manual recovery is required."
            )
        expected_backup = self.state_dir / transaction_id / "driver-backup"
        backup_root = Path(str(record.get("backup_directory") or ""))
        if (
            not backup_root.is_dir() or backup_root.is_symlink()
            or backup_root.resolve(strict=True) != expected_backup.resolve(strict=False)
        ):
            raise DeviceManagementError("Verified previous-driver backup is unavailable or outside this transaction")
        backup_sha256, backup_file_count, backup_total_bytes = _hash_package_tree(backup_root)
        if (
            backup_sha256 != record.get("backup_sha256")
            or backup_file_count != record.get("backup_file_count")
            or backup_total_bytes != record.get("backup_total_bytes")
        ):
            raise DeviceManagementError("Previous-driver backup bytes changed after the transaction")
        backup_inf = Path(str(record.get("backup_inf_path") or ""))
        if (
            backup_inf.is_symlink() or not backup_inf.is_file()
            or not backup_inf.resolve(strict=True).is_relative_to(backup_root.resolve(strict=True))
        ):
            raise DeviceManagementError("Previous-driver INF path is outside the verified backup")
        backup_package = self._inspect_driver_package(backup_inf)
        if (
            backup_package.get("inf_sha256") != record.get("backup_inf_sha256")
            or backup_package.get("catalog_sha256") != record.get("backup_catalog_sha256")
        ):
            raise DeviceManagementError("Previous-driver INF/catalog bytes changed after export")
        guard = self.guard or _load_native_guard()
        guard("driver.remove", "", new_inf)
        guard("driver.stage", "", str(backup_inf))
        pending = {
            "schema": RESULT_SCHEMA,
            "transaction_id": uuid.uuid4().hex,
            "operation": "driver.rollback",
            "status": "applying",
            "target_instance_id": target,
            "old_inf": old_inf,
            "new_inf": new_inf,
            "backup_sha256": backup_sha256,
            "created_utc": _utc_text(self.clock()),
        }
        self._append_audit(pending)
        try:
            self._run_pnputil(["/delete-driver", new_inf, "/uninstall"])
            self._run_pnputil(["/add-driver", str(backup_inf), "/install"])
            restored = self._driver_state()
        except Exception as error:
            failed = {
                **pending,
                "status": "rollback_failed_or_interrupted",
                "error": str(error)[:2048],
                "recovery_note": (
                    "Re-query the device binding and Driver Store before retrying. "
                    "The current driver state may be between removal and restoration."
                ),
                "completed_utc": _utc_text(self.clock()),
            }
            self._append_audit(failed)
            self._transactions[pending["transaction_id"]] = failed
            raise
        binding = next(
            (row for row in restored["bindings"]
             if str(row.get("device_id") or "").casefold() == target.casefold()),
            None,
        )
        verified = bool(binding and str(binding.get("inf_name") or "").casefold() == old_inf.casefold())
        result = {
            **pending,
            "schema": RESULT_SCHEMA,
            "operation": "driver.rollback",
            "status": "rolled_back" if verified else "manual_recovery_required",
            "target_instance_id": target,
            "old_inf": old_inf,
            "removed_new_inf": new_inf,
            "restored_binding": binding,
            "verified": verified,
            "created_utc": _utc_text(self.clock()),
            "completed_utc": _utc_text(self.clock()),
        }
        self._append_audit(result)
        return result


__all__ = [
    "PLAN_SCHEMA", "RESULT_SCHEMA", "ManagementPlan", "DeviceManagementError",
    "DeviceManagementService", "query_windows_driver_state",
]
