"""Pulse policy admission for OPlague's read-only inspection boundary.

This module validates declarations only. It never opens a device, executes a
driver action, extracts a package, changes host state, or grants hardware access.
"""
from __future__ import annotations

import re
from dataclasses import dataclass
from typing import Any, Mapping

POLICY_SCHEMA = "oplage.pulse-inspection-policy.v1"

MAX_MANIFEST_BYTES = 4 * 1024 * 1024
MAX_ENTRIES = 10_000
MAX_FILE_BYTES = 512 * 1024 * 1024
MAX_TOTAL_BYTES = 2 * 1024 * 1024 * 1024
MAX_DEVICE_IDS = 64

_READ_ONLY_CAPABILITIES = frozenset(
    {
        "device.identity.read",
        "device.status.read",
        "device.telemetry.read",
        "driver.package.inspect",
        "driver.package.hash",
        "driver.signature.verify",
    }
)
_DEVICE_CAPABILITIES = frozenset(
    {
        "device.identity.read",
        "device.status.read",
        "device.telemetry.read",
    }
)
_SIDE_EFFECT_KEYS = frozenset(
    {"install", "remove", "load", "unload", "extract", "firmware_write", "network"}
)
_DEVICE_ID = re.compile(r"^[A-Za-z0-9_&.+\\-]{1,256}$")
_BUDGET_KEYS = frozenset(
    {"max_manifest_bytes", "max_entries", "max_file_bytes", "max_total_bytes"}
)


class PulsePolicyError(ValueError):
    """Raised when a Pulse inspection policy is malformed or overbroad."""


@dataclass(frozen=True, slots=True)
class PulseInspectionPolicy:
    profile_id: str
    capabilities: frozenset[str]
    device_ids: frozenset[str]
    max_manifest_bytes: int
    max_entries: int
    max_file_bytes: int
    max_total_bytes: int

    def authorize(self, capability: str, *, device_id: str | None = None) -> None:
        """Check an already validated read-only capability declaration."""
        if capability not in self.capabilities:
            raise PulsePolicyError(f"capability is not granted: {capability}")
        if capability in _DEVICE_CAPABILITIES:
            if device_id is None or device_id not in self.device_ids:
                raise PulsePolicyError("device action requires an exact allowlisted device ID")


def _bounded_int(value: Any, field: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise PulsePolicyError(f"{field} must be an integer")
    if not minimum <= value <= maximum:
        raise PulsePolicyError(f"{field} must be within {minimum}..{maximum}")
    return value


def validate_policy(raw: Mapping[str, Any]) -> PulseInspectionPolicy:
    """Validate a bounded, inspection-only Pulse policy.

    The schema is fail-closed: unknown keys, capabilities, target kinds, enabled
    side effects, wildcards, network access and inflated UDRV limits are rejected.
    """
    if not isinstance(raw, Mapping):
        raise TypeError("policy must be a mapping")

    expected_keys = {
        "schema", "profile_id", "target", "capabilities",
        "device_ids", "budgets", "network", "side_effects",
    }
    if set(raw) != expected_keys:
        missing = sorted(expected_keys - set(raw))
        extra = sorted(set(raw) - expected_keys)
        raise PulsePolicyError(f"policy keys mismatch; missing={missing}, extra={extra}")

    if raw.get("schema") != POLICY_SCHEMA:
        raise PulsePolicyError("unsupported Pulse inspection policy schema")
    profile_id = raw.get("profile_id")
    if not isinstance(profile_id, str) or not profile_id.strip() or len(profile_id) > 96:
        raise PulsePolicyError("profile_id must be non-empty text up to 96 characters")
    if raw.get("target") != "inspection_only":
        raise PulsePolicyError("OPlague accepts inspection_only targets only")
    if raw.get("network") is not False:
        raise PulsePolicyError("network access must remain disabled")

    capabilities_raw = raw.get("capabilities")
    if not isinstance(capabilities_raw, list) or not capabilities_raw:
        raise PulsePolicyError("capabilities must be a non-empty list")
    if any(not isinstance(item, str) for item in capabilities_raw):
        raise PulsePolicyError("capabilities must contain text values")
    if len(capabilities_raw) != len(set(capabilities_raw)):
        raise PulsePolicyError("duplicate capabilities are not allowed")
    unknown = set(capabilities_raw) - _READ_ONLY_CAPABILITIES
    if unknown:
        raise PulsePolicyError(f"unknown or privileged capabilities: {sorted(unknown)}")

    device_ids_raw = raw.get("device_ids")
    if not isinstance(device_ids_raw, list) or len(device_ids_raw) > MAX_DEVICE_IDS:
        raise PulsePolicyError(f"device_ids must be a list of at most {MAX_DEVICE_IDS} entries")
    if any(not isinstance(item, str) for item in device_ids_raw):
        raise PulsePolicyError("device_ids must contain text values")
    if len(device_ids_raw) != len(set(device_ids_raw)):
        raise PulsePolicyError("duplicate device IDs are not allowed")
    if any(not _DEVICE_ID.fullmatch(item) or item == "*" for item in device_ids_raw):
        raise PulsePolicyError("device IDs must be exact normalized identifiers; wildcards are denied")
    if set(capabilities_raw) & _DEVICE_CAPABILITIES and not device_ids_raw:
        raise PulsePolicyError("device-reading capabilities require an exact device allowlist")

    budgets = raw.get("budgets")
    if not isinstance(budgets, Mapping) or set(budgets) != _BUDGET_KEYS:
        raise PulsePolicyError("budgets must contain exactly the four UDRV inspection limits")
    max_manifest_bytes = _bounded_int(
        budgets["max_manifest_bytes"], "max_manifest_bytes", 1, MAX_MANIFEST_BYTES
    )
    max_entries = _bounded_int(budgets["max_entries"], "max_entries", 1, MAX_ENTRIES)
    max_file_bytes = _bounded_int(
        budgets["max_file_bytes"], "max_file_bytes", 1, MAX_FILE_BYTES
    )
    max_total_bytes = _bounded_int(
        budgets["max_total_bytes"], "max_total_bytes", 1, MAX_TOTAL_BYTES
    )

    side_effects = raw.get("side_effects")
    if not isinstance(side_effects, Mapping) or set(side_effects) != _SIDE_EFFECT_KEYS:
        raise PulsePolicyError("side_effects must explicitly declare every prohibited effect")
    if any(value is not False for value in side_effects.values()):
        raise PulsePolicyError("install, remove, load, unload, extract, firmware and network effects are denied")

    return PulseInspectionPolicy(
        profile_id=profile_id.strip(),
        capabilities=frozenset(capabilities_raw),
        device_ids=frozenset(device_ids_raw),
        max_manifest_bytes=max_manifest_bytes,
        max_entries=max_entries,
        max_file_bytes=max_file_bytes,
        max_total_bytes=max_total_bytes,
    )
