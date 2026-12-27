"""Explicit, journaled Windows device and driver operations.

The UI and plan builder remain unprivileged. This module is the effectful boundary:
it revalidates local evidence, requires elevation and a typed confirmation, saves
the prior package where one exists, invokes PnPUtil with an argv vector (never a
shell), verifies the resulting device state, and records recovery outcomes.
"""
from __future__ import annotations

import ctypes
import hashlib
import json
import os
import re
import shutil
import subprocess
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping

from tools.driver_compatibility import match_device_to_inf
from tools.inf_catalog import parse_inf_document

CONFIRMATION_PHRASE = "APPLY OPLAGUE DRIVER CHANGE"
MAX_PACKAGE_FILES = 4096
MAX_PACKAGE_FILE_BYTES = 512 * 1024 * 1024
MAX_PACKAGE_TOTAL_BYTES = 2 * 1024 * 1024 * 1024
MAX_INF_BYTES = 2 * 1024 * 1024
MAX_JOURNAL_BYTES = 16 *  1024 * 1024
_PUBLISHED_INF = re.compile(r"^oem[0-9]+\.inf$", re.IGNORECASE)
_SHA256 = re.compile(r"^[0-9a-f]{64}$")


class DriverOperationError(RuntimeError):
    """A driver or device operation could not safely complete."""


def _utc_now() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")


def _canonical(value: Any) -> bytes:
    try:
        return json.dumps(
            value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
        ).encode("utf-8")
    except (TypeError, ValueError, RecursionError) as error:
        raise DriverOperationError(f"operation data is not canonical JSON: {error}") from error


def fingerprint_package(package_root: str | Path) -> str:
    """Fingerprint every regular file in a driver folder with stable path ordering."""
    root = Path(package_root).expanduser()
    if root.is_symlink() or not root.is_dir():
        raise DriverOperationError("package root must be a regular directory, not a link")
    resolved_root = root.resolve(strict=True)
    files: list[Path] = []
    total_bytes = 0
    for path in resolved_root.rglob("*"):
        if path.is_symlink():
            raise DriverOperationError(f"package contains a symbolic link: {path.name}")
        if path.is_file():
            files.append(path)
            if len(files) > MAX_PACKAGE_FILES:
                raise DriverOperationError("package contains too many files")
            size = path.stat().st_size
            if size > MAX_PACKAGE_FILE_BYTES:
                raise DriverOperationError(f"package file exceeds the size limit: {path.name}")
            total_bytes += size
            if total_bytes > MAX_PACKAGE_TOTAL_BYTES:
                raise DriverOperationError("package exceeds the aggregate size limit")
        elif not path.is_dir():
            raise DriverOperationError(f"package contains a non-regular entry: {path.name}")
    if not files:
        raise DriverOperationError("package folder contains no regular files")

    digest = hashlib.sha256()
    for path in sorted(files, key=lambda item: item.relative_to(resolved_root).as_posix().casefold()):
        relative = path.relative_to(resolved_root).as_posix().encode("utf-8")
        size = path.stat().st_size
        digest.update(len(relative).to_bytes(4, "big"))
        digest.update(relative)
        digest.update(size.to_bytes(8, "big"))
        with path.open("rb") as stream:
            while chunk := stream.read(1024 * 1024):
                digest.update(chunk)
    return digest.hexdigest()


