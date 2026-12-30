"""Read-only Reaper platform policy for OPlague inspection workflows.

This module authorizes operation names; it does not load the native ABI, invoke
syscalls, bind drivers, or mutate devices. A trusted host adapter remains required.
"""
from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any

CONTRACT = "reaper.platform-runtime/v1"

_OPERATION_CAPABILITY = {
    "clock.monotonic": "clock",
    "clock.rtc.read": "clock",
    "device.enumerate": "device.discovery",
    "driver.query": "device.discovery",
    "system.config_read": "system.info",
    "runtime.telemetry_emit": "telemetry",
    "runtime.profile_mark": "profiling",
}
_FORBIDDEN_INSPECTION_OPS = {
    "driver.bind", "device.mmio_write", "device.dma_allocate", "kernel.syscall",
    "kernel.register_write", "filesystem.mount", "filesystem.unmount",
    "power.request", "process.spawn", "package.install", "security.biometric_auth",
}


class ReaperPlatformPolicyError(ValueError):
    """A Reaper platform effect is absent from the OPlague grant."""


@dataclass(frozen=True)
class ReaperPlatformPolicy:
    capabilities: frozenset[str]
    operations: frozenset[str]
    read_only: bool = True

    @classmethod
    def from_file(cls, path: str | Path) -> "ReaperPlatformPolicy":
        document: Any = json.loads(Path(path).read_text(encoding="utf-8"))
        if not isinstance(document, dict) or document.get("contract") != CONTRACT:
            raise ReaperPlatformPolicyError("unsupported Reaper platform contract")
        capabilities = document.get("granted_capabilities")
        operations = document.get("granted_operations")
        if not isinstance(capabilities, list) or not all(isinstance(item, str) for item in capabilities):
            raise ReaperPlatformPolicyError("granted_capabilities must be a string list")
        if not isinstance(operations, list) or not all(isinstance(item, str) for item in operations):
            raise ReaperPlatformPolicyError("granted_operations must be a string list")
        return cls(frozenset(capabilities), frozenset(operations), document.get("read_only") is True)

    def authorize(self, operation: str) -> str:
        if not isinstance(operation, str) or not operation:
            raise ReaperPlatformPolicyError("operation must be a non-empty string")
        capability = _OPERATION_CAPABILITY.get(operation)
        if capability is None:
            raise ReaperPlatformPolicyError(
                f"operation is not in the OPlague inspection profile: {operation}"
            )
        if self.read_only and operation in _FORBIDDEN_INSPECTION_OPS:
            raise ReaperPlatformPolicyError(f"mutating operation is denied: {operation}")
        if operation not in self.operations or capability not in self.capabilities:
            raise ReaperPlatformPolicyError(f"capability not granted for operation: {operation}")
        return capability
