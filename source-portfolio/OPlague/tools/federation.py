"""Read-only OPlague snapshot and comparison interchange for Reaper."""
from __future__ import annotations

import argparse
import hashlib
import hmac
import json
import math
import os
import secrets
import shutil
import stat
import tempfile
import subprocess
import sys
import secrets
import tempfile
import hmac
from dataclasses import asdict
from datetime import datetime, timezone
from pathlib import Path
from collections.abc import Mapping, Sequence
from typing import Any

from tools.metric_analysis import analyze_device_profiles
from tools.udrv_inspector import PackageError, inspect_package

SNAPSHOT_SCHEMA = "oplage.device-snapshot.v1"
COMPARISON_SCHEMA = "oplage.device-audit.v1"
MAX_DEVICES = 10_000
MAX_JSON_BYTES = 16 * 1024 * 1024


class InventoryError(RuntimeError):
    """Raised when a safe read-only PnP inventory cannot be collected."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _identity_key_path() -> Path:
    """Return the per-user location for the local pseudonymization key."""
    if os.environ.get("LOCALAPPDATA"):
        return Path(os.environ["LOCALAPPDATA"]) / "OPlague" / "identity.key"
    config_root = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    return config_root / "oplague" / "identity.key"


def load_identity_key(path: str | os.PathLike[str] | None = None) -> bytes:
    """Load or securely create a stable 256-bit local device-pseudonymization key."""
    target = Path(path) if path is not None else _identity_key_path()
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.is_symlink():
        raise ValueError("identity key path must not be a symbolic link")
    read_flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        fd = os.open(target, read_flags)
    except FileNotFoundError:
        key = secrets.token_bytes(32)
        create_flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0)
        try:
            fd = os.open(target, create_flags, 0o600)
        except FileExistsError:
            fd = os.open(target, read_flags)
        else:
            try:
                written = os.write(fd, key)
                if written != len(key):
                    raise OSError("short write while creating identity key")
                os.fsync(fd)
            except BaseException:
                os.close(fd)
                try:
                    target.unlink()
                except OSError:
                    pass
                raise
            os.close(fd)
            return key
    try:
        info = os.fstat(fd)
        if not stat.S_ISREG(info.st_mode):
            raise ValueError("identity key must be a regular file")
        if info.st_size != 32:
            raise ValueError("identity key must contain exactly 32 bytes")
        key = os.read(fd, 33)
        if len(key) != 32:
            raise ValueError("identity key must contain exactly 32 bytes")
        return key
    finally:
        os.close(fd)


def _read_json(path: str | os.PathLike[str]) -> Any:
    source = Path(path)
    if source.is_symlink() or not source.is_file():
        raise ValueError("JSON input must be a regular, non-symlink file")
    if source.stat().st_size > MAX_JSON_BYTES:
        raise ValueError(f"JSON file exceeds {MAX_JSON_BYTES} bytes")
    raw = source.read_bytes()
    if len(raw) > MAX_JSON_BYTES:
        raise ValueError(f"JSON file exceeds {MAX_JSON_BYTES} bytes")
    try:
        return json.loads(raw.decode("utf-8"), object_pairs_hook=_unique_object,
                          parse_constant=lambda value: (_ for _ in ()).throw(ValueError(f"non-finite JSON number: {value}")))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ValueError(f"invalid UTF-8 JSON: {error}") from error


def _identity_key_path() -> Path:
    """Resolve the per-user persistent key location without using the repository."""
    base = (
        os.environ.get("LOCALAPPDATA")
        or os.environ.get("APPDATA")
        or os.environ.get("XDG_STATE_HOME")
    )
    if base:
        return Path(base).expanduser() / "OPlague" / "identity.key"
    return Path.home() / ".local" / "state" / "oplague" / "identity.key"


def load_identity_key(path: str | os.PathLike[str] | None = None) -> bytes:
    """Load or securely create the stable 256-bit local HMAC identity key.

    The key never leaves the local machine through this function. It is kept
    outside the repository, created with owner-only POSIX permissions, and
    read without following a symbolic link.
    """
    target = Path(path).expanduser() if path is not None else _identity_key_path()
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.is_symlink():
        raise ValueError("identity key path must not be a symbolic link")

    flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0)
    try:
        descriptor = os.open(target, flags, 0o600)
    except FileExistsError:
        descriptor = None

    if descriptor is not None:
        key = secrets.token_bytes(32)
        try:
            with os.fdopen(descriptor, "wb") as stream:
                stream.write(key)
                stream.flush()
                os.fsync(stream.fileno())
        except Exception:
            try:
                target.unlink(missing_ok=True)
            except OSError:
                pass
            raise
        if os.name != "nt":
            os.chmod(target, 0o600)
        return key

    if target.is_symlink():
        raise ValueError("identity key path must not be a symbolic link")
    read_flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        read_descriptor = os.open(target, read_flags)
    except OSError as error:
        raise ValueError(f"cannot safely open identity key: {error}") from error
    try:
        metadata = os.fstat(read_descriptor)
        if not stat.S_ISREG(metadata.st_mode):
            raise ValueError("identity key must be a regular file")
        if metadata.st_size != 32:
            raise ValueError("identity key must contain exactly 32 bytes")
        if os.name != "nt" and stat.S_IMODE(metadata.st_mode) & 0o077:
            os.chmod(target, 0o600)
            metadata = os.fstat(read_descriptor)
            if stat.S_IMODE(metadata.st_mode) & 0o077:
                raise ValueError("identity key permissions must be owner-only")
        key = os.read(read_descriptor, 33)
        if len(key) != 32 or os.read(read_descriptor, 1):
            raise ValueError("identity key must contain exactly 32 bytes")
        return key
    finally:
        os.close(read_descriptor)


def capture_pnp_devices(*, timeout_seconds: int = 30) -> list[dict[str, Any]]:
    """Run a fixed, non-mutating Get-PnpDevice query on Windows."""
    if os.name != "nt":
        raise InventoryError("PnP inventory is available only on Windows")
    executable = shutil.which("pwsh") or shutil.which("powershell")
    if not executable:
        raise InventoryError("PowerShell was not found; no device scan was run")
    # Static command: no caller-supplied text is interpolated into PowerShell.
    command = (
        "$ErrorActionPreference = 'Stop'; "
        "Import-Module PnpDevice -ErrorAction Stop; "
        "$rows = @(Get-PnpDevice -PresentOnly | "
        "Select-Object Status, Class, FriendlyName, InstanceId, Problem); "
        "ConvertTo-Json -InputObject $rows -Depth 3 -Compress"
    )
    kwargs: dict[str, Any] = {
        "capture_output": True, "text": True, "encoding": "utf-8",
        "errors": "replace", "timeout": timeout_seconds, "check": False,
    }
    if hasattr(subprocess, "CREATE_NO_WINDOW"):
        kwargs["creationflags"] = subprocess.CREATE_NO_WINDOW
    try:
        completed = subprocess.run(
            [executable, "-NoLogo", "-NoProfile", "-NonInteractive", "-Command", command],
            **kwargs,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise InventoryError(f"PowerShell PnP query could not complete: {error}") from error
    if completed.returncode != 0:
        detail = completed.stderr.strip()[:1000] or "PowerShell returned a failure code"
        raise InventoryError(f"read-only PnP query failed: {detail}")
    if len(completed.stdout.encode("utf-8")) > MAX_JSON_BYTES:
        raise InventoryError("PnP response exceeds the 16 MiB safety limit")
    try:
        records = json.loads(completed.stdout or "[]")
    except json.JSONDecodeError as error:
        raise InventoryError(f"PowerShell returned invalid JSON: {error}") from error
    if isinstance(records, dict):
        records = [records]
    if not isinstance(records, list) or len(records) > MAX_DEVICES:
        raise InventoryError(f"PnP response must contain at most {MAX_DEVICES} devices")
    if any(not isinstance(item, dict) for item in records):
        raise InventoryError("PnP response contains a non-object device record")
    return records


def _safe_text(value: Any, limit: int = 256) -> str:
    if value is None:
        return ""
    return str(value).strip()[:limit]


def _problem_code(value: Any) -> tuple[int | None, bool]:
    if value is None or value == "":
        return None, False
    if isinstance(value, bool):
        return None, value
    if isinstance(value, int):
        return value, value != 0
    if isinstance(value, str):
        text = value.strip()
        if text.isdecimal():
            number = int(text)
            return number, number != 0
        return None, True
    return None, True


def load_identity_key(path: str | os.PathLike[str]) -> bytes:
    """Read an existing 32-byte local identity key without following symlinks.

    Key creation and rotation remain explicit operator actions. The loader never
    silently generates a new key, which would break cross-snapshot identity.
    """
    source = Path(path)
    if source.is_symlink():
        raise ValueError("identity key must not be a symbolic link")

    flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        descriptor = os.open(source, flags)
    except OSError as error:
        raise ValueError(f"cannot open identity key: {error}") from error

    try:
        metadata = os.fstat(descriptor)
        if not stat.S_ISREG(metadata.st_mode):
            raise ValueError("identity key must be a regular file")
        if metadata.st_size != 32:
            raise ValueError("identity key must contain exactly 32 bytes")
        with os.fdopen(descriptor, "rb", closefd=False) as stream:
            key = stream.read(33)
        if len(key) != 32:
            raise ValueError("identity key must contain exactly 32 bytes")
        return key
    finally:
        os.close(descriptor)


def _normalize_devices(
    devices: Sequence[Mapping[str, Any]],
    identity_key: bytes | None = None,
) -> list[dict[str, Any]]:
    if not isinstance(devices, (list, tuple)) or len(devices) > MAX_DEVICES:
        raise ValueError(f"devices must be a list of at most {MAX_DEVICES} records")
    normalized: list[dict[str, Any]] = []
    seen_ids: set[str] = set()
    for index, raw in enumerate(devices):
        if not isinstance(raw, Mapping):
            raise TypeError(f"devices[{index}] must be an object")
        instance_id = _safe_text(raw.get("InstanceId", raw.get("instance_id")), 2048)
        if instance_id:
            identity_bytes = instance_id.encode("utf-8")
            fingerprint = (
                hmac.new(identity_key, identity_bytes, hashlib.sha256).hexdigest()
                if identity_key is not None
                else hashlib.sha256(identity_bytes).hexdigest()
            )
        else:
            fingerprint = ""
        if fingerprint and fingerprint in seen_ids:
            raise ValueError(f"duplicate PnP identity at devices[{index}]")
        if fingerprint:
            seen_ids.add(fingerprint)
        status = _safe_text(raw.get("Status", raw.get("status")), 64) or "Unknown"
        device_class = _safe_text(raw.get("Class", raw.get("class")), 128)
        friendly_name = _safe_text(raw.get("FriendlyName", raw.get("friendly_name")), 256)
        code, problem_reported = _problem_code(raw.get("Problem", raw.get("problem")))
        normalized.append({
            "identity_sha256": fingerprint, "friendly_name": friendly_name,
            "class": device_class, "status": status, "problem_code": code,
            "problem_reported": problem_reported,
        })
    return normalized


def build_device_snapshot(
    devices: Sequence[Mapping[str, Any]], *, packages: Sequence[Mapping[str, Any]] = (),
    captured_utc: str | None = None, provider: str = "windows-pnp",
    identity_key: bytes | None = None,
) -> dict[str, Any]:
    """Build a normalized, deterministic snapshot from an already-read inventory.

    Supplying a stable secret key changes device fingerprints to HMAC-SHA256,
    preventing cross-installation correlation from public, unkeyed device hashes.
    The key is never copied into the snapshot or its digest.
    """
    if identity_key is not None:
        if not isinstance(identity_key, bytes):
            raise TypeError("identity_key must be bytes")
        if not 32 <= len(identity_key) <= 4096:
            raise ValueError("identity_key must contain at least 32 bytes")
    normalized = _normalize_devices(devices, identity_key)
    if not isinstance(packages, (list, tuple)) or len(packages) > 256:
        raise ValueError("packages must contain at most 256 object records")
    if any(not isinstance(item, Mapping) for item in packages):
        raise TypeError("package records must be objects")
    total = len(normalized)
    ok_count = sum(item["status"].casefold() == "ok" and not item["problem_reported"] for item in normalized)
    problem_count = sum(item["problem_reported"] for item in normalized)
    class_count = sum(bool(item["class"]) for item in normalized)
    identity_count = sum(bool(item["identity_sha256"]) for item in normalized)
    package_count = len(packages)
    valid_packages = sum(item.get("valid") is True for item in packages)
    denominator = float(total) if total else 1.0
    package_denominator = float(package_count) if package_count else 1.0
    snapshot: dict[str, Any] = {
        "schema": SNAPSHOT_SCHEMA,
        "captured_utc": captured_utc or datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z"),
        "source": {"provider": provider, "mode": "read_only"},
        "summary": {
            "total_devices": total, "ok_devices": ok_count,
            "problem_devices": problem_count, "other_status_devices": total - ok_count - problem_count,
            "devices_with_class": class_count, "devices_with_identity": identity_count,
            "audited_packages": package_count, "valid_packages": valid_packages,
        },
        "metrics": {
            "device_ok_ratio": ok_count / denominator if total else 0.0,
            "device_problem_free_ratio": (total - problem_count) / denominator if total else 0.0,
            "device_class_coverage_ratio": class_count / denominator if total else 0.0,
            "device_identity_coverage_ratio": identity_count / denominator if total else 0.0,
            "package_integrity_ratio": valid_packages / package_denominator if package_count else 0.0,
            "package_audit_coverage_ratio": 1.0 if package_count else 0.0,
        },
        "devices": normalized, "packages": [dict(item) for item in packages],
    }
    canonical = json.dumps(snapshot, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf-8")
    snapshot["snapshot_sha256"] = hashlib.sha256(canonical).hexdigest()
    return snapshot


def _validate_snapshot_fingerprint(snapshot: Mapping[str, Any], label: str) -> None:
    supplied = snapshot.get("snapshot_sha256")
    if not isinstance(supplied, str) or len(supplied) != 64:
        raise ValueError(f"{label} fingerprint is missing or malformed")
    try:
        int(supplied, 16)
    except ValueError as error:
        raise ValueError(f"{label} fingerprint is not hexadecimal") from error

    canonical_snapshot = dict(snapshot)
    canonical_snapshot.pop("snapshot_sha256", None)
    canonical = json.dumps(
        canonical_snapshot,
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
        allow_nan=False,
    ).encode("utf-8")
    expected = hashlib.sha256(canonical).hexdigest()
    if not hmac.compare_digest(supplied.casefold(), expected):
        raise ValueError(f"{label} fingerprint does not match the snapshot content")

    devices = snapshot.get("devices")
    packages = snapshot.get("packages")
    summary = snapshot.get("summary")
    if not isinstance(devices, list) or not isinstance(packages, list) or not isinstance(summary, Mapping):
        raise ValueError(f"{label} summary or fingerprint input is malformed")
    total = len(devices)
    ok_count = sum(
        isinstance(item, Mapping)
        and str(item.get("status", "")).casefold() == "ok"
        and not item.get("problem_reported", False)
        for item in devices
    )
    problem_count = sum(
        isinstance(item, Mapping) and item.get("problem_reported") is True
        for item in devices
    )
    class_count = sum(isinstance(item, Mapping) and bool(item.get("class")) for item in devices)
    identity_count = sum(
        isinstance(item, Mapping) and bool(item.get("identity_sha256")) for item in devices
    )
    valid_packages = sum(
        isinstance(item, Mapping) and item.get("valid") is True for item in packages
    )
    expected_summary = {
        "total_devices": total,
        "ok_devices": ok_count,
        "problem_devices": problem_count,
        "other_status_devices": total - ok_count - problem_count,
        "devices_with_class": class_count,
        "devices_with_identity": identity_count,
        "audited_packages": len(packages),
        "valid_packages": valid_packages,
    }
    if any(summary.get(key) != value for key, value in expected_summary.items()):
        raise ValueError(f"{label} summary does not match its source records")

    denominator = float(total) if total else 1.0
    package_denominator = float(len(packages)) if packages else 1.0
    expected_metrics = {
        "device_ok_ratio": ok_count / denominator if total else 0.0,
        "device_problem_free_ratio": (total - problem_count) / denominator if total else 0.0,
        "device_class_coverage_ratio": class_count / denominator if total else 0.0,
        "device_identity_coverage_ratio": identity_count / denominator if total else 0.0,
        "package_integrity_ratio": valid_packages / package_denominator if packages else 0.0,
        "package_audit_coverage_ratio": 1.0 if packages else 0.0,
    }
    metrics = snapshot.get("metrics")
    if not isinstance(metrics, Mapping):
        raise ValueError(f"{label}.metrics must be an object")
    for key, expected_value in expected_metrics.items():
        value = metrics.get(key)
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise ValueError(f"{label}.metrics.{key} is malformed")
        if not math.isclose(float(value), expected_value, rel_tol=1e-12, abs_tol=1e-12):
            raise ValueError(f"{label}.summary and metrics are inconsistent")


def _validated_metrics(snapshot: Any, label: str) -> Mapping[str, Any]:
    if not isinstance(snapshot, Mapping) or snapshot.get("schema") != SNAPSHOT_SCHEMA:
        raise ValueError(f"{label} must use schema {SNAPSHOT_SCHEMA}")
    supplied_digest = snapshot.get("snapshot_sha256")
    if not isinstance(supplied_digest, str) or len(supplied_digest) != 64:
        raise ValueError(f"{label} snapshot fingerprint is missing or malformed")
    if any(character not in "0123456789abcdef" for character in supplied_digest):
        raise ValueError(f"{label} snapshot fingerprint is not lowercase SHA-256")
    canonical = json.dumps(
        {key: value for key, value in snapshot.items() if key != "snapshot_sha256"},
        ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False,
    ).encode("utf-8")
    actual_digest = hashlib.sha256(canonical).hexdigest()
    if not hmac.compare_digest(supplied_digest, actual_digest):
        raise ValueError(f"{label} snapshot fingerprint does not match its content")
    metrics = snapshot.get("metrics")
    if not isinstance(metrics, Mapping) or not 1 <= len(metrics) <= 128:
        raise ValueError(f"{label}.metrics must contain 1..128 normalized metrics")
    for name, value in metrics.items():
        if not isinstance(name, str) or not name.strip() or len(name) > 128:
            raise ValueError(f"{label}.metrics contains an invalid name")
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise TypeError(f"{label}.metrics.{name} must be a real number")
        if not math.isfinite(float(value)) or not 0.0 <= float(value) <= 1.0:
            raise ValueError(f"{label}.metrics.{name} must be finite and within [0, 1]")
    _validate_snapshot_fingerprint(snapshot, label)
    return metrics


def _validated_snapshot(snapshot: Any, label: str) -> Mapping[str, Any]:
    """Validate one normalized snapshot and its canonical SHA-256 fingerprint."""
    _validated_metrics(snapshot, label)
    supplied = snapshot.get("snapshot_sha256")
    if not isinstance(supplied, str) or len(supplied) != 64:
        raise ValueError(f"{label} fingerprint is missing or invalid")
    canonical_value = dict(snapshot)
    canonical_value.pop("snapshot_sha256", None)
    canonical = json.dumps(
        canonical_value, ensure_ascii=False, sort_keys=True,
        separators=(",", ":"), allow_nan=False,
    ).encode("utf-8")
    actual = hashlib.sha256(canonical).hexdigest()
    if not hmac.compare_digest(actual, supplied):
        raise ValueError(f"{label} fingerprint does not match its contents")
    return snapshot


def compare_device_snapshots(
    reference: Any, candidate: Any, pytyliki_library: str | None = None
) -> dict[str, Any]:
    """Compare snapshots and optionally cross-check distance through Pytyliki ABI v1."""
    # Report incompatible dimensions before validating a candidate fingerprint.
    if isinstance(reference, Mapping) and isinstance(candidate, Mapping):
        left = reference.get("metrics")
        right = candidate.get("metrics")
        if isinstance(left, Mapping) and isinstance(right, Mapping) and set(left) != set(right):
            raise ValueError("snapshot metric dimensions differ")
    reference_metrics = _validated_metrics(reference, "reference")
    candidate_metrics = _validated_metrics(candidate, "candidate")
    comparison = analyze_device_profiles(reference_metrics, candidate_metrics)
    result = {
        "schema": COMPARISON_SCHEMA, "mode": "read_only",
        "reference_snapshot_sha256": reference.get("snapshot_sha256"),
        "candidate_snapshot_sha256": candidate.get("snapshot_sha256"),
        "comparison": comparison,
    }
    if pytyliki_library is not None:
        from tools.pytyliki_ffi import euclidean_distance

        names = sorted(reference_metrics)
        native_distance = euclidean_distance(
            [reference_metrics[name] for name in names],
            [candidate_metrics[name] for name in names],
            pytyliki_library,
        )
        python_distance = float(comparison["euclidean_distance"])
        result["native_cross_check"] = {
            "backend": "pytyliki-c-abi-v1",
            "library": str(Path(pytyliki_library).expanduser().resolve()),
            "euclidean_distance": native_distance,
            "python_euclidean_distance": python_distance,
            "absolute_error": abs(native_distance - python_distance),
            "within_tolerance": math.isclose(native_distance, python_distance, rel_tol=1e-10, abs_tol=1e-12),
        }
    return result


def _package_archive_digest(
    source: Path,
) -> tuple[str, tuple[int, int, int, int]] | None:
    """Hash a regular package archive without following symlinks or reading it all at once."""
    if source.is_symlink():
        raise ValueError("package archive cannot be a symbolic link")
    if source.is_dir():
        return None

    flags = os.O_RDONLY | getattr(os, "O_BINARY", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        descriptor = os.open(source, flags)
    except OSError as error:
        raise ValueError(f"cannot open package archive {source.name}: {error}") from error

    try:
        before = os.fstat(descriptor)
        if not stat.S_ISREG(before.st_mode):
            raise ValueError("package archive must be a regular file")
        if before.st_size <= 0 or before.st_size > 2 * 1024 * 1024 * 1024:
            raise ValueError("package archive size is outside the supported range")

        digest = hashlib.sha256()
        total = 0
        with os.fdopen(descriptor, "rb", closefd=False) as stream:
            while chunk := stream.read(1024 * 1024):
                total += len(chunk)
                if total > 2 * 1024 * 1024 * 1024:
                    raise ValueError("package archive exceeds the 2 GiB limit")
                digest.update(chunk)

        after = os.fstat(descriptor)
        before_state = (
            before.st_dev, before.st_ino, before.st_size,
            before.st_mtime_ns,
        )
        after_state = (
            after.st_dev, after.st_ino, after.st_size,
            after.st_mtime_ns,
        )
        if before_state != after_state or total != before.st_size:
            raise ValueError("package archive changed while it was being inspected")
        return digest.hexdigest(), after_state
    finally:
        os.close(descriptor)


def _package_reports(paths: Sequence[str]) -> list[dict[str, Any]]:
    reports: list[dict[str, Any]] = []
    for package_path in paths:
        source = Path(package_path)
        try:
            report = inspect_package(source)
        except (PackageError, OSError, ValueError):
            reports.append({"file_name": source.name, "format": "UDRV", "valid": False})
        else:
            digest_state = _package_archive_digest(source)
            package_sha256 = None
            if digest_state is not None:
                package_sha256, _file_state = digest_state
                # Revalidate both package structure and byte identity after hashing.
                # Windows and POSIX expose different inode/ctime semantics, so
                # compare content digests rather than platform-specific stat tuples.
                if inspect_package(source) != report or source.is_symlink():
                    raise ValueError("package changed between validation and hashing")
                current = source.stat()
                current_state = (
                    current.st_dev, current.st_ino, current.st_size,
                    current.st_mtime_ns,
                )
                if current_state != file_state:
                    raise ValueError("package archive changed after hashing")
            reports.append({
                "file_name": report.source,
                "format": "UDRV",
                "valid": True,
                **asdict(report),
                "package_sha256": package_sha256,
            })
    return reports


def export_device_snapshot(
    snapshot: Mapping[str, Any], output: str | os.PathLike[str]
) -> Path:
    """Validate and atomically export one immutable device snapshot as JSON."""
    _validated_metrics(snapshot, "snapshot")
    destination = Path(output)
    if destination.is_symlink():
        raise ValueError("snapshot output must not be a symbolic link")
    if not destination.parent.is_dir():
        raise ValueError(f"snapshot output directory does not exist: {destination.parent}")
    rendered = json.dumps(
        snapshot, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False
    ) + "\n"
    temporary: Path | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            newline="\n",
            prefix=f".{destination.name}.",
            suffix=".tmp",
            dir=destination.parent,
            delete=False,
        ) as stream:
            temporary = Path(stream.name)
            stream.write(rendered)
            stream.flush()
            os.fsync(stream.fileno())
        if destination.is_symlink():
            raise ValueError("snapshot output became a symbolic link")
        os.replace(temporary, destination)
        temporary = None
    finally:
        if temporary is not None:
            try:
                temporary.unlink()
            except OSError:
                pass
    return destination


def _emit(value: Any, output: str | None) -> None:
    text = json.dumps(value, ensure_ascii=False, indent=2, allow_nan=False) + "\n"
    if output:
        destination = Path(output)
        if not destination.parent.exists():
            raise ValueError(f"output directory does not exist: {destination.parent}")
        destination.write_text(text, encoding="utf-8", newline="\n")
    sys.stdout.write(text)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="OPlague federated, read-only device snapshot and metric comparison")
    commands = parser.add_subparsers(dest="command", required=True)
    snapshot = commands.add_parser("snapshot", help="capture current Windows PnP state and optional UDRV checks")
    snapshot.add_argument("--output", help="also write the JSON snapshot to this path")
    snapshot.add_argument("--package", action="append", default=[], help="UDRV directory or ZIP to inspect (repeatable)")
    compare = commands.add_parser("compare", help="compare two saved oplage.device-snapshot.v1 files")
    compare.add_argument("--reference", required=True)
    compare.add_argument("--candidate", required=True)
    compare.add_argument("--output", help="also write the JSON comparison to this path")
    compare.add_argument("--pytyliki-library", help="explicit absolute path to a trusted Pytyliki ABI v1 shared library")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "snapshot":
            result = build_device_snapshot(
                capture_pnp_devices(),
                packages=_package_reports(args.package),
                identity_key=load_identity_key(),
            )
        else:
            result = compare_device_snapshots(
                _read_json(args.reference), _read_json(args.candidate),
                pytyliki_library=args.pytyliki_library,
            )
        _emit(result, args.output)
    except (InventoryError, OSError, ValueError, TypeError, PackageError) as error:
        print(f"OPlague federation: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