def _validate_plan(plan: Mapping[str, Any]) -> tuple[dict[str, Any], dict[str, Any]]:
    if not isinstance(plan, Mapping) or plan.get("schema") != "oplage.driver-operation-plan.v1":
        raise DriverOperationError("unsupported driver operation plan")
    supplied = plan.get("plan_sha256")
    unsigned = {key: value for key, value in plan.items() if key != "plan_sha256"}
    expected = hashlib.sha256(_canonical(unsigned)).hexdigest()
    if not isinstance(supplied, str) or not re.fullmatch(_SHA256, supplied) or supplied != expected:
        raise DriverOperationError("operation plan content digest is invalid")
    if plan.get("status") != "ready-for-review" or plan.get("blockers") != []:
        raise DriverOperationError("only a fully admitted, unblocked plan can be applied")
    if plan.get("execution_supported") is not True or plan.get("will_modify_system") is not False:
        raise DriverOperationError("plan is not an executable preview")
    target = plan.get("target")
    preconditions = plan.get("preconditions")
    security = plan.get("security_evidence")
    if not isinstance(target, dict) or not isinstance(preconditions, dict) or not isinstance(security, dict):
        raise DriverOperationError("plan target, preconditions and security evidence are required")
    if security.get("signature_status") != "trusted" or security.get("audit_status") != "passed":
        raise DriverOperationError("a passed package audit and trusted signature are required")
    if not isinstance(preconditions.get("package_sha256"), str) or not _SHA256.fullmatch(preconditions["package_sha256"]):
        raise DriverOperationError("plan package digest is invalid")
    return dict(target), dict(preconditions)


def _event(
    backend: Any, transaction_id: str, state: str, operation: str,
    instance_id: str, *, detail: str = "", recovery_path: str | None = None,
) -> None:
    writer = getattr(backend, "write_event", None)
    if writer is None:
        raise DriverOperationError("backend does not provide a durable transaction journal")
    writer({
        "schema": "oplage.driver-transaction-event.v1",
        "transaction_id": transaction_id,
        "timestamp_utc": _utc_now(),
        "state": state,
        "operation": operation,
        "device_instance_id": instance_id,
        "detail": detail[:1024],
        "recovery_path": recovery_path,
    })


def _require_confirmation(confirmation: str) -> None:
    if confirmation != CONFIRMATION_PHRASE:
        raise DriverOperationError(
            f"explicit confirmation is required; enter the exact phrase: {CONFIRMATION_PHRASE}"
        )


def _require_backend(backend: Any) -> None:
    if not backend.is_elevated():
        raise DriverOperationError("this operation requires an elevated administrator session")



_SAFE_DEVICE_CLASSES = {"media", "bluetooth", "image"}
_HID_CONTROLLER_TOKENS = ("gamepad", "game pad", "controller", "joystick", "xbox", "dualsense", "dualshock")


def _is_manageable_device(device: Mapping[str, Any]) -> bool:
    device_class = str(device.get("class") or "").strip().casefold()
    if device_class in _SAFE_DEVICE_CLASSES:
        return True
    if device_class == "hidclass":
        name = str(device.get("name") or "").casefold()
        return any(token in name for token in _HID_CONTROLLER_TOKENS)
    return False


def _fresh_target(backend: Any, instance_id: str, expected_ids: list[str]) -> dict[str, Any]:
    current = backend.find_device(instance_id)
    if not isinstance(current, dict) or current.get("instance_id", "").casefold() != instance_id.casefold():
        raise DriverOperationError("the exact target device is no longer present")
    live_ids = {
        value.casefold()
        for value in (current.get("hardware_ids") or []) + (current.get("compatible_ids") or [])
        if isinstance(value, str)
    }
    if expected_ids and not any(value.casefold() in live_ids for value in expected_ids):
        raise DriverOperationError("the live device identifiers no longer match the approved package")
    return current


