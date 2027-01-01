#!/usr/bin/env python3
"""Reference implementation of the DAKEXE 1.0 executable container."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

MAGIC = b"DAKEXE\r\n"
WASM_V1 = b"\x00asm\x01\x00\x00\x00"
HEADER = struct.Struct("<8sHHIIIIIQQQQ32s")
HEADER_SIZE = 96
MAX_MANIFEST = 1_048_576
MAX_PAYLOAD = 536_870_912
MAX_FILE = HEADER_SIZE + MAX_MANIFEST + 7 + MAX_PAYLOAD
TARGET = "wasm32-wasip1"
ABI = "dak-wasi-v1"
ALLOWED_MANIFEST_KEYS = {
    "schema", "name", "version", "target", "abi", "entrypoint",
    "capabilities", "minimum_runtime",
}


class DakError(ValueError):
    """Invalid or unsupported DAK executable."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise DakError(f"duplicate manifest key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise DakError(f"invalid JSON constant: {value}")


def parse_manifest(raw: bytes) -> dict[str, Any]:
    try:
        value = json.loads(
            raw.decode("utf-8"),
            object_pairs_hook=_unique_object,
            parse_constant=_reject_constant,
        )
    except (UnicodeError, json.JSONDecodeError) as exc:
        raise DakError(f"manifest is not valid UTF-8 JSON: {exc}") from exc
    if not isinstance(value, dict):
        raise DakError("manifest must be a JSON object")
    extra = set(value) - ALLOWED_MANIFEST_KEYS
    if extra:
        raise DakError(f"unknown manifest keys: {', '.join(sorted(extra))}")
    required = {"schema", "name", "version", "target", "abi", "entrypoint", "capabilities"}
    missing = required - set(value)
    if missing:
        raise DakError(f"missing manifest keys: {', '.join(sorted(missing))}")
    if value["schema"] != "dak.manifest.v1":
        raise DakError("unsupported manifest schema")
    if value["target"] != TARGET or value["abi"] != ABI:
        raise DakError("unsupported target or ABI")
    if value["entrypoint"] != "_start":
        raise DakError("v1 entrypoint must be _start")
    name = value["name"]
    version = value["version"]
    if not isinstance(name, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]{0,127}", name):
        raise DakError("manifest name is invalid")
    if not isinstance(version, str) or not version or len(version) > 64:
        raise DakError("manifest version is invalid")
    caps = value["capabilities"]
    if not isinstance(caps, list) or any(not isinstance(x, str) or not x or len(x) > 128 for x in caps):
        raise DakError("capabilities must be an array of non-empty strings")
    if len(set(caps)) != len(caps):
        raise DakError("capabilities must be unique")
    if "minimum_runtime" in value and (not isinstance(value["minimum_runtime"], str) or not value["minimum_runtime"]):
        raise DakError("minimum_runtime must be a non-empty string")
    return value


def _read_module(path: Path) -> bytes:
    size = path.stat().st_size
    if not 8 <= size <= MAX_PAYLOAD:
        raise DakError("WASM module size is outside v1 limits")
    data = path.read_bytes()
    if len(data) != size or not data.startswith(WASM_V1):
        raise DakError("payload is not a complete WebAssembly 1.0 core module")
    return data


def _same_file(a: Path, b: Path) -> bool:
    try:
        return a.resolve() == b.resolve() or (a.exists() and b.exists() and os.path.samefile(a, b))
    except OSError:
        return a.resolve() == b.resolve()


def _atomic_write(path: Path, data: bytes, force: bool) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and not force:
        raise FileExistsError(f"refusing to overwrite {path}; pass --force")
    fd, temp_name = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        if path.exists() and not force:
            raise FileExistsError(f"refusing to overwrite {path}; pass --force")
        os.replace(temp_name, path)
    except Exception:
        try:
            os.unlink(temp_name)
        except OSError:
            pass
        raise


def pack(manifest_path: Path, module_path: Path, output_path: Path, force: bool = False) -> dict[str, Any]:
    if _same_file(output_path, manifest_path) or _same_file(output_path, module_path):
        raise DakError("manifest, module and output must be distinct files")
    manifest_raw = manifest_path.read_bytes()
    if not 0 < len(manifest_raw) <= MAX_MANIFEST:
        raise DakError("manifest size is outside v1 limits")
    parse_manifest(manifest_raw)
    payload = _read_module(module_path)
    payload_offset = (HEADER_SIZE + len(manifest_raw) + 7) & ~7
    digest = hashlib.sha256(payload).digest()
    header = HEADER.pack(
        MAGIC, 1, 0, HEADER_SIZE, 0, 1, 1, 0,
        HEADER_SIZE, len(manifest_raw), payload_offset, len(payload), digest,
    )
    data = header + manifest_raw + (b"\x00" * (payload_offset - HEADER_SIZE - len(manifest_raw))) + payload
    _atomic_write(output_path, data, force)
    return verify(output_path)


