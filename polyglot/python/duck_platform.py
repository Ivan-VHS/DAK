"""Small ctypes binding for Duck's versioned user-space module ABI.

The binding does not load plugins or grant capabilities. It only submits a
bounded descriptor to the native validator supplied by the application.
"""
from __future__ import annotations

import ctypes
import os
from pathlib import Path
from typing import Optional

ABI_VERSION = 2
MODULE_HOSTED = 1 << 0
MODULE_FREESTANDING = 1 << 1


class ModuleV2(ctypes.Structure):
    _fields_ = [
        ("abi_version", ctypes.c_uint32),
        ("struct_size", ctypes.c_uint32),
        ("module_id_utf8", ctypes.c_char_p),
        ("module_id_bytes", ctypes.c_uint32),
        ("module_version_utf8", ctypes.c_char_p),
        ("module_version_bytes", ctypes.c_uint32),
        ("required_capabilities", ctypes.c_uint64),
        ("optional_capabilities", ctypes.c_uint64),
        ("flags", ctypes.c_uint32),
        ("reserved", ctypes.c_uint32),
    ]


class NativePlatform:
    def __init__(self, library_path: Optional[str] = None) -> None:
        candidate = library_path or os.environ.get("DUCK_POLYGLOT_LIBRARY")
        if not candidate:
            native_dir = os.environ.get("VHS_POLYGLOT_NATIVE_DIR")
            if native_dir:
                names = ("vhs_polyglot.dll", "libvhs_polyglot.dylib", "libvhs_polyglot.so")
                found = next((Path(native_dir) / name for name in names
                              if (Path(native_dir) / name).exists()), None)
                candidate = str(found) if found else None
        if not candidate:
            raise RuntimeError("set DUCK_POLYGLOT_LIBRARY to the built vhs_polyglot library")

        self._library = ctypes.CDLL(candidate)
        self._library.duck_platform_abi_version.argtypes = []
        self._library.duck_platform_abi_version.restype = ctypes.c_uint32
        self._library.duck_platform_validate_module_v2.argtypes = [ctypes.POINTER(ModuleV2)]
        self._library.duck_platform_validate_module_v2.restype = ctypes.c_int32
        self._library.duck_platform_authorize_module_v2.argtypes = [
            ctypes.POINTER(ModuleV2), ctypes.c_uint64, ctypes.POINTER(ctypes.c_uint64)
        ]
        self._library.duck_platform_authorize_module_v2.restype = ctypes.c_int32

        actual = self._library.duck_platform_abi_version()
        if actual != ABI_VERSION:
            raise RuntimeError(f"Duck platform ABI mismatch: expected {ABI_VERSION}, got {actual}")

    @staticmethod
    def _mask(value: int, field: str) -> int:
        if isinstance(value, bool) or not isinstance(value, int):
            raise TypeError(f"{field} must be an integer")
        if value < 0 or value > 0xFFFFFFFFFFFFFFFF:
            raise ValueError(f"{field} must fit in uint64")
        return value

    @staticmethod
    def _encode(value: str, field: str, maximum: int) -> bytes:
        if not isinstance(value, str):
            raise TypeError(f"{field} must be a string")
        encoded = value.encode("ascii", errors="strict")
        if not encoded or len(encoded) > maximum:
            raise ValueError(f"{field} length must be between 1 and {maximum} bytes")
        return encoded

    def validate_module(self, module_id: str, version: str,
                        required: int = 0, optional: int = 0,
                        flags: int = MODULE_HOSTED) -> int:
        module_id_bytes = self._encode(module_id, "module_id", 128)
        version_bytes = self._encode(version, "version", 64)
        required = self._mask(required, "required")
        optional = self._mask(optional, "optional")
        # Keep the encoded buffers alive until the native call returns.
        descriptor = ModuleV2(
            ABI_VERSION, ctypes.sizeof(ModuleV2),
            module_id_bytes, len(module_id_bytes),
            version_bytes, len(version_bytes),
            required, optional, flags, 0,
        )
        return int(self._library.duck_platform_validate_module_v2(ctypes.byref(descriptor)))

    def authorize_module(self, module_id: str, version: str,
                         required: int, optional: int,
                         granted: int, flags: int = MODULE_HOSTED) -> tuple[int, int]:
        module_id_bytes = self._encode(module_id, "module_id", 128)
        version_bytes = self._encode(version, "version", 64)
        required = self._mask(required, "required")
        optional = self._mask(optional, "optional")
        granted = self._mask(granted, "granted")
        descriptor = ModuleV2(
            ABI_VERSION, ctypes.sizeof(ModuleV2),
            module_id_bytes, len(module_id_bytes),
            version_bytes, len(version_bytes),
            required, optional, flags, 0,
        )
        enabled = ctypes.c_uint64(0)
        status = self._library.duck_platform_authorize_module_v2(
            ctypes.byref(descriptor), granted, ctypes.byref(enabled)
        )
        return int(status), int(enabled.value)
