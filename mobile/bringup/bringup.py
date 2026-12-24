#!/usr/bin/env python3
"""DAK ANTHEM mobile bundle verifier and non-writing bring-up planner.

This module intentionally has no device-flashing implementation and does not
invoke adb, fastboot, recovery tools, partition tools, or arbitrary commands.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

MAX_JSON_BYTES = 1_048_576
CHUNK_SIZE = 1024 * 1024
PROFILE_ID_RE = re.compile(r"^[a-z0-9][a-z0-9._-]{1,63}$")
BUILD_ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,79}$")
PARTITION_RE = re.compile(r"^[a-zA-Z0-9_.-]{1,64}$")
SHA256_RE = re.compile(r"^[0-9a-f]{64}$")

DEVICE_KEYS = (
    "vendor",
    "model",
    "codename",
    "board_revision",
    "soc_vendor",
    "soc_model",
    "soc_revision",
)

# Device-unique data and security state are never eligible for this pipeline.
PROTECTED_PARTITIONS = {
    "persist", "efs", "modem", "modemst1", "modemst2", "fsg", "fsc",
    "frp", "userdata", "metadata", "keymaster", "keystore", "devinfo",
    "protect1", "protect2", "nvram", "nvdata", "sec", "ssd",
}


class BringupError(ValueError):
    """A deterministic, user-actionable validation failure."""


def _reject_constant(value: str) -> None:
    raise BringupError(f"json_non_finite_number:{value}")


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise BringupError(f"json_duplicate_key:{key}")
        result[key] = value
    return result


def load_json_object(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise BringupError(f"file_unreadable:{path}") from exc
    if len(raw) > MAX_JSON_BYTES:
        raise BringupError(f"json_too_large:{path}")
    try:
        value = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except UnicodeDecodeError as exc:
        raise BringupError(f"json_not_utf8:{path}") from exc
    except json.JSONDecodeError as exc:
        raise BringupError(f"json_malformed:{path}:{exc.lineno}:{exc.colno}") from exc
    if not isinstance(value, dict):
        raise BringupError(f"json_root_must_be_object:{path}")
    return value


def _expect_keys(
    value: dict[str, Any],
    required: set[str],
    optional: set[str] | None = None,
    label: str = "object",
) -> None:
    optional = optional or set()
    missing = required - value.keys()
    unknown = value.keys() - required - optional
    if missing:
        raise BringupError(f"{label}_missing_keys:{','.join(sorted(missing))}")
    if unknown:
        raise BringupError(f"{label}_unknown_keys:{','.join(sorted(unknown))}")


def _text(value: Any, label: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise BringupError(f"{label}_must_be_nonempty_text")
    if value.strip() != value:
        raise BringupError(f"{label}_must_not_have_outer_whitespace")
    return value


def _integer(value: Any, label: str, minimum: int = 0) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < minimum:
        raise BringupError(f"{label}_must_be_integer_gte_{minimum}")
    return value


def _validate_device_identity(device: Any, label: str) -> dict[str, str]:
    if not isinstance(device, dict):
        raise BringupError(f"{label}_must_be_object")
    _expect_keys(device, set(DEVICE_KEYS), label=label)
    normalized: dict[str, str] = {}
    for key in DEVICE_KEYS:
        value = _text(device[key], f"{label}.{key}")
        if value.lower() in {"*", "any", "unknown", "generic", "all"}:
            raise BringupError(f"{label}.{key}_must_be_exact_not_wildcard")
        normalized[key] = value
    return normalized


def validate_profile(profile: Any) -> dict[str, Any]:
    if not isinstance(profile, dict):
        raise BringupError("profile_must_be_object")
    _expect_keys(
        profile,
        {"id", "status", "device", "boot", "partitions", "manifest_public_key_sha256"},
        label="profile",
    )
    profile_id = _text(profile["id"], "profile.id")
    if not PROFILE_ID_RE.fullmatch(profile_id):
        raise BringupError("profile_id_invalid")
    status = _text(profile["status"], "profile.status")
    if status not in {"supported", "test-only"}:
        raise BringupError("profile_status_must_be_supported_or_test_only")
    key_fingerprint = profile["manifest_public_key_sha256"]
    if status == "supported":
        if not isinstance(key_fingerprint, str) or not SHA256_RE.fullmatch(key_fingerprint):
            raise BringupError("supported_profile_requires_pinned_manifest_public_key_sha256")
    elif key_fingerprint is not None and (
        not isinstance(key_fingerprint, str) or not SHA256_RE.fullmatch(key_fingerprint)
    ):
        raise BringupError("profile_manifest_public_key_fingerprint_invalid")

    device = _validate_device_identity(profile["device"], "profile.device")
    boot = profile["boot"]
    if not isinstance(boot, dict):
        raise BringupError("profile.boot_must_be_object")
    _expect_keys(
        boot,
        {"requires_unlocked", "min_battery_percent", "recovery_required", "rollback_floor"},
        label="profile.boot",
    )
    if not isinstance(boot["requires_unlocked"], bool):
        raise BringupError("profile.boot.requires_unlocked_must_be_boolean")
    if not isinstance(boot["recovery_required"], bool):
        raise BringupError("profile.boot.recovery_required_must_be_boolean")
    min_battery = _integer(boot["min_battery_percent"], "profile.min_battery_percent")
    if min_battery > 100:
        raise BringupError("profile.min_battery_percent_must_be_at_most_100")
    rollback_floor = _integer(boot["rollback_floor"], "profile.rollback_floor")

    partitions = profile["partitions"]
    if not isinstance(partitions, dict) or not partitions:
        raise BringupError("profile.partitions_must_be_nonempty_object")
    clean_partitions: dict[str, dict[str, int]] = {}
    for name, spec in partitions.items():
        if not isinstance(name, str) or not PARTITION_RE.fullmatch(name):
            raise BringupError("profile_partition_name_invalid")
        if name.lower() in PROTECTED_PARTITIONS:
            raise BringupError(f"protected_partition_forbidden:{name}")
        if not isinstance(spec, dict):
            raise BringupError(f"profile_partition_spec_must_be_object:{name}")
        _expect_keys(spec, {"capacity_bytes"}, label=f"partition.{name}")
        capacity = _integer(spec["capacity_bytes"], f"partition.{name}.capacity_bytes", 1)
        clean_partitions[name] = {"capacity_bytes": capacity}

    return {
        "id": profile_id,
        "status": status,
        "manifest_public_key_sha256": key_fingerprint,
        "device": device,
        "boot": {
            "requires_unlocked": boot["requires_unlocked"],
            "min_battery_percent": min_battery,
            "recovery_required": boot["recovery_required"],
            "rollback_floor": rollback_floor,
        },
        "partitions": clean_partitions,
    }


def load_profile(profiles_path: Path, profile_id: str, allow_test_profile: bool = False) -> dict[str, Any]:
    registry = load_json_object(profiles_path)
    _expect_keys(registry, {"schema_version", "profiles"}, label="profile_registry")
    if registry["schema_version"] != "1.0":
        raise BringupError("profile_registry_schema_version_unsupported")
    entries = registry["profiles"]
    if not isinstance(entries, list):
        raise BringupError("profile_registry_profiles_must_be_array")

    found: dict[str, Any] | None = None
    seen: set[str] = set()
    for raw_profile in entries:
        profile = validate_profile(raw_profile)
        if profile["id"] in seen:
            raise BringupError(f"profile_id_duplicate:{profile['id']}")
        seen.add(profile["id"])
        if profile["id"] == profile_id:
            found = profile

    if found is None:
        raise BringupError(f"device_profile_not_allowlisted:{profile_id}")
    if found["status"] == "test-only" and not allow_test_profile:
        raise BringupError("test_only_profile_requires_explicit_test_flag")
    return found


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as handle:
            while chunk := handle.read(CHUNK_SIZE):
                digest.update(chunk)
    except OSError as exc:
        raise BringupError(f"image_unreadable:{path.name}") from exc
    return digest.hexdigest()


def _resolve_bundle_image(root: Path, relative_name: str) -> Path:
    _text(relative_name, "image.file")
    if "\\" in relative_name:
        raise BringupError("image_path_must_use_posix_separators")
    relative = PurePosixPath(relative_name)
    if relative.is_absolute() or not relative.parts or any(part in {"", ".", ".."} for part in relative.parts):
        raise BringupError("image_path_must_be_safe_relative_path")

    candidate = root
    for part in relative.parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise BringupError("image_path_symlink_forbidden")
    try:
        resolved = candidate.resolve(strict=True)
    except OSError as exc:
        raise BringupError(f"image_missing:{relative_name}") from exc
    if not resolved.is_relative_to(root):
        raise BringupError("image_path_escapes_bundle_root")
    if not resolved.is_file():
        raise BringupError("image_must_be_regular_file")
    return resolved


def verify_manifest_signature(
    manifest_path: Path,
    profile: dict[str, Any],
    public_key_path: Path | None,
    signature_path: Path | None,
) -> bool:
    """Verify an Ed25519 detached signature using a profile-pinned PEM public key."""
    if public_key_path is None and signature_path is None and profile["status"] == "test-only":
        return False
    if public_key_path is None or signature_path is None:
        raise BringupError("manifest_signature_and_public_key_required")
    fingerprint = profile["manifest_public_key_sha256"]
    if not isinstance(fingerprint, str) or not SHA256_RE.fullmatch(fingerprint):
        raise BringupError("profile_has_no_pinned_manifest_public_key")

    if public_key_path.is_symlink() or signature_path.is_symlink():
        raise BringupError("manifest_signature_input_symlink_forbidden")
    try:
        public_key = public_key_path.resolve(strict=True)
        signature = signature_path.resolve(strict=True)
    except OSError as exc:
        raise BringupError("manifest_signature_input_missing") from exc
    if not public_key.is_file() or not signature.is_file():
        raise BringupError("manifest_signature_inputs_must_be_regular_files")
    if _sha256_file(public_key) != fingerprint:
        raise BringupError("manifest_public_key_fingerprint_mismatch")

    openssl = shutil.which("openssl")
    if openssl is None:
        raise BringupError("openssl_required_for_signed_production_manifest")
    try:
        result = subprocess.run(
            [
                openssl, "pkeyutl", "-verify", "-pubin",
                "-inkey", str(public_key), "-rawin",
                "-in", str(manifest_path), "-sigfile", str(signature),
            ],
            capture_output=True,
            text=True,
            timeout=15,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise BringupError("manifest_signature_verification_timeout") from exc
    except OSError as exc:
        raise BringupError("manifest_signature_verification_unavailable") from exc
    if result.returncode != 0:
        raise BringupError("manifest_signature_invalid")
    return True


def validate_bundle(
    manifest_path: Path,
    profile: dict[str, Any],
    public_key_path: Path | None = None,
    signature_path: Path | None = None,
) -> dict[str, Any]:
    try:
        manifest_real = manifest_path.resolve(strict=True)
    except OSError as exc:
        raise BringupError("manifest_missing") from exc
    signature_verified = verify_manifest_signature(
        manifest_real, profile, public_key_path, signature_path
    )
    manifest = load_json_object(manifest_real)
    _expect_keys(
        manifest,
        {"schema_version", "product", "build_id", "target_profile_id", "rollback_index", "images"},
        label="manifest",
    )
    if manifest["schema_version"] != "1.0":
        raise BringupError("manifest_schema_version_unsupported")
    if manifest["product"] != "DAK ANTHEM":
        raise BringupError("manifest_product_mismatch")
    build_id = _text(manifest["build_id"], "manifest.build_id")
    if not BUILD_ID_RE.fullmatch(build_id):
        raise BringupError("manifest_build_id_invalid")
    if manifest["target_profile_id"] != profile["id"]:
        raise BringupError("manifest_target_profile_mismatch")
    rollback_index = _integer(manifest["rollback_index"], "manifest.rollback_index")

    if rollback_index < profile["boot"]["rollback_floor"]:
        raise BringupError("manifest_rollback_index_below_profile_floor")

    images = manifest["images"]
    if not isinstance(images, list) or not images:
        raise BringupError("manifest_images_must_be_nonempty_array")

    root = manifest_real.parent.resolve(strict=True)
    seen_partitions: set[str] = set()
    seen_orders: set[int] = set()
    verified: list[dict[str, Any]] = []

    for index, item in enumerate(images):
        if not isinstance(item, dict):
            raise BringupError(f"manifest_image_{index}_must_be_object")
        _expect_keys(
            item,
            {"partition", "file", "size_bytes", "sha256", "order"},
            label=f"manifest_image_{index}",
        )
        partition = _text(item["partition"], f"image_{index}.partition")
        if not PARTITION_RE.fullmatch(partition):
            raise BringupError("manifest_partition_name_invalid")
        if partition.lower() in PROTECTED_PARTITIONS:
            raise BringupError(f"protected_partition_forbidden:{partition}")
        if partition in seen_partitions:
            raise BringupError(f"manifest_partition_duplicate:{partition}")
        seen_partitions.add(partition)
        if partition not in profile["partitions"]:
            raise BringupError(f"partition_not_in_device_profile:{partition}")

        order = _integer(item["order"], f"image_{index}.order")
        if order in seen_orders:
            raise BringupError("manifest_flash_order_duplicate")
        seen_orders.add(order)

        expected_size = _integer(item["size_bytes"], f"image_{index}.size_bytes", 1)
        capacity = profile["partitions"][partition]["capacity_bytes"]
        if expected_size > capacity:
            raise BringupError(f"image_exceeds_partition_capacity:{partition}")

        expected_hash = _text(item["sha256"], f"image_{index}.sha256")
        if not SHA256_RE.fullmatch(expected_hash):
            raise BringupError("image_sha256_must_be_lowercase_hex")
        image_path = _resolve_bundle_image(root, item["file"])
        actual_size = image_path.stat().st_size
        if actual_size != expected_size:
            raise BringupError(f"image_size_mismatch:{partition}")
        actual_hash = _sha256_file(image_path)
        if actual_hash != expected_hash:
            raise BringupError(f"image_sha256_mismatch:{partition}")

        verified.append({
            "partition": partition,
            "file": item["file"],
            "size_bytes": actual_size,
            "sha256": actual_hash,
            "order": order,
        })

    verified.sort(key=lambda image: image["order"])
    return {
        "product": manifest["product"],
        "build_id": build_id,
        "target_profile_id": profile["id"],
        "profile_status": profile["status"],
        "manifest_signature_verified": signature_verified,
        "rollback_index": rollback_index,
        "manifest_sha256": _sha256_file(manifest_real),
        "images": verified,
    }


def validate_device_facts(facts_path: Path, profile: dict[str, Any], bundle: dict[str, Any]) -> dict[str, Any]:
    facts = load_json_object(facts_path)
    _expect_keys(
        facts,
        {
            "schema_version", "device", "bootloader", "rollback_floor",
            "battery_percent", "recovery_available", "transport",
        },
        label="device_facts",
    )
    if facts["schema_version"] != "1.0":
        raise BringupError("device_facts_schema_version_unsupported")

    identity = _validate_device_identity(facts["device"], "device_facts.device")
    if identity != profile["device"]:
        mismatches = [
            key for key in DEVICE_KEYS if identity.get(key) != profile["device"].get(key)
        ]
        raise BringupError(f"device_identity_mismatch:{','.join(mismatches)}")

    bootloader = facts["bootloader"]
    if not isinstance(bootloader, dict):
        raise BringupError("device_facts.bootloader_must_be_object")
    _expect_keys(bootloader, {"state"}, label="device_facts.bootloader")
    state = _text(bootloader["state"], "device_facts.bootloader.state")
    if state not in {"unlocked", "locked", "unknown"}:
        raise BringupError("device_bootloader_state_invalid")
    if profile["boot"]["requires_unlocked"] and state != "unlocked":
        raise BringupError("bootloader_not_verified_unlocked")

    rollback_floor = _integer(facts["rollback_floor"], "device_facts.rollback_floor")
    if bundle["rollback_index"] < max(profile["boot"]["rollback_floor"], rollback_floor):
        raise BringupError("image_blocked_by_anti_rollback_floor")

    battery = _integer(facts["battery_percent"], "device_facts.battery_percent")
    if battery > 100:
        raise BringupError("device_battery_percent_invalid")
    if battery < profile["boot"]["min_battery_percent"]:
        raise BringupError("device_battery_below_profile_minimum")

    if not isinstance(facts["recovery_available"], bool):
        raise BringupError("device_recovery_available_must_be_boolean")
    if profile["boot"]["recovery_required"] and facts["recovery_available"] is not True:
        raise BringupError("verified_recovery_path_required")
    if facts["transport"] != "usb":
        raise BringupError("bringup_requires_verified_usb_transport")

    return {
        "identity_match": True,
        "bootloader_state": state,
        "rollback_floor": rollback_floor,
        "battery_percent": battery,
        "recovery_available": facts["recovery_available"],
        "transport": "usb",
        "facts_are_caller_supplied": True,
    }


def make_dry_run_plan(bundle: dict[str, Any], device_check: dict[str, Any]) -> dict[str, Any]:
    return {
        "mode": "dry-run",
        "product": "DAK ANTHEM",
        "build_id": bundle["build_id"],
        "target_profile_id": bundle["target_profile_id"],
        "profile_status": bundle["profile_status"],
        "manifest_signature_verified": bundle["manifest_signature_verified"],
        "steps": [
            "record_exact_device_profile_match",
            "verify_manifest_and_all_image_sha256",
            "check_partition_capacity_and_allowed_partition_set",
            "check_bootloader_recovery_power_and_anti_rollback",
            "simulate_declared_partition_order_without_device_io",
            "write_host_side_audit_record",
            "exit_without_flashing",
        ],
        "images": bundle["images"],
        "device_check": device_check,
        "writes_performed": False,
        "flash_commands_generated": False,
        "protected_storage_touched": False,
        "warning": "Dry-run only. No device was probed or modified by this program.",
    }


def append_audit_record(path: Path, bundle: dict[str, Any], plan: dict[str, Any]) -> str:
    event = {
        "event": "dak_anthem_mobile_dry_run",
        "timestamp_utc": datetime.now(timezone.utc).isoformat(),
        "product": "DAK ANTHEM",
        "build_id": bundle["build_id"],
        "target_profile_id": bundle["target_profile_id"],
        "profile_status": bundle["profile_status"],
        "manifest_sha256": bundle["manifest_sha256"],
        "manifest_signature_verified": bundle["manifest_signature_verified"],
        "mode": plan["mode"],
        "writes_performed": False,
        "protected_storage_touched": False,
    }
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise BringupError("audit_log_symlink_forbidden")
    try:
        with path.open("a", encoding="utf-8", newline="\n") as handle:
            handle.write(json.dumps(event, sort_keys=True, separators=(",", ":")) + "\n")
            handle.flush()
        return str(path.resolve())
    except OSError as exc:
        raise BringupError("audit_log_write_failed") from exc


def build_parser() -> argparse.ArgumentParser:
    default_profiles = Path(__file__).resolve().with_name("device_profiles.json")
    parser = argparse.ArgumentParser(
        description="Verify DAK ANTHEM mobile bundles and create non-writing dry-run plans."
    )
    commands = parser.add_subparsers(dest="command", required=True)

    def add_common(command_parser: argparse.ArgumentParser) -> None:
        command_parser.add_argument("--manifest", required=True, type=Path)
        command_parser.add_argument("--profiles", type=Path, default=default_profiles)
        command_parser.add_argument("--allow-test-profile", action="store_true")
        command_parser.add_argument("--public-key", type=Path, help="pinned Ed25519 PEM public key")
        command_parser.add_argument("--signature", type=Path, help="detached Ed25519 manifest signature")

    validate_parser = commands.add_parser("validate", help="verify manifest, target profile and image hashes")
    add_common(validate_parser)

    dry_run_parser = commands.add_parser("dry-run", help="preflight caller-supplied facts; never writes to a device")
    add_common(dry_run_parser)
    dry_run_parser.add_argument("--device-facts", required=True, type=Path)
    dry_run_parser.add_argument("--audit-log", required=True, type=Path)
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        manifest_preview = load_json_object(args.manifest)
        target_profile_id = _text(manifest_preview.get("target_profile_id"), "manifest.target_profile_id")
        profile = load_profile(args.profiles, target_profile_id, args.allow_test_profile)
        bundle = validate_bundle(args.manifest, profile, args.public_key, args.signature)

        if args.command == "validate":
            result = {"status": "verified", "bundle": bundle}
        else:
            device_check = validate_device_facts(args.device_facts, profile, bundle)
            plan = make_dry_run_plan(bundle, device_check)
            audit_path = append_audit_record(args.audit_log, bundle, plan)
            result = {"status": "dry-run-ready", "plan": plan, "audit_log": audit_path}

        print(json.dumps(result, ensure_ascii=False, indent=2, sort_keys=True))
        return 0
    except BringupError as exc:
        print(json.dumps({"status": "blocked", "error": str(exc)}, ensure_ascii=False), file=sys.stderr)
        return 2
    except OSError as exc:
        print(json.dumps({"status": "blocked", "error": f"io_error:{exc.__class__.__name__}"}, ensure_ascii=False), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