def verify(path: Path) -> dict[str, Any]:
    size = path.stat().st_size
    if size < HEADER_SIZE or size > MAX_FILE:
        raise DakError("file size is outside DAKEXE v1 limits")
    data = path.read_bytes()
    fields = HEADER.unpack_from(data)
    (magic, major, minor, header_size, flags, kind, manifest_format, reserved,
     manifest_offset, manifest_size, payload_offset, payload_size, digest) = fields
    if magic != MAGIC:
        raise DakError("invalid DAKEXE signature")
    if (major, minor) != (1, 0):
        raise DakError(f"unsupported DAKEXE version {major}.{minor}")
    if (header_size, flags, kind, manifest_format, reserved) != (HEADER_SIZE, 0, 1, 1, 0):
        raise DakError("unsupported header fields or non-zero reserved bits")
    if manifest_offset != HEADER_SIZE or not 0 < manifest_size <= MAX_MANIFEST:
        raise DakError("invalid manifest offset or size")
    if not 8 <= payload_size <= MAX_PAYLOAD:
        raise DakError("invalid payload size")
    manifest_end = manifest_offset + manifest_size
    if manifest_end > (1 << 64) - 1 - 7:
        raise DakError("manifest offset overflow")
    expected_payload_offset = (manifest_end + 7) & ~7
    if payload_offset != expected_payload_offset:
        raise DakError("invalid payload alignment or offset")
    payload_end = payload_offset + payload_size
    if payload_end > (1 << 64) - 1 or payload_end != size:
        raise DakError("payload bounds do not match file length")
    if any(data[manifest_end:payload_offset]):
        raise DakError("non-zero alignment padding")
    manifest = parse_manifest(data[manifest_offset:manifest_end])
    payload = data[payload_offset:payload_end]
    if not payload.startswith(WASM_V1):
        raise DakError("payload is not WebAssembly 1.0")
    actual_digest = hashlib.sha256(payload).digest()
    if actual_digest != digest:
        raise DakError("payload SHA-256 mismatch")
    return {
        "format": "DAKEXE", "format_version": "1.0", "name": manifest["name"],
        "version": manifest["version"], "target": TARGET, "abi": ABI,
        "manifest_size": manifest_size, "payload_size": payload_size,
        "payload_sha256": actual_digest.hex(), "verification": "passed",
        "publisher_authentication": "not-established-by-sha256",
    }


def extract(path: Path, output_path: Path, force: bool = False) -> dict[str, Any]:
    if _same_file(path, output_path):
        raise DakError("input and output must be distinct files")
    info = verify(path)
    data = path.read_bytes()
    fields = HEADER.unpack_from(data)
    payload_offset, payload_size = fields[10], fields[11]
    _atomic_write(output_path, data[payload_offset:payload_offset + payload_size], force)
    return info


def run(path: Path, arguments: list[str], wasmtime: str = "wasmtime") -> int:
    verify(path)
    with tempfile.TemporaryDirectory(prefix="dak-exec-") as temp_dir:
        module = Path(temp_dir) / "module.wasm"
        extract(path, module)
        command = [wasmtime, "run", str(module)]
        if arguments:
            command.extend(["--", *arguments])
        # No shell, no implicit directory/network/device grants.
        completed = subprocess.run(command, check=False)
        return int(completed.returncode)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dak-exec", description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    p_pack = sub.add_parser("pack", help="create a .dak executable")
    p_pack.add_argument("--manifest", required=True, type=Path)
    p_pack.add_argument("--module", required=True, type=Path)
    p_pack.add_argument("--out", required=True, type=Path)
    p_pack.add_argument("--force", action="store_true")
    p_verify = sub.add_parser("verify", help="verify a .dak executable")
    p_verify.add_argument("file", type=Path)
    p_inspect = sub.add_parser("inspect", help="inspect a verified .dak executable")
    p_inspect.add_argument("file", type=Path)
    p_extract = sub.add_parser("extract", help="extract the verified WASM module")
    p_extract.add_argument("file", type=Path)
    p_extract.add_argument("output", type=Path)
    p_extract.add_argument("--force", action="store_true")
    p_run = sub.add_parser("run", help="run the WASI module via Wasmtime")
    p_run.add_argument("file", type=Path)
    p_run.add_argument("--wasmtime", default="wasmtime")
    p_run.add_argument("args", nargs=argparse.REMAINDER)
    args = parser.parse_args(argv)
    try:
        if args.command == "pack":
            result = pack(args.manifest, args.module, args.out, args.force)
        elif args.command in ("verify", "inspect"):
            result = verify(args.file)
        elif args.command == "extract":
            result = extract(args.file, args.output, args.force)
        else:
            run_args = args.args[1:] if args.args[:1] == ["--"] else args.args
            return run(args.file, run_args, args.wasmtime)
        print(json.dumps(result, indent=2, sort_keys=True))
        return 0
    except (DakError, OSError, ValueError, struct.error, subprocess.SubprocessError) as exc:
        print(f"dak-exec: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
