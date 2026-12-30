"""Validate a Pytyliki Software GPU report and emit read-only OPlague evidence.

The report describes a CPU software backend. It is not a physical-GPU inventory,
driver attestation, benchmark certification, or authorization for system changes.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

MAX_REPORT_BYTES = 64 * 1024
MAX_COUNTER = (1 << 63) - 1
EXPECTED_FIELDS = {
    "schema", "provider", "backend", "device_name", "api_version",
    "max_width", "max_height", "memory_budget_bytes", "feature_bits",
    "hardware_accelerated", "controls_performed", "completed_commands",
    "scalar_operations", "bytes_touched",
}


class ReportError(ValueError):
    """Raised when the submitted report is malformed or outside its contract."""


def _object_without_duplicate_keys(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ReportError(f"duplicate JSON field: {key}")
        result[key] = value
    return result


def validate_report(payload: Any) -> dict[str, Any]:
    if not isinstance(payload, dict):
        raise ReportError("report root must be an object")
    if set(payload) != EXPECTED_FIELDS:
        missing = sorted(EXPECTED_FIELDS - set(payload))
        extra = sorted(set(payload) - EXPECTED_FIELDS)
        raise ReportError(f"report fields mismatch (missing={missing}, extra={extra})")

    expected_text = {
        "schema": "pytyliki.softgpu-device-report.v1",
        "provider": "pytyliki-softgpu",
        "backend": "cpu-scalar",
        "device_name": "Pytyliki Software GPU",
    }
    for field, expected in expected_text.items():
        if payload[field] != expected:
            raise ReportError(f"unsupported {field}")

    def bounded_integer(name: str, minimum: int, maximum: int) -> int:
        value = payload[name]
        if isinstance(value, bool) or not isinstance(value, int):
            raise ReportError(f"{name} must be an integer")
        if not minimum <= value <= maximum:
            raise ReportError(f"{name} is outside the supported range")
        return value

    bounded_integer("api_version", 1, 1)
    bounded_integer("max_width", 1, 4096)
    bounded_integer("max_height", 1, 4096)
    bounded_integer("memory_budget_bytes", 1, MAX_COUNTER)
    bounded_integer("feature_bits", 1, 7)
    bounded_integer("completed_commands", 0, MAX_COUNTER)
    bounded_integer("scalar_operations", 0, MAX_COUNTER)
    bounded_integer("bytes_touched", 0, MAX_COUNTER)

    if payload["feature_bits"] & ~7:
        raise ReportError("feature_bits contains unknown capabilities")
    if payload["hardware_accelerated"] is not False:
        raise ReportError("software backend must not claim hardware acceleration")
    if payload["controls_performed"] is not False:
        raise ReportError("report must declare controls_performed=false")
    return payload


def inspect_report_bytes(raw: bytes) -> dict[str, Any]:
    if not isinstance(raw, bytes) or not raw:
        raise ReportError("input report is empty")
    if len(raw) > MAX_REPORT_BYTES:
        raise ReportError("input report exceeds 64 KiB")
    try:
        parsed = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_object_without_duplicate_keys,
        )
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ReportError(f"invalid UTF-8 JSON: {exc}") from exc
    report = validate_report(parsed)
    digest = hashlib.sha256(raw).hexdigest()
    return {
        "schema": "oplage.software-gpu-evidence.v1",
        "captured_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "source": {
            "provider": "pytyliki-softgpu",
            "mode": "read_only",
            "trust": "untrusted_local_report",
        },
        "available": True,
        "hardware_device": False,
        "hardware_accelerated": False,
        "controls_performed": False,
        "verification": "schema_and_bounds_only",
        "source_report_sha256": digest,
        "backend": report["backend"],
        "device_name": report["device_name"],
        "api_version": report["api_version"],
        "max_width": report["max_width"],
        "max_height": report["max_height"],
        "memory_budget_bytes": report["memory_budget_bytes"],
        "feature_bits": report["feature_bits"],
        "completed_commands": report["completed_commands"],
        "scalar_operations": report["scalar_operations"],
        "bytes_touched": report["bytes_touched"],
        "limitations": [
            "CPU software execution; no physical GPU is represented",
            "not a driver signature or publisher attestation",
            "not a benchmark or performance certification",
            "does not load drivers or change device state",
        ],
    }


def _write_json_atomic(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    encoded = json.dumps(value, ensure_ascii=False, indent=2) + "\n"
    try:
        temporary.write_text(encoded, encoding="utf-8")
        os.replace(temporary, path)
    finally:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Validate a Pytyliki CPU software-GPU report (read-only)."
    )
    parser.add_argument("--input", required=True, type=Path, help="Pytyliki report JSON")
    parser.add_argument("--output", required=True, type=Path, help="OPlague evidence JSON")
    args = parser.parse_args(argv)

    try:
        raw = args.input.read_bytes()
        evidence = inspect_report_bytes(raw)
        _write_json_atomic(args.output, evidence)
    except (OSError, ReportError) as exc:
        print(f"softgpu-evidence: error: {exc}", file=sys.stderr)
        return 2

    print(json.dumps({
        "schema": evidence["schema"],
        "available": evidence["available"],
        "hardware_accelerated": evidence["hardware_accelerated"],
        "verification": evidence["verification"],
        "source_report_sha256": evidence["source_report_sha256"],
        "output": str(args.output),
        "controls_performed": False,
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
