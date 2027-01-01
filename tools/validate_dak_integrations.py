#!/usr/bin/env python3
"""Validate DAK executable integration contracts."""
from __future__ import annotations
import json
import sys
from pathlib import Path

HOSTS = {"DAK", "Windows", "Linux", "macOS"}
REQUIRED = {
    "schema_version", "repository", "project", "role", "format_version",
    "payload_target", "runtime", "host_compatibility", "contract",
    "security", "integration_state",
}

def validate(path: Path) -> list[str]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        return [f"{path}: cannot parse JSON: {exc}"]
    if not isinstance(data, dict):
        return [f"{path}: top-level JSON value must be an object"]
    errors: list[str] = []
    if set(data) != REQUIRED:
        errors.append(f"{path}: required keys differ from the DAK integration schema")
    if data.get("schema_version") != "1.0" or data.get("format_version") != "1.0":
        errors.append(f"{path}: unsupported integration or executable version")
    if data.get("payload_target") != "wasm32-wasip1":
        errors.append(f"{path}: unsupported payload target")
    if not isinstance(data.get("repository"), str) or not data["repository"].startswith("Ivan-VHS/"):
        errors.append(f"{path}: repository must be Ivan-VHS/Name")
    if data.get("project") != data.get("repository", "").split("/")[-1]:
        errors.append(f"{path}: project must match repository name")
    runtime = data.get("runtime")
    if not isinstance(runtime, dict) or runtime.get("engine") != "Wasmtime" or runtime.get("host_policy") != "least-privilege-wasi":
        errors.append(f"{path}: invalid runtime contract")
    hosts = data.get("host_compatibility")
    if not isinstance(hosts, dict) or set(hosts) != HOSTS or not all(isinstance(v, str) and v.strip() for v in hosts.values()):
        errors.append(f"{path}: all four host compatibility records are required")
    contract = data.get("contract")
    if not isinstance(contract, dict):
        errors.append(f"{path}: contract must be an object")
    else:
        for key in ("inputs", "outputs", "capabilities", "conformance"):
            value = contract.get(key)
            if not isinstance(value, list) or not all(isinstance(item, str) and item.strip() for item in value):
                errors.append(f"{path}: contract.{key} must be an array of strings")
        if not contract.get("conformance"):
            errors.append(f"{path}: at least one conformance check is required")
    expected_security = {
        "native_payloads_allowed": False,
        "hash_semantics": "integrity-only",
        "publisher_authentication": "not-defined-in-v1",
        "host_grants": "runtime-controlled",
    }
    if data.get("security") != expected_security:
        errors.append(f"{path}: v1 security policy was weakened or changed")
    if data.get("integration_state") not in {"implemented-v1-core", "contract-defined", "adapter-in-progress", "planned"}:
        errors.append(f"{path}: invalid integration lifecycle value")
    return errors

def main() -> int:
    errors = [error for name in sys.argv[1:] for error in validate(Path(name))]
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print(f"validated {len(sys.argv) - 1} DAK integration contract(s)")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
