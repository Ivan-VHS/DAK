"""Explicit, plan-bound Windows driver install/update adapter.

Inspection and planning stay read-only. This module delegates the actual
package-store operation to the fixed Windows System32 pnputil.exe executable.
It never runs a package installer, shell command, script, or DLL.
"""
from __future__ import annotations

import ctypes
import hashlib
import json
import os
import subprocess
from collections.abc import Iterable, Mapping
from pathlib import Path
from typing import Any, Callable

from tools.dry_run import check_plan_freshness
from tools.inf_catalog import parse_inf_document

_TIMEOUT_SECONDS = 180
_MAX_OUTPUT_CHARS = 16_384
_SUPPORTED_OPERATIONS = {"install", "update"}


class DriverApplyError(ValueError):
    """A driver operation failed a required safety precondition."""


def _plan_digest(plan: Mapping[str, Any]) -> str:
    unsigned = {key: value for key, value in plan.items() if key != "plan_sha256"}
    try:
        encoded = json.dumps(
            unsigned, ensure_ascii=False, sort_keys=True,
            separators=(",", ":"), allow_nan=False,
        ).encode("utf-8")
    except (TypeError, ValueError, RecursionError) as error:
        raise DriverApplyError(f"plan is not finite JSON: {error}") from error
    return hashlib.sha256(encoded).hexdigest()


def _reject_symlink_chain(path: Path) -> None:
    absolute = Path(os.path.abspath(os.fspath(path)))
    current = Path(absolute.anchor)
    for part in absolute.parts[1:]:
        current = current / part
        if current.is_symlink():
            raise DriverApplyError(f"symbolic link paths are not accepted: {current}")


def _resolve_file(value: str | os.PathLike[str], label: str) -> Path:
    path = Path(value).expanduser()
    _reject_symlink_chain(path)
    try:
        resolved = path.resolve(strict=True)
    except OSError as error:
        raise DriverApplyError(f"{label} cannot be resolved: {error}") from error
    if not resolved.is_file():
        raise DriverApplyError(f"{label} must be an existing regular file")
    return resolved


def _resolve_directory(value: str | os.PathLike[str], label: str) -> Path:
    path = Path(value).expanduser()
    _reject_symlink_chain(path)
    try:
        resolved = path.resolve(strict=True)
    except OSError as error:
        raise DriverApplyError(f"{label} cannot be resolved: {error}") from error
    if not resolved.is_dir():
        raise DriverApplyError(f"{label} must be an existing directory")
    return resolved


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _read_inf_evidence(path: Path) -> dict[str, Any]:
    raw = path.read_bytes()
    if raw.startswith((b"\\xff\\xfe", b"\\xfe\\xff")):
        content = raw.decode("utf-16")
    else:
        try:
            content = raw.decode("utf-8-sig")
        except UnicodeDecodeError:
            content = raw.decode("cp1252", errors="replace")
    try:
        return parse_inf_document(content)
    except (TypeError, ValueError) as error:
        raise DriverApplyError(f"selected INF could not be parsed: {error}") from error


def _is_administrator() -> bool:
    if os.name != "nt":
        return False
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())  # type: ignore[attr-defined]
    except (AttributeError, OSError):
        return False


def _system_pnputil() -> Path:
    windir = os.environ.get("WINDIR") or os.environ.get("SystemRoot")
    if not windir:
        raise DriverApplyError("WINDIR is not available")
    system32 = (Path(windir) / "System32").resolve(strict=True)
    candidate = system32 / "pnputil.exe"
    _reject_symlink_chain(candidate)
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as error:
        raise DriverApplyError(f"system pnputil.exe is unavailable: {error}") from error
    if resolved.parent != system32 or resolved.name.casefold() != "pnputil.exe" or not resolved.is_file():
        raise DriverApplyError("pnputil.exe did not resolve to the fixed Windows System32 location")
    return resolved