def execute_driver_plan(
    plan: Mapping[str, Any],
    *,
    backup_dir: str | Path,
    confirmation: str,
    backend: Any | None = None,
) -> dict[str, Any]:
    """Apply a reviewed install/update plan through a revalidating platform backend."""
    if backend is None:
        backend = WindowsPnpUtilBackend()
    target, preconditions = _validate_plan(plan)
    operation = str(plan.get("operation") or "")
    if operation not in {"install", "update"}:
        raise DriverOperationError("driver package apply supports only install and update plans")
    _require_confirmation(confirmation)
    _require_backend(backend)

    instance_id = target.get("device_instance_id")
    package_root_value = target.get("package_path")
    inf_path_value = target.get("inf_path")
    if not isinstance(instance_id, str) or not instance_id.strip():
        raise DriverOperationError("plan has no exact device instance ID")
    if not isinstance(package_root_value, str) or not isinstance(inf_path_value, str):
        raise DriverOperationError("plan must contain package_path and inf_path")
    package_root = Path(package_root_value).expanduser()
    inf_path = Path(inf_path_value).expanduser()
    if package_root.is_symlink() or inf_path.is_symlink() or not inf_path.is_file():
        raise DriverOperationError("INF path must be a regular file inside the selected package")
    try:
        inf_path.resolve(strict=True).relative_to(package_root.resolve(strict=True))
    except (OSError, ValueError) as error:
        raise DriverOperationError("selected INF must be contained in the package folder") from error

    package_digest = fingerprint_package(package_root)
    if package_digest != preconditions.get("package_sha256"):
        raise DriverOperationError("package SHA-256 changed since plan creation")

    match = plan.get("compatibility_evidence")
    package_ids = target.get("package_device_ids")
    if not isinstance(match, dict) or not isinstance(package_ids, list) or not package_ids:
        raise DriverOperationError("plan is missing its device-to-INF compatibility evidence")
    inf_evidence = parse_inf_document(_read_inf(inf_path))
    actual_package_ids = inf_evidence.get("device_ids")
    if not isinstance(actual_package_ids, list) or not actual_package_ids:
        raise DriverOperationError("selected INF has no directly parsed hardware IDs")
    if match.get("match_type") != "hardware-id":
        raise DriverOperationError("driver installation requires a direct Hardware ID match; Compatible ID evidence is preview-only")
    planned_device_id = str(match.get("matched_device_id") or "")
    planned_inf_id = str(match.get("matched_inf_id") or "")
    if planned_device_id.casefold() != planned_inf_id.casefold() or not any(
        value.casefold() == planned_inf_id.casefold() for value in actual_package_ids
    ):
        raise DriverOperationError("approved Hardware ID is not present in the current INF contents")
    current_device = _fresh_target(backend, instance_id, actual_package_ids)
    if not _is_manageable_device(current_device):
        raise DriverOperationError("this device class is outside the managed peripheral allow-list")
    actual_match = match_device_to_inf(current_device, inf_evidence)
    if (
        not actual_match.get("matched")
        or actual_match.get("match_type") != "hardware-id"
        or str(actual_match.get("matched_device_id") or "").casefold() != planned_device_id.casefold()
        or str(actual_match.get("matched_inf_id") or "").casefold() != planned_inf_id.casefold()
    ):
        raise DriverOperationError("current hardware ID evidence differs from the approved plan")

    verify_package = getattr(backend, "verify_package", None)
    if verify_package is None:
        raise DriverOperationError("backend does not implement package signature verification")
    signature = verify_package(package_root, inf_path)
    if not isinstance(signature, dict) or signature.get("trusted") is not True:
        raise DriverOperationError("package catalogue signature could not be independently verified")

    # PnPUtil installs to all matching devices. Refuse a broad operation if the
    # selected INF would affect another currently enumerated device.
    matcher = getattr(backend, "find_devices_for_ids", None)
    if matcher is None:
        raise DriverOperationError("backend cannot prove the exact affected-device set")
    affected = matcher(actual_package_ids)
    if not isinstance(affected, list) or len(affected) != 1:
        raise DriverOperationError("package matches multiple or unverified devices; narrow the target first")
    if affected[0].get("instance_id", "").casefold() != instance_id.casefold():
        raise DriverOperationError("package matching no longer identifies the approved target")

    backup_root = Path(backup_dir).expanduser()
    if backup_root.is_symlink():
        raise DriverOperationError("backup root must not be a symbolic link")
    backup_root.mkdir(parents=True, exist_ok=True)
    if not backup_root.is_dir():
        raise DriverOperationError("backup root is not a directory")
    transaction_id = str(uuid.uuid4())
    transaction_backup = backup_root / transaction_id
    if transaction_backup.exists() or transaction_backup.is_symlink():
        raise DriverOperationError("transaction backup destination already exists")

    _event(backend, transaction_id, "preflighted", operation, instance_id)
    backup = None
    applied = False
    try:
        backup = backend.export_current_driver(instance_id, transaction_backup)
        if operation == "update" and not backup:
            raise DriverOperationError("update requires a verified export of the currently installed driver")
        _event(
            backend, transaction_id,
            "snapshot-created" if backup else "snapshot-not-required",
            operation, instance_id,
            detail="Current package exported before the change." if backup else "No previous driver package was bound.",
            recovery_path=str(transaction_backup) if backup else None,
        )
        _event(backend, transaction_id, "applying", operation, instance_id)
        apply_result = backend.apply_driver(inf_path, instance_id)
        applied = True
        _event(backend, transaction_id, "verifying", operation, instance_id)
        after = backend.verify_device(instance_id)
        expected_version = str(target.get("package_version") or "").strip()
        passed = (
            isinstance(after, dict)
            and after.get("status") == "OK"
            and (not expected_version or str(after.get("driver_version") or "").strip() == expected_version)
        )
        if not passed:
            raise DriverOperationError("post-install device state or driver version does not match the approved plan")
        result = {
            "schema": "oplage.driver-operation-result.v1",
            "transaction_id": transaction_id,
            "status": "committed",
            "operation": operation,
            "device_instance_id": instance_id,
            "package_sha256": package_digest,
            "apply_result": apply_result,
            "verification": {"passed": True, "device": after},
            "backup_path": str(transaction_backup) if backup else None,
            "recovery": "previous driver package exported" if backup else "no previous driver was present",
        }
        _event(backend, transaction_id, "committed", operation, instance_id,
               detail="Device state verified after the driver change.",
               recovery_path=str(transaction_backup) if backup else None)
        return result
    except Exception as error:
        if applied and backup:
            try:
                restore = backend.rollback_driver(transaction_backup, instance_id)
                _event(backend, transaction_id, "rolled-back", operation, instance_id,
                       detail=str(error), recovery_path=str(transaction_backup))
                return {
                    "schema": "oplage.driver-operation-result.v1",
                    "transaction_id": transaction_id,
                    "status": "rolled_back",
                    "operation": operation,
                    "device_instance_id": instance_id,
                    "error": str(error),
                    "rollback": restore,
                    "recovery_path": str(transaction_backup),
                }
            except Exception as rollback_error:
                _event(backend, transaction_id, "recovery-required", operation, instance_id,
                       detail=f"{error}; rollback failed: {rollback_error}",
                       recovery_path=str(transaction_backup))
                return {
                    "schema": "oplage.driver-operation-result.v1",
                    "transaction_id": transaction_id,
                    "status": "recovery_required",
                    "operation": operation,
                    "device_instance_id": instance_id,
                    "error": str(error),
                    "rollback_error": str(rollback_error),
                    "recovery_path": str(transaction_backup),
                }
        _event(backend, transaction_id, "failed" if not applied else "recovery-required",
               operation, instance_id, detail=str(error),
               recovery_path=str(transaction_backup) if transaction_backup.exists() else None)
        raise


