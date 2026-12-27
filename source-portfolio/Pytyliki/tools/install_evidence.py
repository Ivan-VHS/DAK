#!/usr/bin/env python3
"""Evaluate Pytyliki hardware evidence for a DAK installation target.

Consumes an existing privacy-safe snapshot; it never probes privileged devices.
Unknown facts remain unknown and prevent a READY verdict.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any

SNAPSHOT_SCHEMA = "pytyliki.install-host-snapshot.v1"
PROFILE_SCHEMA = "pytyliki.install-requirements.v1"


class EvidenceError(ValueError):
    """Invalid or incomplete hardware evidence contract."""


def canonical_bytes(value: Any) -> bytes:
    return json.dumps(value, sort_keys=True, separators=(",", ":"),
                      ensure_ascii=False, allow_nan=False).encode("utf-8")


def evaluate(snapshot: Any, requirements: Any) -> dict[str, Any]:
    if not isinstance(snapshot, dict) or snapshot.get("schema") != SNAPSHOT_SCHEMA:
        raise EvidenceError(f"snapshot schema must be {SNAPSHOT_SCHEMA}")
    if not isinstance(requirements, dict) or requirements.get("schema") != PROFILE_SCHEMA:
        raise EvidenceError(f"requirements schema must be {PROFILE_SCHEMA}")
    required_fields = {"architecture", "logical_cpu_count", "memory_bytes",
                       "free_storage_bytes", "firmware_mode", "secure_boot", "tpm_present"}
    if set(snapshot) != {"schema", *required_fields, "collected_by", "privacy"}:
        raise EvidenceError("snapshot fields do not match the versioned contract")
    if snapshot["privacy"] != {"hardware_serials_included": False,
                               "raw_hardware_ids_included": False}:
        raise EvidenceError("snapshot must explicitly exclude serial numbers and raw hardware IDs")
    minima = {"minimum_logical_cpu_count", "minimum_memory_bytes",
              "minimum_free_storage_bytes", "architectures", "firmware_modes",
              "require_secure_boot", "require_tpm"}
    if set(requirements) != {"schema", *minima}:
        raise EvidenceError("requirements fields do not match the versioned contract")
    for field in ("minimum_logical_cpu_count", "minimum_memory_bytes",
                  "minimum_free_storage_bytes"):
        value = requirements[field]
        if not isinstance(value, int) or isinstance(value, bool) or value < 1:
            raise EvidenceError(f"{field} must be a positive integer")
    for field in ("architectures", "firmware_modes"):
        value = requirements[field]
        if not isinstance(value, list) or not value or any(not isinstance(item, str) for item in value):
            raise EvidenceError(f"{field} must be a non-empty string list")
    for field in ("require_secure_boot", "require_tpm"):
        if not isinstance(requirements[field], bool):
            raise EvidenceError(f"{field} must be boolean")
    if not isinstance(snapshot["collected_by"], str) or not snapshot["collected_by"]:
        raise EvidenceError("collected_by must identify the evidence collector")
    for field in ("architecture", "firmware_mode"):
        if snapshot[field] is not None and not isinstance(snapshot[field], str):
            raise EvidenceError(f"{field} must be text or null")
    for field in ("secure_boot", "tpm_present"):
        if snapshot[field] is not None and not isinstance(snapshot[field], bool):
            raise EvidenceError(f"{field} must be boolean or null")

    checks: list[dict[str, str]] = []
    unknown = 0
    failed = 0

    def compare(name: str, actual: Any, expected: Any, *, mode: str = "minimum") -> None:
        nonlocal unknown, failed
        if actual is None:
            status, detail = "unknown", "measurement was not available"
            unknown += 1
        elif mode == "minimum":
            passed = isinstance(actual, int) and not isinstance(actual, bool) and actual >= expected
            status, detail = ("pass", f"{actual} >= {expected}") if passed else ("fail", f"{actual} < {expected}")
            failed += not passed
        else:
            passed = actual in expected
            status, detail = ("pass", f"{actual} is supported") if passed else ("fail", f"{actual} is not supported")
            failed += not passed
        checks.append({"name": name, "status": status, "detail": detail})

    compare("architecture", snapshot["architecture"], requirements["architectures"], mode="one_of")
    compare("logical_cpu_count", snapshot["logical_cpu_count"], requirements["minimum_logical_cpu_count"])
    compare("memory_bytes", snapshot["memory_bytes"], requirements["minimum_memory_bytes"])
    compare("free_storage_bytes", snapshot["free_storage_bytes"], requirements["minimum_free_storage_bytes"])
    compare("firmware_mode", snapshot["firmware_mode"], requirements["firmware_modes"], mode="one_of")
    for key, requirement in (("secure_boot", "require_secure_boot"),
                             ("tpm_present", "require_tpm")):
        if requirements[requirement]:
            actual = snapshot[key]
            if actual is None:
                checks.append({"name": key, "status": "unknown", "detail": "measurement was not available"})
                unknown += 1
            elif actual is True:
                checks.append({"name": key, "status": "pass", "detail": "required capability is present"})
            else:
                checks.append({"name": key, "status": "fail", "detail": "required capability is absent"})
                failed += 1
    status = "blocked" if failed else ("incomplete" if unknown else "ready")
    evidence = {
        "schema": "pytyliki.install-compatibility-receipt.v1",
        "status": status,
        "checks": checks,
        "snapshot_sha256": hashlib.sha256(canonical_bytes(snapshot)).hexdigest(),
        "requirements_sha256": hashlib.sha256(canonical_bytes(requirements)).hexdigest(),
        "privacy_preserving": True,
        "is_hardware_certification": False,
    }
    evidence["receipt_sha256"] = hashlib.sha256(canonical_bytes(evidence)).hexdigest()
    return evidence


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("snapshot", type=Path, nargs="?")
    parser.add_argument("requirements", type=Path, nargs="?")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        snapshot = {"schema": SNAPSHOT_SCHEMA, "architecture": "x86_64",
                    "logical_cpu_count": 8, "memory_bytes": 8 * 1024**3,
                    "free_storage_bytes": 80 * 1024**3, "firmware_mode": "uefi",
                    "secure_boot": True, "tpm_present": True, "collected_by": "fixture",
                    "privacy": {"hardware_serials_included": False,
                                "raw_hardware_ids_included": False}}
        requirements = {"schema": PROFILE_SCHEMA, "architectures": ["x86_64"],
                        "minimum_logical_cpu_count": 4, "minimum_memory_bytes": 4 * 1024**3,
                        "minimum_free_storage_bytes": 40 * 1024**3, "firmware_modes": ["uefi"],
                        "require_secure_boot": True, "require_tpm": True}
        assert evaluate(snapshot, requirements)["status"] == "ready"
        snapshot["memory_bytes"] = None
        assert evaluate(snapshot, requirements)["status"] == "incomplete"
        print("Pytyliki install evidence self-test: PASS")
        return 0
    if not args.snapshot or not args.requirements:
        parser.error("snapshot and requirements JSON files are required")
    try:
        result = evaluate(json.loads(args.snapshot.read_text(encoding="utf-8")),
                          json.loads(args.requirements.read_text(encoding="utf-8")))
    except (OSError, json.JSONDecodeError, EvidenceError) as error:
        print(f"pytyliki-install-evidence: {error}", file=sys.stderr)
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0 if result["status"] == "ready" else 3


if __name__ == "__main__":
    raise SystemExit(main())