def apply_driver_plan(
    plan: Mapping[str, Any],
    *,
    package_path: str | os.PathLike[str],
    package_root: str | os.PathLike[str],
    inf_path: str | os.PathLike[str],
    current_devices: Iterable[Mapping[str, Any]],
    confirmation: str,
    current_inventory_revision: str | int | None = None,
    is_windows: bool | None = None,
    is_admin: bool | None = None,
    process_runner: Callable[..., Any] = subprocess.run,
) -> dict[str, Any]:
    """Apply a reviewed plan after revalidating package, INF, device and intent.

    confirmation must be exactly INSTALL DRIVER <plan_sha256> or UPDATE DRIVER
    <plan_sha256>. Current device records must come from a fresh Windows PnP query.
    """
    if not isinstance(plan, Mapping) or plan.get("schema") != "oplage.driver-operation-plan.v1":
        raise DriverApplyError("unsupported driver operation plan")
    digest = plan.get("plan_sha256")
    if not isinstance(digest, str) or digest != _plan_digest(plan):
        raise DriverApplyError("plan digest is invalid or the plan was modified")
    if plan.get("status") != "ready-for-review":
        raise DriverApplyError("only ready-for-review plans can be applied")
    if (plan.get("will_modify_system") is not False
            or plan.get("execution_performed") is not False
            or plan.get("execution_mode") != "explicit-approval-only"):
        raise DriverApplyError("plan is not eligible for explicit-approval execution")

    operation = plan.get("operation")
    if operation not in _SUPPORTED_OPERATIONS:
        raise DriverApplyError("only install and update are executable; rollback remains plan-only")
    target = plan.get("target")
    preconditions = plan.get("preconditions")
    security = plan.get("security_evidence")
    match = plan.get("compatibility_evidence")
    if not all(isinstance(value, Mapping) for value in (target, preconditions, security, match)):
        raise DriverApplyError("plan is missing target, precondition or evidence fields")
    if security.get("audit_status") != "passed" or security.get("signature_status") != "trusted":
        raise DriverApplyError("the plan must contain passed audit and trusted-signature evidence")
    if match.get("matched") is not True or match.get("match_type") != "hardware-id":
        raise DriverApplyError("only an exact Hardware ID match is eligible for installation")
    if plan.get("execution_supported") is not True:
        raise DriverApplyError("plan is not bound to an exact INF SHA-256 and trusted execution evidence")
    if plan.get("blockers") != [] or plan.get("warnings") != []:
        raise DriverApplyError("plans with blockers or review warnings cannot be applied")

    required_confirmation = f"{operation.upper()} DRIVER {digest}"
    if not isinstance(confirmation, str) or confirmation.strip() != required_confirmation:
        raise DriverApplyError(f"explicit confirmation must exactly equal: {required_confirmation}")

    package = _resolve_file(package_path, "package_path")
    root = _resolve_directory(package_root, "package_root")
    inf = _resolve_file(inf_path, "inf_path")
    if inf.suffix.casefold() != ".inf":
        raise DriverApplyError("inf_path must identify an INF file")
    try:
        inf.relative_to(root)
    except ValueError as error:
        raise DriverApplyError("selected INF must be inside the approved extracted package root") from error

    expected_inf_digest = preconditions.get("inf_sha256")
    if not isinstance(expected_inf_digest, str) or len(expected_inf_digest) != 64:
        raise DriverApplyError("the plan is not bound to a selected INF SHA-256")
    if _sha256(inf) != expected_inf_digest:
        raise DriverApplyError("selected INF SHA-256 changed since plan creation")

    inf_evidence = _read_inf_evidence(inf)
    target_id = target.get("device_instance_id")
    matched_id = match.get("matched_device_id")
    matched_inf_id = match.get("matched_inf_id")
    if not isinstance(target_id, str) or not target_id.strip():
        raise DriverApplyError("plan has no target device instance ID")
    if (not isinstance(matched_id, str) or not isinstance(matched_inf_id, str)
            or matched_id.casefold() != matched_inf_id.casefold()):
        raise DriverApplyError("plan does not contain one exact matched Hardware ID")
    declared_inf_ids = inf_evidence.get("device_ids", [])
    if not isinstance(declared_inf_ids, list) or matched_inf_id.casefold() not in {
        value.casefold() for value in declared_inf_ids if isinstance(value, str)
    }:
        raise DriverApplyError("selected INF does not declare the Hardware ID bound to the plan")

    freshness = check_plan_freshness(
        plan,
        current_package_sha256=_sha256(package),
        current_device_instance_id=target_id,
        current_inventory_revision=current_inventory_revision,
    )
    if not freshness["fresh"]:
        raise DriverApplyError("operation plan is stale: " + "; ".join(freshness["reasons"]))

    if isinstance(current_devices, (str, bytes)):
        raise DriverApplyError("current_devices must be a sequence of PnP device records")
    selected_device: Mapping[str, Any] | None = None
    for device in current_devices:
        if not isinstance(device, Mapping):
            continue
        current_id = device.get("pnp_id")
        if isinstance(current_id, str) and current_id.casefold() == target_id.casefold():
            selected_device = device
            break
    if selected_device is None:
        raise DriverApplyError("target device is no longer present in the current PnP inventory")
    live_hardware_ids = selected_device.get("hardware_ids", [])
    if not isinstance(live_hardware_ids, (list, tuple)) or matched_id.casefold() not in {
        value.casefold() for value in live_hardware_ids if isinstance(value, str)
    }:
        raise DriverApplyError("live PnP hardware IDs no longer contain the exact Hardware ID in the plan")

    windows = os.name == "nt" if is_windows is None else is_windows
    elevated = _is_administrator() if is_admin is None else is_admin
    if not windows:
        raise DriverApplyError("driver installation is supported only on Windows")
    if not elevated:
        raise DriverApplyError("administrator elevation is required")

    argv = [str(_system_pnputil()), "/add-driver", str(inf), "/install"]
    try:
        completed = process_runner(
            argv, capture_output=True, text=True, encoding="utf-8", errors="replace",
            timeout=_TIMEOUT_SECONDS, check=False, shell=False,
        )
    except subprocess.TimeoutExpired as error:
        raise DriverApplyError(f"pnputil timed out after {_TIMEOUT_SECONDS} seconds") from error
    except OSError as error:
        raise DriverApplyError(f"could not start system pnputil.exe: {error}") from error

    stdout = str(getattr(completed, "stdout", "") or "")[:_MAX_OUTPUT_CHARS]
    stderr = str(getattr(completed, "stderr", "") or "")[:_MAX_OUTPUT_CHARS]
    return {
        "schema": "oplage.driver-apply-result.v1",
        "status": "applied" if completed.returncode == 0 else "failed",
        "executed": True,
        "operation": operation,
        "plan_sha256": digest,
        "device_instance_id": target_id,
        "inf_sha256": expected_inf_digest,
        "return_code": int(completed.returncode),
        "stdout": stdout,
        "stderr": stderr,
        "policy": {
            "tool": "Windows System32 pnputil.exe",
            "shell": False,
            "package_payload_executed": False,
            "firmware_modified": False,
            "rollback_supported": False,
            "windows_driver_policy_is_final_gate": True,
        },
    }
