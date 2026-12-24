#!/usr/bin/env python3
"""Non-destructive DAK installation preflight and reproducible slot plan.

This module decides whether a target host meets a declared install profile. It
does not partition disks, write boot sectors, change firmware, or erase data.
Run it with: python -m DAK.install_plan PROFILE.json HOST.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any

SCHEMA = "DAK.install-profile.v1"
HOST_SCHEMA = "DAK.install-host.v1"
GIB = 1024 ** 3


class InstallPlanError(ValueError):
    """Invalid input contract or unsafe installation request."""


def _canonical(value: Any) -> bytes:
    return (json.dumps(value, ensure_ascii=False, sort_keys=True,
                       separators=(",", ":"), allow_nan=False) + "\n").encode("utf-8")


def _positive_int(value: Any, field: str) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < 1:
        raise InstallPlanError(f"{field} must be a positive integer")
    return value


def validate_profile(profile: Any) -> dict[str, Any]:
    required = {
        "schema", "product", "version", "architectures", "minimum_memory_bytes",
        "minimum_free_bytes", "firmware_modes", "require_secure_boot",
        "require_tpm", "preserve_existing_data", "offline_media_supported",
    }
    if not isinstance(profile, dict) or set(profile) != required:
        raise InstallPlanError(f"profile fields must be exactly {sorted(required)}")
    if profile["schema"] != SCHEMA:
        raise InstallPlanError(f"profile schema must be {SCHEMA}")
    for field in ("product", "version"):
        if not isinstance(profile[field], str) or not profile[field].strip():
            raise InstallPlanError(f"{field} must be non-empty text")
    architectures = profile["architectures"]
    firmware = profile["firmware_modes"]
    if (not isinstance(architectures, list) or not architectures
            or any(item not in {"x86_64", "aarch64", "riscv64"} for item in architectures)):
        raise InstallPlanError("architectures contains an unsupported or empty value")
    if (not isinstance(firmware, list) or not firmware
            or any(item not in {"uefi", "bios"} for item in firmware)):
        raise InstallPlanError("firmware_modes must contain uefi and/or bios")
    _positive_int(profile["minimum_memory_bytes"], "minimum_memory_bytes")
    _positive_int(profile["minimum_free_bytes"], "minimum_free_bytes")
    for field in ("require_secure_boot", "require_tpm", "preserve_existing_data",
                  "offline_media_supported"):
        if not isinstance(profile[field], bool):
            raise InstallPlanError(f"{field} must be boolean")
    return profile


def validate_host(host: Any) -> dict[str, Any]:
    required = {
        "schema", "architecture", "memory_bytes", "free_storage_bytes",
        "firmware_mode", "secure_boot", "tpm_present", "has_existing_data",
        "backup_confirmed", "network_available",
    }
    if not isinstance(host, dict) or set(host) != required:
        raise InstallPlanError(f"host fields must be exactly {sorted(required)}")
    if host["schema"] != HOST_SCHEMA:
        raise InstallPlanError(f"host schema must be {HOST_SCHEMA}")
    if host["architecture"] not in {"x86_64", "aarch64", "riscv64"}:
        raise InstallPlanError("unsupported host architecture")
    if host["firmware_mode"] not in {"uefi", "bios", "unknown"}:
        raise InstallPlanError("firmware_mode must be uefi, bios or unknown")
    for field in ("memory_bytes", "free_storage_bytes"):
        if host[field] is not None:
            _positive_int(host[field], field)
    for field in ("secure_boot", "tpm_present", "has_existing_data",
                  "backup_confirmed", "network_available"):
        if host[field] is not None and not isinstance(host[field], bool):
            raise InstallPlanError(f"{field} must be boolean or null")
    return host


def create_install_plan(profile_data: Any, host_data: Any) -> dict[str, Any]:
    profile = validate_profile(profile_data)
    host = validate_host(host_data)
    checks: list[dict[str, str]] = []

    def check(name: str, result: str, detail: str) -> None:
        checks.append({"name": name, "status": result, "detail": detail})

    check("architecture",
          "pass" if host["architecture"] in profile["architectures"] else "fail",
          f"host={host['architecture']}; supported={','.join(profile['architectures'])}")
    for field, minimum in (("memory_bytes", profile["minimum_memory_bytes"]),
                           ("free_storage_bytes", profile["minimum_free_bytes"])):
        actual = host[field]
        state = "unknown" if actual is None else ("pass" if actual >= minimum else "fail")
        check(field, state, f"actual={actual}; required_at_least={minimum}")
    firmware = host["firmware_mode"]
    firmware_state = "unknown" if firmware == "unknown" else (
        "pass" if firmware in profile["firmware_modes"] else "fail")
    check("firmware_mode", firmware_state,
          f"host={firmware}; supported={','.join(profile['firmware_modes'])}")

    for field, required in (("secure_boot", profile["require_secure_boot"]),
                            ("tpm_present", profile["require_tpm"])):
        actual = host[field]
        state = "pass" if not required else (
            "unknown" if actual is None else ("pass" if actual else "fail"))
        check(field, state, "required" if required else "optional")

    if host["has_existing_data"] is None:
        check("existing_data", "unknown", "target data state was not inspected")
    elif host["has_existing_data"] and profile["preserve_existing_data"]:
        if host["backup_confirmed"] is True:
            check("data_backup", "pass", "existing data is marked for preservation")
        elif host["backup_confirmed"] is False:
            check("data_backup", "fail", "existing data exists but backup was declined")
        else:
            check("data_backup", "unknown", "backup confirmation is required")
    else:
        check("data_backup", "pass", "no preservation backup is required by this profile")

    failures = [item for item in checks if item["status"] == "fail"]
    unknowns = [item for item in checks if item["status"] == "unknown"]
    status = "blocked" if failures else ("incomplete" if unknowns else "ready")
    plan = {
        "schema": "DAK.install-plan.v1",
        "product": profile["product"],
        "version": profile["version"],
        "status": status,
        "checks": checks,
        "install_sequence": [
            "verify-install-media",
            "confirm-target-device",
            "review-partition-plan",
            "prepare-encrypted-target-if-selected",
            "stage-boot-and-root-components",
            "verify-staged-component-hashes",
            "register-first-boot-entry",
            "run-first-boot-health-check",
            "retain-previous-deployment-for-rollback",
        ] if status == "ready" else [],
        "boot_chain": ["UEFI/BIOS", "DAKBoot", "DAKKernel", "DABI64", "Mora"],
        "network_required": not profile["offline_media_supported"],
        "disk_writes_performed": False,
        "firmware_changes_performed": False,
    }
    plan["plan_sha256"] = hashlib.sha256(_canonical(plan)).hexdigest()
    return plan


def _read(path: Path) -> Any:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise InstallPlanError(f"cannot read JSON file {path}: {error}") from error


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path, nargs="?")
    parser.add_argument("host", type=Path, nargs="?")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        profile = {
            "schema": SCHEMA, "product": "DAK", "version": "2027-preview",
            "architectures": ["x86_64"], "minimum_memory_bytes": 4 * GIB,
            "minimum_free_bytes": 32 * GIB, "firmware_modes": ["uefi"],
            "require_secure_boot": False, "require_tpm": False,
            "preserve_existing_data": True, "offline_media_supported": True,
        }
        host = {
            "schema": HOST_SCHEMA, "architecture": "x86_64",
            "memory_bytes": 8 * GIB, "free_storage_bytes": 64 * GIB,
            "firmware_mode": "uefi", "secure_boot": False, "tpm_present": None,
            "has_existing_data": False, "backup_confirmed": None,
            "network_available": False,
        }
        assert create_install_plan(profile, host)["status"] == "ready"
        host["memory_bytes"] = None
        assert create_install_plan(profile, host)["status"] == "incomplete"
        print("DAK installer preflight self-test: PASS")
        return 0
    if not args.profile or not args.host:
        parser.error("profile and host JSON files are required")
    try:
        plan = create_install_plan(_read(args.profile), _read(args.host))
    except InstallPlanError as error:
        print(f"DAK installer: {error}", file=sys.stderr)
        return 2
    print(json.dumps(plan, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