def execute_device_action(
    operation: str,
    instance_id: str,
    *,
    confirmation: str,
    backend: Any | None = None,
) -> dict[str, Any]:
    """Enable, disable, restart or remove one exact PnP device instance."""
    if backend is None:
        backend = WindowsPnpUtilBackend()
    if operation not in {"enable", "disable", "restart", "remove"}:
        raise DriverOperationError("device action must be enable, disable, restart or remove")
    if not isinstance(instance_id, str) or not instance_id.strip() or len(instance_id) > 2048:
        raise DriverOperationError("a non-empty exact device instance ID is required")
    _require_confirmation(confirmation)
    _require_backend(backend)
    target = _fresh_target(backend, instance_id, [])
    if not _is_manageable_device(target):
        raise DriverOperationError("this device class is outside the managed peripheral allow-list")
    transaction_id = str(uuid.uuid4())
    _event(backend, transaction_id, "preflighted", operation, instance_id)
    _event(backend, transaction_id, "applying", operation, instance_id)
    applied = backend.apply_device_action(operation, instance_id)
    after = backend.find_device(instance_id)
    if operation == "remove":
        passed = after is None or after.get("present") is False
    elif operation == "disable":
        passed = isinstance(after, dict) and after.get("status") != "OK"
    else:
        passed = isinstance(after, dict) and after.get("status") == "OK"
    if not passed:
        _event(backend, transaction_id, "recovery-required", operation, instance_id,
               detail="The platform action returned but the requested device state was not observed.")
        raise DriverOperationError("device action did not reach its requested state")
    _event(backend, transaction_id, "committed", operation, instance_id,
           detail="The requested device lifecycle state was verified.")
    return {
        "schema": "oplage.device-operation-result.v1",
        "transaction_id": transaction_id,
        "status": "completed",
        "operation": operation,
        "device_instance_id": instance_id,
        "apply_result": applied,
        "verification": {"passed": True, "device": after},
    }


