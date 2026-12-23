#!/usr/bin/env python3
"""Fail-closed validation for the DAK ANTHEM device build matrix."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MATRIX = ROOT / "devices" / "matrix.yaml"
DEFAULT_SCHEMA = ROOT / "devices" / "matrix.schema.json"
SHA256_RE = re.compile(r"^[a-f0-9]{64}$")


class ValidationFailure(Exception):
    pass


def json_type_matches(value: Any, expected: str) -> bool:
    checks = {
        "object": lambda v: isinstance(v, dict),
        "array": lambda v: isinstance(v, list),
        "string": lambda v: isinstance(v, str),
        "integer": lambda v: isinstance(v, int) and not isinstance(v, bool),
        "number": lambda v: isinstance(v, (int, float)) and not isinstance(v, bool),
        "boolean": lambda v: isinstance(v, bool),
        "null": lambda v: v is None,
    }
    return checks.get(expected, lambda _v: True)(value)


def validate_schema(value: Any, schema: dict[str, Any], where: str = "$") -> list[str]:
    errors: list[str] = []
    expected = schema.get("type")
    if expected is not None:
        types = expected if isinstance(expected, list) else [expected]
        if not any(json_type_matches(value, kind) for kind in types):
            return [f"{where}: expected type {types}, got {type(value).__name__}"]
    if "const" in schema and value != schema["const"]:
        errors.append(f"{where}: value must equal {schema['const']!r}")
    if "enum" in schema and value not in schema["enum"]:
        errors.append(f"{where}: value {value!r} is not an allowed value")
    if isinstance(value, str):
        if len(value) < schema.get("minLength", 0):
            errors.append(f"{where}: string is shorter than minLength")
        pattern = schema.get("pattern")
        if pattern and re.fullmatch(pattern, value) is None:
            errors.append(f"{where}: string does not match pattern {pattern!r}")
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        if value < schema.get("minimum", float("-inf")):
            errors.append(f"{where}: value is below minimum {schema['minimum']}")
    if isinstance(value, list):
        if len(value) < schema.get("minItems", 0):
            errors.append(f"{where}: array has fewer than minItems")
        if schema.get("uniqueItems") and len(value) != len({json.dumps(v, sort_keys=True) for v in value}):
            errors.append(f"{where}: array items must be unique")
        item_schema = schema.get("items")
        if isinstance(item_schema, dict):
            for index, item in enumerate(value):
                errors.extend(validate_schema(item, item_schema, f"{where}[{index}]"))
    if isinstance(value, dict):
        for key in schema.get("required", []):
            if key not in value:
                errors.append(f"{where}: missing required property {key!r}")
        properties = schema.get("properties", {})
        for key, child in value.items():
            if key in properties:
                errors.extend(validate_schema(child, properties[key], f"{where}.{key}"))
            elif schema.get("additionalProperties") is False:
                errors.append(f"{where}: unexpected property {key!r}")
    return errors


def load_json_compatible_yaml(path: Path) -> Any:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValidationFailure(f"invalid JSON-compatible YAML matrix {path}: {exc}") from exc


def load_schema(path: Path) -> dict[str, Any]:
    try:
        schema = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValidationFailure(f"cannot read JSON schema {path}: {exc}") from exc
    if not isinstance(schema, dict):
        raise ValidationFailure("matrix schema root must be an object")
    return schema


def safe_repo_path(root: Path, raw_path: str) -> Path:
    if not isinstance(raw_path, str) or not raw_path:
        raise ValidationFailure("path must be a non-empty repository-relative string")
    relative = PurePosixPath(raw_path)
    if relative.is_absolute() or ".." in relative.parts:
        raise ValidationFailure(f"unsafe repository-relative path: {raw_path!r}")
    root_real = root.resolve()
    candidate = root_real
    for part in relative.parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise ValidationFailure(f"symbolic links are not allowed in matrix paths: {raw_path!r}")
    resolved = candidate.resolve()
    try:
        resolved.relative_to(root_real)
    except ValueError as exc:
        raise ValidationFailure(f"path escapes repository root: {raw_path!r}") from exc
    return resolved


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def validate_checksum_entry(
    entry: dict[str, Any], root: Path, label: str, enabled: bool, warnings: list[str]
) -> list[str]:
    try:
        path = safe_repo_path(root, entry.get("path", ""))
    except ValidationFailure as exc:
        return [f"{label}: {exc}"]
    required = entry.get("required") is True
    if not path.is_file():
        message = f"{label}: input file is missing: {entry.get('path')}"
        if enabled and required:
            return [message]
        if required:
            warnings.append(message + " (profile disabled; remains blocked)")
        return []
    expected = entry.get("sha256", "")
    if not isinstance(expected, str) or SHA256_RE.fullmatch(expected) is None:
        return [f"{label}: SHA-256 must be exactly 64 lowercase hexadecimal characters"]
    actual = sha256_file(path)
    return [] if actual == expected else [
        f"{label}: SHA-256 mismatch for {entry.get('path')}: expected {expected}, got {actual}"
    ]


def validate_manifest(entry: dict[str, Any], root: Path, label: str) -> list[str]:
    try:
        path = safe_repo_path(root, entry.get("path", ""))
    except ValidationFailure as exc:
        return [f"{label}: {exc}"]
    if not path.is_file():
        return []
    if path.stat().st_size > 8 * 1024 * 1024:
        return [f"{label}: manifest exceeds the 8 MiB validation limit"]
    try:
        raw = path.read_bytes()
        if entry.get("format") == "json":
            json.loads(raw.decode("utf-8"))
        elif entry.get("format") == "xml":
            if b"<!DOCTYPE" in raw.upper() or b"<!ENTITY" in raw.upper():
                return [f"{label}: XML DTD/entity declarations are not accepted"]
            ET.fromstring(raw)
        else:
            return [f"{label}: manifest format must be json or xml"]
    except (OSError, UnicodeError, json.JSONDecodeError, ET.ParseError) as exc:
        return [f"{label}: malformed {entry.get('format')} manifest: {exc}"]
    return []


def validate_partition_layout(layout: dict[str, Any], label: str) -> list[str]:
    total = layout.get("total_size_bytes")
    alignment = layout.get("alignment_bytes")
    entries = layout.get("entries", [])
    if not isinstance(total, int) or isinstance(total, bool) or total <= 0:
        return [f"{label}: total_size_bytes must be a positive integer"]
    if not isinstance(alignment, int) or alignment <= 0 or alignment & (alignment - 1):
        return [f"{label}: alignment_bytes must be a positive power of two"]
    errors: list[str] = []
    names: set[str] = set()
    ranges: list[tuple[int, int, str]] = []
    for item in entries:
        name, offset, size = item.get("name"), item.get("offset_bytes"), item.get("size_bytes")
        if not isinstance(name, str) or not name or name in names:
            errors.append(f"{label}: empty or duplicate partition name {name!r}")
            continue
        names.add(name)
        if (not isinstance(offset, int) or isinstance(offset, bool) or
                not isinstance(size, int) or isinstance(size, bool) or offset < 0 or size <= 0):
            errors.append(f"{label}: partition {name} has invalid offset/size")
            continue
        end = offset + size
        if end > total:
            errors.append(f"{label}: partition {name} exceeds device boundary ({end} > {total})")
        if offset % alignment or size % alignment:
            errors.append(f"{label}: partition {name} is not aligned to {alignment} bytes")
        ranges.append((offset, end, name))
    ranges.sort()
    for previous, current in zip(ranges, ranges[1:]):
        if current[0] < previous[1]:
            errors.append(f"{label}: partitions {previous[2]} and {current[2]} overlap")
    return errors


def validate_enabled_target(target: dict[str, Any], root: Path) -> list[str]:
    errors: list[str] = []
    label = f"target {target['id']}"
    if target.get("support_status") != "supported":
        errors.append(f"{label}: enabled targets must be marked supported")
    device = target["device"]
    for field in ("manufacturer", "model", "codename", "soc", "board_revision"):
        if not isinstance(device.get(field), str) or not device[field].strip():
            errors.append(f"{label}: device.{field} must identify the exact qualified device")
    boot = target["boot"]
    for field in ("boot_chain", "unlock_method"):
        if not isinstance(boot.get(field), str) or boot[field] in ("", "unqualified", "not-selected"):
            errors.append(f"{label}: boot.{field} is not qualified")
    if boot.get("avb_required") is not True or boot.get("rollback_protection_required") is not True:
        errors.append(f"{label}: AVB and anti-rollback must remain required")
    if not isinstance(boot.get("rollback_index"), int) or isinstance(boot.get("rollback_index"), bool):
        errors.append(f"{label}: device-specific rollback_index is required")
    if boot.get("signing_policy") not in ("oem_managed", "external_hsm"):
        errors.append(f"{label}: production signing policy must be OEM-managed or external-HSM")
    key_ref = boot.get("key_reference")
    if not isinstance(key_ref, str) or not key_ref.strip() or re.search(r"-----BEGIN|\.pem$|\.key$|\.jks$|\.p12$", key_ref, re.I):
        errors.append(f"{label}: key_reference must be a non-secret key identifier")
    layout = target["partition_layout"]
    if not isinstance(layout.get("source"), str) or not layout["source"].strip():
        errors.append(f"{label}: partition layout must cite a verified source")
    if not isinstance(layout.get("table"), str) or not layout["table"].strip():
        errors.append(f"{label}: partition table type must be known")
    if not layout.get("entries"):
        errors.append(f"{label}: at least one partition is required")
    errors.extend(validate_partition_layout(layout, label))
    if not target["image_formats"]:
        errors.append(f"{label}: image_formats must not be empty")
    prereq = target["flash_prerequisites"]
    for field in ("installable", "bootloader_unlock_approved", "data_backup_verified",
                  "partition_map_verified", "avb_rollback_compatible", "recovery_path_tested"):
        if prereq.get(field) is not True:
            errors.append(f"{label}: flash prerequisite {field} must be true")
    if prereq.get("operator_ack_required") is not True:
        errors.append(f"{label}: operator acknowledgement must remain required")
    build = target["build"]
    if build.get("entrypoint_type") not in ("python", "shell"):
        errors.append(f"{label}: builder entrypoint_type must be python or shell")
    try:
        entry = safe_repo_path(root, build.get("entrypoint", ""))
        if not entry.is_file():
            errors.append(f"{label}: builder entrypoint does not exist: {build.get('entrypoint')}")
        safe_repo_path(root, build.get("output_directory", ""))
        for output in build.get("expected_outputs", []):
            relative = PurePosixPath(output)
            if relative.is_absolute() or ".." in relative.parts:
                errors.append(f"{label}: unsafe expected output path {output!r}")
    except ValidationFailure as exc:
        errors.append(f"{label}: {exc}")
    if not build.get("expected_outputs"):
        errors.append(f"{label}: expected_outputs must not be empty")
    return errors


def validate_matrix(matrix: Any, schema: dict[str, Any], root: Path) -> tuple[list[str], list[str]]:
    errors = validate_schema(matrix, schema)
    warnings: list[str] = []
    if errors:
        return errors, warnings
    seen: set[str] = set()
    output_directories: set[str] = set()
    for target in matrix["targets"]:
        target_id = target["id"]
        label = f"target {target_id}"
        if target_id in seen:
            errors.append(f"duplicate target id: {target_id}")
        seen.add(target_id)
        enabled = target["enabled"] is True
        if target["support_status"] == "blocked" and enabled:
            errors.append(f"{label}: blocked profiles cannot be enabled")
        if target["support_status"] == "blocked" and not target["blockers"]:
            errors.append(f"{label}: blocked profiles must explain blockers")
        if target["support_status"] == "supported" and target["blockers"]:
            errors.append(f"{label}: supported profiles cannot retain blockers")
        output_dir = target["build"]["output_directory"]
        if output_dir in output_directories:
            errors.append(f"{label}: output_directory is shared by multiple profiles")
        output_directories.add(output_dir)
        for index, blob in enumerate(target["required_blobs"]):
            errors.extend(validate_checksum_entry(blob, root, f"{label}.required_blobs[{index}]", enabled, warnings))
        for index, manifest in enumerate(target["manifest_files"]):
            errors.extend(validate_checksum_entry(manifest, root, f"{label}.manifest_files[{index}]", enabled, warnings))
            errors.extend(validate_manifest(manifest, root, f"{label}.manifest_files[{index}]"))
        if enabled:
            errors.extend(validate_enabled_target(target, root))
    policy = matrix.get("policy", {})
    if policy.get("universal_compatibility") is not False:
        errors.append("policy.universal_compatibility must remain false")
    if policy.get("allow_unlisted_devices") is not False:
        errors.append("policy.allow_unlisted_devices must remain false")
    return errors, warnings


def enabled_matrix(matrix: dict[str, Any]) -> dict[str, list[dict[str, str]]]:
    return {"include": [
        {"id": target["id"], "output_directory": target["build"]["output_directory"]}
        for target in matrix["targets"] if target.get("enabled") is True
    ]}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--matrix", type=Path, default=DEFAULT_MATRIX)
    parser.add_argument("--schema", type=Path, default=DEFAULT_SCHEMA)
    parser.add_argument("--write-matrix", type=Path)
    args = parser.parse_args(argv)
    try:
        matrix = load_json_compatible_yaml(args.matrix)
        schema = load_schema(args.schema)
    except ValidationFailure as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    errors, warnings = validate_matrix(matrix, schema, ROOT)
    for warning in warnings:
        print(f"WARNING: {warning}", file=sys.stderr)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    result = enabled_matrix(matrix)
    if args.write_matrix:
        args.write_matrix.parent.mkdir(parents=True, exist_ok=True)
        args.write_matrix.write_text(json.dumps(result, sort_keys=True) + "\n", encoding="utf-8")
    count = len(result["include"])
    blocked = sum(item["support_status"] == "blocked" for item in matrix["targets"])
    print(f"Validated {len(matrix['targets'])} profile(s): {count} enabled, {blocked} blocked.")
    if count == 0:
        print("No device image jobs will run. No phone target is currently qualified.")
    else:
        print("Enabled target IDs: " + ", ".join(item["id"] for item in result["include"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