class WindowsPnpUtilBackend:
    """Windows PnPUtil adapter. Commands use fixed argv and never invoke a shell."""

    def __init__(self, *, timeout_seconds: int = 180, journal_path: str | Path | None = None) -> None:
        if isinstance(timeout_seconds, bool) or not isinstance(timeout_seconds, int) or not 1 <= timeout_seconds <= 600:
            raise ValueError("timeout_seconds must be an integer in 1..600")
        self.timeout_seconds = timeout_seconds
        if journal_path is None:
            base = Path(os.environ.get("LOCALAPPDATA") or Path.home()) / "OPlague"
            journal_path = base / "driver-transactions.jsonl"
        self.journal_path = Path(journal_path).expanduser()

    def is_elevated(self) -> bool:
        if os.name != "nt":
            return False
        try:
            return bool(ctypes.windll.shell32.IsUserAnAdmin())
        except (AttributeError, OSError):
            return False

    @staticmethod
    def _require_windows() -> None:
        if os.name != "nt":
            raise DriverOperationError("native driver and PnP operations are available only on Windows")

    def _run_pnputil(self, arguments: list[str]) -> dict[str, Any]:
        self._require_windows()
        executable = shutil.which("pnputil.exe")
        if not executable:
            system_root = Path(os.environ.get("SystemRoot", r"C:\Windows"))
            candidate = system_root / "System32" / "pnputil.exe"
            if candidate.is_file():
                executable = str(candidate)
        if not executable:
            raise DriverOperationError("pnputil.exe is not available on this Windows installation")
        try:
            completed = subprocess.run(
                [executable, *arguments],
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=self.timeout_seconds,
                check=False,
                shell=False,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            raise DriverOperationError(f"PnPUtil could not complete the request: {error}") from error
        result = {
            "exit_code": completed.returncode,
            "stdout": (completed.stdout or "")[-8192:],
            "stderr": (completed.stderr or "")[-8192:],
        }
        if completed.returncode != 0:
            detail = result["stderr"] or result["stdout"] or f"exit code {completed.returncode}"
            raise DriverOperationError(f"PnPUtil failed: {detail}")
        return result

    def find_device(self, instance_id: str) -> dict[str, Any] | None:
        self._require_windows()
        from tools.pnp_inventory import query_windows_pnp_devices
        for device in query_windows_pnp_devices():
            if device.get("instance_id", "").casefold() == instance_id.casefold():
                return device
        return None

    def find_devices_for_ids(self, device_ids: list[str]) -> list[dict[str, Any]]:
        self._require_windows()
        from tools.pnp_inventory import query_windows_pnp_devices
        expected = {value.casefold() for value in device_ids if isinstance(value, str)}
        results = []
        for device in query_windows_pnp_devices():
            observed = {
                value.casefold()
                for value in (device.get("hardware_ids") or []) + (device.get("compatible_ids") or [])
                if isinstance(value, str)
            }
            if expected.intersection(observed):
                results.append(device)
        return results

    def verify_package(self, package_root: Path, inf_path: Path) -> dict[str, Any]:
        self._require_windows()
        from tools.authenticode_inspector import inspect_signatures
        text = _read_inf(inf_path)
        evidence = parse_inf_document(text)
        version = evidence.get("version", {})
        catalog_name = version.get("catalogfile") or version.get("catalogfile.nt")
        if not isinstance(catalog_name, str) or not catalog_name.strip():
            raise DriverOperationError("INF does not declare a supported catalog file")
        catalog = (package_root / catalog_name).resolve(strict=True)
        try:
            catalog.relative_to(package_root.resolve(strict=True))
        except ValueError as error:
            raise DriverOperationError("catalog path escapes the selected package folder") from error
        if catalog.is_symlink() or not catalog.is_file():
            raise DriverOperationError("catalog must be a regular file in the selected package")
        report = inspect_signatures([catalog])
        row = report["results"][0]
        if row.get("status") != "Valid" or row.get("file_stable") is not True:
            raise DriverOperationError("Windows did not verify a stable, trusted package catalog signature")
        return {"trusted": True, "catalog": catalog.name, "signer": row.get("signer_subject")}

    def export_current_driver(self, instance_id: str, destination: Path) -> dict[str, Any] | None:
        device = self.find_device(instance_id)
        if device is None:
            raise DriverOperationError("target device disappeared before its driver backup")
        published_inf = Path(str(device.get("driver_inf_name") or "")).name.strip()
        if not published_inf:
            return None
        if not _PUBLISHED_INF.fullmatch(published_inf):
            raise DriverOperationError("current driver package name is not a published oem#.inf identifier")
        destination.mkdir(parents=True, exist_ok=False)
        result = self._run_pnputil(["/export-driver", published_inf, str(destination)])
        exported = sorted(destination.rglob("*.inf"))
        if not exported or any(path.is_symlink() for path in destination.rglob("*")):
            raise DriverOperationError("PnPUtil did not produce a valid driver package backup")
        return {"published_inf": published_inf, "path": str(destination), "export": result}

    def apply_driver(self, inf_path: Path, instance_id: str) -> dict[str, Any]:
        return self._run_pnputil(["/add-driver", str(inf_path), "/install"])

    def apply_device_action(self, operation: str, instance_id: str) -> dict[str, Any]:
        command = {
            "enable": "/enable-device",
            "disable": "/disable-device",
            "restart": "/restart-device",
            "remove": "/remove-device",
        }[operation]
        return self._run_pnputil([command, instance_id])

    def verify_device(self, instance_id: str) -> dict[str, Any] | None:
        return self.find_device(instance_id)

    def rollback_driver(self, backup_path: Path, instance_id: str) -> dict[str, Any]:
        files = sorted(backup_path.rglob("*.inf"))
        if len(files) != 1 or files[0].is_symlink():
            raise DriverOperationError("rollback requires exactly one exported INF package")
        return self._run_pnputil(["/add-driver", str(files[0]), "/install"])

    def write_event(self, event: dict[str, Any]) -> None:
        self.journal_path.parent.mkdir(parents=True, exist_ok=True)
        if self.journal_path.is_symlink():
            raise DriverOperationError("transaction journal must not be a symbolic link")
        current_size = self.journal_path.stat().st_size if self.journal_path.exists() else 0
        if current_size > MAX_JOURNAL_BYTES:
            raise DriverOperationError("transaction journal reached its size limit; archive it before continuing")
        encoded = _canonical(event) + b"\n"
        try:
            with self.journal_path.open("ab") as stream:
                stream.write(encoded)
                stream.flush()
                os.fsync(stream.fileno())
        except OSError as error:
            raise DriverOperationError(f"could not persist transaction event: {error}") from error


def _read_inf(path: Path) -> str:
    if path.stat().st_size > MAX_INF_BYTES:
        raise DriverOperationError("INF exceeds the supported 2 MiB input limit")
    raw = path.read_bytes()
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return raw.decode("utf-16")
    try:
        return raw.decode("utf-8-sig")
    except UnicodeDecodeError:
        return raw.decode("cp1252", errors="strict")
