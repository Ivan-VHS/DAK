"""Illidia: local game library and explicit executable launcher for DAK."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shlex
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from tools.compat.dak.compat.bridge import (
    DAKBridgeError,
    build_launch_plan as build_bridge_launch_plan,
    detect_runtimes as detect_bridge_runtimes,
)
from .illidia_engine import (
    GameWeaveError,
    build_compat_dna,
    build_compatibility_ledger,
    build_gameweave_plan,
    clean_shader_vault,
    framepulse_report,
    host_capabilities,
    inspect_capsule,
    rollback_capsule_metadata,
    runtime_fingerprint,
    snapshot_capsule,
    write_runtime_lock,
)

LIBRARY_SCHEMA = "dak.illidia-library.v1"
LAUNCH_SCHEMA = "dak.illidia-launch.v1"
MAX_LIBRARY_BYTES = 8 * 1024 * 1024
MAX_ARGUMENTS = 64
MAX_ARGUMENT_BYTES = 4096
MAX_EXECUTABLE_BYTES = 8 * 1024 * 1024 * 1024

_MACHINE_NAMES = {
    0x014C: "x86", 0x8664: "x86_64", 0x01C0: "arm", 0x01C4: "armv7",
    0xAA64: "aarch64", 3: "x86", 8: "mips", 20: "ppc", 21: "ppc64",
    40: "arm", 62: "x86_64", 183: "aarch64", 243: "riscv64",
}
_ARCH_ALIASES = {
    "amd64": "x86_64", "x64": "x86_64", "x86_64": "x86_64",
    "i386": "x86", "i486": "x86", "i586": "x86", "i686": "x86", "x86": "x86",
    "arm64": "aarch64", "aarch64": "aarch64", "armv7l": "armv7", "armv7": "armv7",
}


class IllidiaError(ValueError):
    """An Illidia library, executable, runtime, or launch boundary was rejected."""


def _now() -> str:
    return datetime.now(timezone.utc).isoformat()


def _host_architecture() -> str:
    machine = platform.machine().lower()
    return _ARCH_ALIASES.get(machine, machine.replace("-", "_"))


def _host_os() -> str:
    name = platform.system().lower()
    return "windows" if name == "windows" else "macos" if name == "darwin" else name


def _read_executable_header(path: Path) -> dict[str, Any]:
    try:
        with path.open("rb") as stream:
            prefix = stream.read(64)
            if prefix[:2] == b"MZ":
                if len(prefix) < 64:
                    raise IllidiaError("truncated DOS executable header")
                pe_offset = struct.unpack_from("<I", prefix, 0x3C)[0]
                if pe_offset < 64 or pe_offset > 1024 * 1024:
                    raise IllidiaError("PE header offset is outside the accepted range")
                stream.seek(pe_offset)
                header = stream.read(26)
                if len(header) < 26 or header[:4] != b"PE\x00\x00":
                    raise IllidiaError("valid PE signature was not found")
                machine = struct.unpack_from("<H", header, 4)[0]
                optional_magic = struct.unpack_from("<H", header, 24)[0]
                if optional_magic not in {0x10B, 0x20B}:
                    raise IllidiaError("unsupported PE optional-header format")
                architecture = _MACHINE_NAMES.get(machine)
                if architecture is None:
                    raise IllidiaError(f"unsupported PE machine type: 0x{machine:04x}")
                return {
                    "format": "PE32" if optional_magic == 0x10B else "PE32+",
                    "architecture": architecture,
                    "machine": f"0x{machine:04x}",
                }

            if prefix[:4] == b"\x7fELF":
                if len(prefix) < 20:
                    raise IllidiaError("truncated ELF header")
                elf_class, byte_order = prefix[4], prefix[5]
                if elf_class not in {1, 2} or byte_order not in {1, 2}:
                    raise IllidiaError("unsupported ELF class or byte order")
                endian = "<" if byte_order == 1 else ">"
                elf_type = struct.unpack_from(endian + "H", prefix, 16)[0]
                machine = struct.unpack_from(endian + "H", prefix, 18)[0]
                if elf_type not in {2, 3}:
                    raise IllidiaError("ELF file is not an executable or shared-object entry point")
                architecture = _MACHINE_NAMES.get(machine)
                if architecture is None:
                    raise IllidiaError(f"unsupported ELF machine type: {machine}")
                return {
                    "format": "ELF64" if elf_class == 2 else "ELF32",
                    "architecture": architecture,
                    "machine": str(machine),
                }
    except OSError as error:
        raise IllidiaError(f"cannot read executable header: {error}") from error
    raise IllidiaError("file is neither a supported Windows PE nor Linux ELF executable")


def inspect_executable(value: str | Path) -> dict[str, Any]:
    candidate = Path(value).expanduser()
    try:
        resolved = candidate.resolve(strict=True)
        metadata = resolved.stat()
    except OSError as error:
        raise IllidiaError(f"executable does not exist: {candidate}: {error}") from error
    if not stat.S_ISREG(metadata.st_mode):
        raise IllidiaError("executable must resolve to a regular file")
    if metadata.st_size <= 0 or metadata.st_size > MAX_EXECUTABLE_BYTES:
        raise IllidiaError("executable size is outside the supported range")
    report = _read_executable_header(resolved)
    report.update({
        "path": str(resolved),
        "file_size_bytes": metadata.st_size,
        "executable_bit": bool(metadata.st_mode & 0o111),
    })
    return report


def sha256_file(path: str | Path) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def default_library_path() -> Path:
    data_home = os.environ.get("XDG_DATA_HOME")
    root = Path(data_home).expanduser() if data_home and Path(data_home).is_absolute() else Path.home() / ".local" / "share"
    return root / "DAK" / "Illidia" / "library.v1.json"


def _validate_arguments(arguments: list[str]) -> list[str]:
    if not isinstance(arguments, list) or len(arguments) > MAX_ARGUMENTS:
        raise IllidiaError(f"arguments must be a list with at most {MAX_ARGUMENTS} entries")
    clean: list[str] = []
    for index, argument in enumerate(arguments):
        if not isinstance(argument, str) or "\x00" in argument:
            raise IllidiaError(f"argument {index} must be NUL-free text")
        if len(argument.encode("utf-8")) > MAX_ARGUMENT_BYTES:
            raise IllidiaError(f"argument {index} exceeds {MAX_ARGUMENT_BYTES} UTF-8 bytes")
        clean.append(argument)
    return clean


def _empty_library() -> dict[str, Any]:
    return {"schema": LIBRARY_SCHEMA, "games": []}


def load_library(library_path: str | Path | None = None) -> dict[str, Any]:
    path = Path(library_path).expanduser() if library_path is not None else default_library_path()
    if not path.exists():
        return _empty_library()
    if path.is_symlink() or not path.is_file() or path.stat().st_size > MAX_LIBRARY_BYTES:
        raise IllidiaError("Illidia library must be a bounded regular file, not a symlink")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise IllidiaError(f"cannot read Illidia library: {error}") from error
    if not isinstance(payload, dict) or payload.get("schema") != LIBRARY_SCHEMA:
        raise IllidiaError(f"unsupported Illidia library schema; expected {LIBRARY_SCHEMA}")
    games = payload.get("games")
    if not isinstance(games, list):
        raise IllidiaError("Illidia library games field must be an array")
    seen: set[str] = set()
    for game in games:
        if not isinstance(game, dict):
            raise IllidiaError("Illidia library contains a malformed game record")
        game_id = game.get("id")
        if not isinstance(game_id, str) or not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,47}", game_id):
            raise IllidiaError("Illidia library contains an invalid game ID")
        if game_id in seen:
            raise IllidiaError(f"Illidia library contains a duplicate game ID: {game_id}")
        seen.add(game_id)
    return payload


def save_library(payload: dict[str, Any], library_path: str | Path | None = None) -> Path:
    if not isinstance(payload, dict) or payload.get("schema") != LIBRARY_SCHEMA:
        raise IllidiaError("refusing to save an unsupported Illidia library")
    path = Path(library_path).expanduser() if library_path is not None else default_library_path()
    directory = path.parent
    if directory.exists() and directory.is_symlink():
        raise IllidiaError("Illidia data directory must not be a symlink")
    directory.mkdir(parents=True, exist_ok=True)
    if path.exists() and path.is_symlink():
        raise IllidiaError("Illidia library file must not be a symlink")
    encoded = json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False) + "\n"
    descriptor, temporary_name = tempfile.mkstemp(prefix=".illidia-", suffix=".tmp", dir=directory)
    temporary = Path(temporary_name)
    try:
        if os.name != "nt":
            os.fchmod(descriptor, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        if os.name != "nt":
            directory_fd = os.open(directory, os.O_RDONLY)
            try:
                os.fsync(directory_fd)
            finally:
                os.close(directory_fd)
    except OSError as error:
        temporary.unlink(missing_ok=True)
        raise IllidiaError(f"cannot commit Illidia library: {error}") from error
    return path


def _slug(name: str) -> str:
    value = re.sub(r"[^a-z0-9]+", "-", name.casefold()).strip("-")
    return (value or "game")[:48].rstrip("-") or "game"


def add_game(
    executable: str | Path, *, name: str | None = None, backend: str = "auto",
    bottle: str | None = None, arguments: list[str] | None = None,
    library_path: str | Path | None = None,
) -> dict[str, Any]:
    if backend not in {"auto", "wine", "proton", "crossover", "bottles"}:
        raise IllidiaError("backend must be auto, wine, proton, crossover, or bottles")
    info = inspect_executable(executable)
    display_name = (name or Path(info["path"]).stem).strip()
    if not display_name or len(display_name) > 128 or any(ord(c) < 32 for c in display_name):
        raise IllidiaError("game name must contain 1 to 128 printable characters")
    if bottle is not None and not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 ._-]{0,63}", bottle):
        raise IllidiaError("bottle name must be a simple 1..64 character label")
    args = _validate_arguments(arguments or [])
    library = load_library(library_path)
    base_id = _slug(display_name)
    existing = {item["id"] for item in library["games"]}
    game_id, suffix = base_id, 2
    while game_id in existing:
        tail = f"-{suffix}"
        game_id = base_id[:48 - len(tail)].rstrip("-") + tail
        suffix += 1
    record = {
        "id": game_id, "name": display_name, "executable": info["path"],
        "format": info["format"], "architecture": info["architecture"],
        "backend": backend, "bottle": bottle, "arguments": args,
        "added_at": _now(), "last_launched_at": None, "last_exit_code": None,
        "sha256": sha256_file(info["path"]), "approved_sha256": None,
        "approved_plan_sha256": None,
    }
    library["games"].append(record)
    save_library(library, library_path)
    return record


def list_games(library_path: str | Path | None = None) -> list[dict[str, Any]]:
    return [dict(game) for game in load_library(library_path)["games"]]


def get_game(game_id: str, library_path: str | Path | None = None) -> dict[str, Any]:
    for game in load_library(library_path)["games"]:
        if game["id"] == game_id:
            return game
    raise IllidiaError(f"game ID is not in the Illidia library: {game_id}")


def inspect_game(game_id: str, library_path: str | Path | None = None) -> dict[str, Any]:
    record = get_game(game_id, library_path)
    current = inspect_executable(record["executable"])
    digest = sha256_file(current["path"])
    approved = record.get("approved_sha256")
    trust = "approval-required" if approved is None else "executable-changed" if approved != digest else "approved-digest"
    return {
        "schema": "dak.illidia-inspection.v1", "game": record,
        "current_executable": current, "sha256": digest, "trust": trust,
        "host_os": _host_os(), "host_architecture": _host_architecture(),
    }


def remove_game(game_id: str, library_path: str | Path | None = None) -> None:
    library = load_library(library_path)
    updated = [game for game in library["games"] if game["id"] != game_id]
    if len(updated) == len(library["games"]):
        raise IllidiaError(f"game ID is not in the Illidia library: {game_id}")
    library["games"] = updated
    save_library(library, library_path)


def _steam_roots(home: Path, environ: dict[str, str]) -> list[Path]:
    roots = [Path(value).expanduser() for value in (environ.get("STEAM_DIR"), environ.get("STEAM_PATH")) if value]
    roots.extend([
        home / ".steam" / "steam",
        home / ".local" / "share" / "Steam",
        home / ".var" / "app" / "com.valvesoftware.Steam" / ".local" / "share" / "Steam",
    ])
    unique: list[Path] = []
    seen: set[str] = set()
    for root in roots:
        if root.is_dir() and str(root) not in seen:
            seen.add(str(root))
            unique.append(root)
    return unique


def detect_runtimes() -> dict[str, Any]:
    """Read local DuckBridge runtime inventory; never start or install a runtime."""
    inventory = detect_bridge_runtimes()
    runtimes = []
    for runtime in inventory["runtimes"]:
        runtimes.append({
            "id": runtime["id"],
            "available": runtime["available"],
            "command": runtime["command"],
            "note": runtime["note"],
            "formats": runtime["formats"],
        })
    return {
        "schema": "dak.illidia-runtime-inventory.v1",
        "host_os": _host_os(),
        "host_architecture": _host_architecture(),
        "runtimes": runtimes,
        "runtime_installation_performed": False,
        "runtime_processes_started": False,
        "discovery_performed_network_access": False,
    }



def _gameweave_context(
    game_id: str, *, backend: str | None = None, bottle: str | None = None,
    extra_arguments: list[str] | None = None,
    library_path: str | Path | None = None,
) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any], dict[str, Any], dict[str, Any]]:
    """Build a read-only execution graph over the canonical DuckBridge planner."""
    record = get_game(game_id, library_path)
    binary = inspect_executable(record["executable"])
    binary["sha256"] = sha256_file(binary["path"])
    host = host_capabilities(
        platform_name=_host_os(), architecture=_host_architecture(),
    )
    runtimes = detect_runtimes()
    arguments = _validate_arguments(
        list(record.get("arguments", [])) + list(extra_arguments or [])
    )
    selected = backend or record.get("backend", "auto")
    selected_bottle = bottle or record.get("bottle")
    compatibility_root = (
        Path(library_path).expanduser() if library_path is not None
        else default_library_path()
    ).parent / "compatdata" / game_id
    target = Path(binary["path"])

    if binary["format"].startswith("PE") and _host_os() == "windows":
        compatible = binary["architecture"] == _host_architecture() or (
            binary["architecture"] == "x86" and _host_architecture() == "x86_64"
        )
        bridge_plan = {
            "status": "ready" if compatible and selected in {"auto", "native"} else "unsupported",
            "backend": "native" if compatible and selected in {"auto", "native"} else None,
            "argv": [str(target), *arguments] if compatible and selected in {"auto", "native"} else [],
            "environment": {},
            "required_configuration": [],
            "warnings": ["Windows host loader selected; no gameplay compatibility test was performed."],
        }
    elif binary["format"].startswith("ELF") and selected == "native":
        compatible = _host_os() == "linux" and binary["architecture"] == _host_architecture()
        executable_bit = bool(binary.get("executable_bit"))
        ready = compatible and executable_bit
        bridge_plan = {
            "status": "ready" if ready else "unsupported",
            "backend": "native" if ready else None,
            "argv": [str(target), *arguments] if ready else [],
            "environment": {},
            "required_configuration": [],
            "warnings": [] if ready else ["ELF architecture does not match host, the host is not Linux, or the existing execute bit is missing."],
        }
    elif binary["format"].startswith("PE") and _host_os() == "windows":
        bridge_plan = {
            "status": "unsupported", "backend": None, "argv": [],
            "environment": {}, "required_configuration": [],
            "warnings": ["Selected backend is not available for native Windows PE execution."],
        }
    else:
        try:
            bridge_plan = build_bridge_launch_plan(
                target,
                purpose="game",
                backend=selected,
                bottle=selected_bottle,
                compat_data=compatibility_root,
                wine_prefix=compatibility_root,
                arguments=arguments,
            )
        except DAKBridgeError as error:
            raise IllidiaError(f"DuckBridge could not build a GameWeave plan: {error}") from error

    plan = build_gameweave_plan(game_id, binary, runtimes, host, bridge_plan)
    dna = build_compat_dna(binary, runtimes, host, bridge_plan)
    ledger = build_compatibility_ledger(game_id, dna, plan)
    plan["compat_dna"] = dna
    plan["compatibility_ledger"] = ledger
    return binary, runtimes, host, bridge_plan, plan


def plan_game(
    game_id: str, *, backend: str | None = None, bottle: str | None = None,
    extra_arguments: list[str] | None = None,
    library_path: str | Path | None = None,
) -> dict[str, Any]:
    """Return a dry-run GameWeave graph; does not create prefixes or start processes."""
    try:
        return _gameweave_context(
            game_id, backend=backend, bottle=bottle,
            extra_arguments=extra_arguments, library_path=library_path,
        )[4]
    except GameWeaveError as error:
        raise IllidiaError(f"GameWeave rejected the plan: {error}") from error


def explain_game(game_id: str, library_path: str | Path | None = None) -> dict[str, Any]:
    plan = plan_game(game_id, library_path=library_path)
    return {
        "schema": "dak.illidia-gameweave-explanation.v1",
        "game_id": game_id,
        "status": plan["status"],
        "backend": plan.get("backend"),
        "plan_digest": plan["plan_digest"],
        "graph": plan["graph"],
        "explanation": plan["explanation"],
        "required_configuration": plan["launch"]["required_configuration"],
        "warnings": plan["launch"]["warnings"],
        "execution_started": False,
    }


def compatibility_game(game_id: str, library_path: str | Path | None = None) -> dict[str, Any]:
    plan = plan_game(game_id, library_path=library_path)
    return {
        "schema": "dak.illidia-compatibility-report.v1",
        "game_id": game_id,
        "compat_dna": plan["compat_dna"],
        "ledger": plan["compatibility_ledger"],
        "overall": "NOT_VERIFIED",
        "gameplay_verified": False,
    }


def diagnose_game(game_id: str, library_path: str | Path | None = None) -> dict[str, Any]:
    binary, runtimes, host, bridge_plan, plan = _gameweave_context(
        game_id, library_path=library_path,
    )
    inspection = inspect_game(game_id, library_path)
    return {
        "schema": "dak.illidia-diagnostic.v1",
        "game_id": game_id,
        "binary": binary,
        "host_capabilities": host,
        "runtime_inventory": runtimes,
        "trust": inspection["trust"],
        "bridge_plan": bridge_plan,
        "gameweave": plan,
        "kernel_capabilities": {
            "game_sync": "specified-not-integrated",
            "game_qos": "specified-not-integrated",
            "game_ipc": "specified-not-integrated",
            "gpu_submission": "not-implemented",
        },
        "processes_started": False,
        "system_settings_changed": False,
    }


def report_game(
    game_id: str, *, redact: bool = False,
    library_path: str | Path | None = None,
) -> dict[str, Any]:
    report = diagnose_game(game_id, library_path)
    if redact:
        report["binary"]["path"] = Path(report["binary"]["path"]).name
        report["gameweave"]["binary"]["path"] = Path(
            report["gameweave"]["binary"]["path"]
        ).name
        report["gameweave"]["launch"]["argv"] = [
            Path(item).name if index == 0 and Path(item).is_absolute() else item
            for index, item in enumerate(report["gameweave"]["launch"]["argv"])
        ]
        report["host_capabilities"].pop("gpu_devices", None)
    report["schema"] = "dak.illidia-support-report.v1"
    report["redacted"] = redact
    return report


def _illidia_data_root(library_path: str | Path | None) -> Path:
    return (
        Path(library_path).expanduser() if library_path is not None
        else default_library_path()
    ).parent


def capsule_operation(
    action: str, game_id: str, *, snapshot_id: str | None = None,
    library_path: str | Path | None = None,
) -> dict[str, Any]:
    data_root = _illidia_data_root(library_path)
    if action == "init":
        plan = plan_game(game_id, library_path=library_path)
        lock = write_runtime_lock(data_root, game_id, plan)
        return {
            "schema": "dak.illidia-capsule-init.v1",
            "game_id": game_id,
            "initialized": True,
            "plan_digest": lock["plan_digest"],
            "scope": lock["scope"],
            "external_prefix_snapshot_included": False,
        }
    if action == "inspect":
        return inspect_capsule(data_root, game_id)
    if action == "snapshot":
        return snapshot_capsule(data_root, game_id)
    if action == "rollback":
        if snapshot_id is None:
            raise IllidiaError("capsule rollback requires --snapshot")
        return rollback_capsule_metadata(data_root, game_id, snapshot_id)
    raise IllidiaError(f"unknown capsule action: {action}")


def shader_cache_operation(
    action: str, game_id: str, library_path: str | Path | None = None,
) -> dict[str, Any]:
    data_root = _illidia_data_root(library_path)
    if action == "status":
        from .illidia_engine import shader_vault_status
        return shader_vault_status(data_root, game_id)
    if action == "clean":
        return clean_shader_vault(data_root, game_id)
    raise IllidiaError(f"unknown shader cache action: {action}")


def load_frame_time_samples(path: str | Path) -> list[float]:
    source = Path(path).expanduser()
    if source.is_symlink() or not source.is_file() or source.stat().st_size > 4 * 1024 * 1024:
        raise IllidiaError("frame-time input must be a regular non-symlink file no larger than 4 MiB")
    try:
        payload = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise IllidiaError(f"cannot read frame-time samples: {error}") from error
    values = payload.get("frame_times_ms") if isinstance(payload, dict) else payload
    if not isinstance(values, list):
        raise IllidiaError("frame-time JSON must be an array or contain frame_times_ms")
    return values


def _compatibility_directory(game_id: str, library_path: str | Path | None) -> Path:
    root = (Path(library_path).expanduser() if library_path is not None else default_library_path()).parent / "compatdata"
    if root.exists() and root.is_symlink():
        raise IllidiaError("Illidia compatibility-data root must not be a symlink")
    root.mkdir(parents=True, exist_ok=True)
    target = root / game_id
    if target.exists() and target.is_symlink():
        raise IllidiaError("per-game compatibility directory must not be a symlink")
    target.mkdir(mode=0o700, exist_ok=True)
    return target.resolve()


def _launch_plan(
    record: dict[str, Any], *, backend_override: str | None = None,
    bottle_override: str | None = None, extra_arguments: list[str] | None = None,
    library_path: str | Path | None = None,
) -> tuple[list[str], dict[str, str], str, str | None]:
    info = inspect_executable(record["executable"])
    executable = Path(info["path"])
    arguments = _validate_arguments(list(record.get("arguments", [])) + list(extra_arguments or []))
    backend = backend_override or record.get("backend", "auto")
    bottle = bottle_override or record.get("bottle")

    if info["format"].startswith("PE") and _host_os() == "windows":
        if info["architecture"] != _host_architecture() and not (
            info["architecture"] == "x86" and _host_architecture() == "x86_64"
        ):
            raise IllidiaError("PE architecture does not match the Windows host")
        if backend not in {"auto", "native"}:
            raise IllidiaError("Windows launches PE files natively; compatibility backends are Linux-only")
        return [str(executable), *arguments], dict(os.environ), "native", None

    if info["format"].startswith("ELF") and _host_os() != "linux":
        raise IllidiaError("Linux ELF launch is currently supported only on Linux hosts")

    if info["format"].startswith("PE") and _host_os() != "linux":
        raise IllidiaError("Windows PE launch is supported natively on Windows or through Wine-compatible runtimes on Linux")

    if info["format"].startswith("ELF") and backend not in {"auto", "native"}:
        raise IllidiaError("Linux ELF applications use auto or native launch; PE compatibility backends do not apply")
    if info["format"].startswith("PE") and backend == "native":
        raise IllidiaError("the native backend is not available for Windows PE files on Linux")

    if backend == "native":
        if not info["format"].startswith("ELF"):
            raise IllidiaError("the native backend is reserved for Linux ELF applications")
        if info["architecture"] != _host_architecture():
            raise IllidiaError(
                f"ELF architecture {info['architecture']} does not match host {_host_architecture()}"
            )
        if os.name != "nt" and not os.access(executable, os.X_OK):
            raise IllidiaError(f"ELF executable lacks execute permission: {executable}; use chmod +x explicitly")
        return [str(executable), *arguments], dict(os.environ), "native", None

    compat_data: str | None = None
    try:
        plan = build_bridge_launch_plan(
            executable,
            purpose="game",
            backend=backend,
            bottle=bottle,
            arguments=arguments,
        )
    except DAKBridgeError as error:
        raise IllidiaError(f"DuckBridge rejected the launch request: {error}") from error
    selected_backend = plan.get("backend")
    if plan.get("status") == "needs_configuration" and selected_backend == "proton":
        compat_data = str(_compatibility_directory(record["id"], library_path))
        try:
            plan = build_bridge_launch_plan(
                executable,
                purpose="game",
                backend="proton",
                bottle=bottle,
                compat_data=compat_data,
                arguments=arguments,
            )
        except DAKBridgeError as error:
            raise IllidiaError(f"DuckBridge rejected the Proton launch request: {error}") from error
    elif plan.get("status") == "ready" and selected_backend == "wine":
        compat_data = str(_compatibility_directory(record["id"], library_path))
        try:
            plan = build_bridge_launch_plan(
                executable,
                purpose="game",
                backend="wine",
                bottle=bottle,
                wine_prefix=compat_data,
                arguments=arguments,
            )
        except DAKBridgeError as error:
            raise IllidiaError(f"DuckBridge rejected the Wine launch request: {error}") from error

    if plan.get("status") != "ready" or not plan.get("argv"):
        details = "; ".join(plan.get("warnings", [])) or plan.get("status", "no launch plan")
        configuration = plan.get("required_configuration") or []
        if configuration:
            details += f"; required configuration: {', '.join(configuration)}"
        raise IllidiaError(f"DuckBridge could not prepare this game launch: {details}")

    environment = dict(os.environ)
    environment.update(plan.get("environment", {}))
    return list(plan["argv"]), environment, str(plan["backend"]), compat_data


def launch_game(
    game_id: str, *, confirm_unverified: bool = False, wait: bool = False,
    backend: str | None = None, bottle: str | None = None,
    extra_arguments: list[str] | None = None, library_path: str | Path | None = None,
    popen: Any = subprocess.Popen,
) -> dict[str, Any]:
    library = load_library(library_path)
    record = next((item for item in library["games"] if item["id"] == game_id), None)
    if record is None:
        raise IllidiaError(f"game ID is not in the Illidia library: {game_id}")

    # The reviewed plan is also the exact argv/environment contract we execute.
    # Do not independently rebuild a second DuckBridge plan after approval.
    gameweave = plan_game(
        game_id, backend=backend, bottle=bottle,
        extra_arguments=extra_arguments, library_path=library_path,
    )
    if gameweave.get("status") != "ready-to-review":
        details = list(gameweave.get("launch", {}).get("warnings", []))
        required = gameweave.get("launch", {}).get("required_configuration", [])
        if required:
            details.append("required configuration: " + ", ".join(required))
        raise IllidiaError(
            "GameWeave could not prepare an executable launch: "
            + ("; ".join(details) or str(gameweave.get("status", "blocked")))
        )

    launch_contract = gameweave.get("launch", {})
    command = launch_contract.get("argv")
    environment_delta = launch_contract.get("environment")
    if not isinstance(command, list) or not command or not all(
        isinstance(value, str) and "\x00" not in value for value in command
    ):
        raise IllidiaError("GameWeave returned an invalid process argument vector")
    if not isinstance(environment_delta, dict) or not all(
        isinstance(key, str) and isinstance(value, str)
        and key and "=" not in key and "\x00" not in key and "\x00" not in value
        for key, value in environment_delta.items()
    ):
        raise IllidiaError("GameWeave returned an invalid process environment")
    selected_backend = gameweave.get("backend")
    if not isinstance(selected_backend, str) or not selected_backend:
        raise IllidiaError("GameWeave did not select an executable backend")

    current_hash = sha256_file(record["executable"])
    planned_hash = gameweave.get("binary", {}).get("sha256")
    if planned_hash != current_hash:
        raise IllidiaError("executable changed while GameWeave was building the launch plan")
    plan_digest = gameweave["plan_digest"]
    approved = (
        record.get("approved_sha256") == current_hash
        and record.get("approved_plan_sha256") == plan_digest
    )
    if not approved and not confirm_unverified:
        raise IllidiaError(
            "first launch or changed executable/runtime plan requires explicit digest approval; "
            "review dak illidia plan and pass --confirm-unverified"
        )
    if sha256_file(record["executable"]) != current_hash:
        raise IllidiaError("executable changed during launch review; inspect it again before retrying")

    compat_data: str | None = None
    if selected_backend in {"wine", "proton"}:
        compat_data = str(_compatibility_directory(game_id, library_path))
        expected_key = "WINEPREFIX" if selected_backend == "wine" else "STEAM_COMPAT_DATA_PATH"
        if environment_delta.get(expected_key) != compat_data:
            raise IllidiaError("approved GameWeave plan does not target Illidia's isolated per-game compatibility directory")

    environment = dict(os.environ)
    environment.update(environment_delta)
    kwargs: dict[str, Any] = {
        "cwd": str(Path(record["executable"]).parent),
        "env": environment,
        "shell": False,
    }
    if os.name == "nt":
        kwargs["creationflags"] = getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0)
    else:
        kwargs["start_new_session"] = True
    try:
        process = popen(list(command), **kwargs)
    except OSError as error:
        raise IllidiaError(f"could not start game process: {error}") from error

    exit_code = process.wait() if wait else None
    record["approved_sha256"] = current_hash
    record["approved_plan_sha256"] = plan_digest
    record["sha256"] = current_hash
    record["last_launched_at"] = _now()
    record["last_exit_code"] = exit_code
    save_library(library, library_path)
    return {
        "schema": LAUNCH_SCHEMA,
        "status": "finished" if wait else "started",
        "game_id": game_id,
        "game_name": record["name"],
        "target": record["executable"],
        "backend": selected_backend,
        "pid": int(process.pid),
        "started_at": record["last_launched_at"],
        "compatibility_data": compat_data,
        "waited_for_exit": wait,
        "exit_code": exit_code,
        "plan_digest": plan_digest,
        "approval_scope": "executable-and-runtime-plan",
        "execution_started": True,
        "shell_used": False,
        "warnings": list(launch_contract.get("warnings", [])) + [
            "Process start does not guarantee graphics, audio, input, network, DRM or anti-cheat compatibility."
        ],
    }


def _repository_root(value: str | Path | None = None) -> Path:
    candidates = [Path(value).expanduser()] if value is not None else []
    candidates.extend([Path.cwd(), Path(__file__).resolve().parents[1]])
    for candidate in candidates:
        try:
            root = candidate.resolve(strict=True)
        except OSError:
            continue
        for parent in (root, *root.parents):
            if (parent / "projects" / "potreby" / "CMakeLists.txt").is_file():
                return parent
    raise IllidiaError("DAK repository root was not found; pass --root with the DAK checkout path")


def _potreby_entry(root: Path) -> dict[str, Any]:
    path = root / "apps" / "potreby" / "illidia-entry.v1.json"
    if path.is_symlink() or not path.is_file() or path.stat().st_size > 64 * 1024:
        raise IllidiaError(f"Potreby Illidia entry is missing or invalid: {path}")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise IllidiaError(f"cannot read Potreby Illidia entry: {error}") from error
    if not isinstance(payload, dict) or payload.get("schema") != "dak.illidia-game-entry.v1":
        raise IllidiaError("Potreby Illidia entry has an unsupported schema")
    source = payload.get("source")
    if (
        payload.get("id") != "potreby"
        or payload.get("name") != "Potreby"
        or not isinstance(source, dict)
        or source.get("repository") != "Ivan-VHS/Potreby"
        or source.get("object_format") != "sha256"
        or not isinstance(source.get("commit"), str)
        or not re.fullmatch(r"[0-9a-f]{64}", source["commit"])
    ):
        raise IllidiaError("Potreby source identity or immutable upstream pin is invalid")
    build = payload.get("build")
    if (
        not isinstance(build, dict)
        or build.get("build_directory") != "build/potreby"
        or build.get("target") != "potreby_native"
        or not isinstance(build.get("executable_candidates"), list)
        or not all(isinstance(item, str) for item in build["executable_candidates"])
    ):
        raise IllidiaError("Potreby build target metadata is invalid")
    return payload


def _find_potreby_binary(root: Path, entry: dict[str, Any]) -> Path | None:
    build_root = root / entry["build"]["build_directory"]
    candidates = [root / value for value in entry["build"]["executable_candidates"]]
    if build_root.is_dir():
        candidates.extend(
            path for path in build_root.rglob("*")
            if path.is_file() and path.name in {"potreby_native", "potreby_native.exe"}
        )
    for candidate in candidates:
        if candidate.is_file() and not candidate.is_symlink():
            try:
                inspect_executable(candidate)
            except IllidiaError:
                continue
            return candidate.resolve()
    return None


def potreby_catalog(root: str | Path | None = None) -> dict[str, Any]:
    repository = _repository_root(root)
    entry = _potreby_entry(repository)
    binary = _find_potreby_binary(repository, entry)
    return {
        "schema": "dak.illidia-catalog.v1", "repository_root": str(repository),
        "game": entry, "state": "ready-to-register" if binary else "needs-build",
        "executable": str(binary) if binary else None, "execution_performed": False,
    }


def register_potreby(root: str | Path | None = None, *, library_path: str | Path | None = None) -> dict[str, Any]:
    repository = _repository_root(root)
    entry = _potreby_entry(repository)
    binary = _find_potreby_binary(repository, entry)
    if binary is None:
        return {
            "schema": "dak.illidia-register-result.v1", "registered": False,
            "state": "needs-build", "game_id": entry["id"],
            "build_command": entry["build"]["commands"],
            "message": "Potreby source is connected; build the native app target before registering the executable.",
        }
    record = add_game(
        binary, name=entry["name"], backend="auto",
        arguments=entry.get("arguments", []), library_path=library_path,
    )
    return {"schema": "dak.illidia-register-result.v1", "registered": True, "state": "registered", "game": record}


def _expected_potreby_build_commands() -> list[list[str]]:
    return [
        [
            "cmake", "-S", ".", "-B", "build/potreby",
            "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=ON",
            "-DDAK_BUILD_NATIVE_MORA=OFF", "-DPOTREBY_BUILD_NATIVE=ON",
        ],
        [
            "cmake", "--build", "build/potreby",
            "--target", "dak_game_engine_tests",
            "dak_potreby_combat_tests", "dak_potreby_round_director_tests",
            "dak_potreby_hyr_ai_tests", "dak_potreby_hyr_engine_tests",
            "potreby_native", "potreby-package", "--parallel", "2",
        ],
        [
            "ctest", "--test-dir", "build/potreby", "--output-on-failure",
            "-R", "dak-potreby|dak-game-engine-core|potreby-native-smoke",
        ],
    ]


def build_potreby(root: str | Path | None = None) -> dict[str, Any]:
    repository = _repository_root(root)
    entry = _potreby_entry(repository)
    commands = entry.get("build", {}).get("commands")
    expected = _expected_potreby_build_commands()
    if commands != expected:
        raise IllidiaError(
            "Potreby build command manifest differs from the reviewed DAK command allowlist; "
            "refusing to execute unreviewed build instructions"
        )
    results: list[dict[str, Any]] = []
    for command in expected:
        try:
            completed = subprocess.run(
                command, cwd=repository, check=False, capture_output=True, text=True,
                timeout=1800, shell=False,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            raise IllidiaError(f"Potreby build command failed to run: {error}") from error
        results.append({
            "command": command, "returncode": completed.returncode,
            "stdout_tail": (completed.stdout or "")[-4000:],
            "stderr_tail": (completed.stderr or "")[-4000:],
        })
        if completed.returncode != 0:
            detail = (completed.stderr or completed.stdout or "")[-2000:]
            raise IllidiaError(f"Potreby build step failed (exit {completed.returncode}): {detail}")
    return {
        "schema": "dak.illidia-build-result.v1", "built": True,
        "target": entry["build"]["target"], "results": results,
        "catalog": potreby_catalog(repository),
    }


def _print(value: Any) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True))


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="illidia",
        description="DAK game library: inspect, register and explicitly launch local PE/ELF files.",
    )
    commands = parser.add_subparsers(dest="action", required=True)
    add = commands.add_parser("add", help="register a local PE or ELF executable")
    add.add_argument("executable", type=Path)
    add.add_argument("--name")
    add.add_argument("--backend", choices=("auto", "wine", "proton", "crossover", "bottles"), default="auto")
    add.add_argument("--bottle")
    add.add_argument("--arg", dest="arguments", action="append", default=[])
    commands.add_parser("list", help="list registered local games")
    inspect = commands.add_parser("inspect", help="inspect executable and trust digest")
    inspect.add_argument("game_id")
    launch = commands.add_parser("launch", help="start a registered executable after digest review")
    launch.add_argument("game_id")
    launch.add_argument("--confirm-unverified", action="store_true")
    launch.add_argument("--wait", action="store_true")
    launch.add_argument("--backend", choices=("auto", "wine", "proton", "crossover", "bottles", "native"))
    launch.add_argument("--bottle")
    launch.add_argument("--arg", dest="arguments", action="append", default=[])
    remove = commands.add_parser("remove", help="remove library record without deleting game files")
    remove.add_argument("game_id")
    runtimes = commands.add_parser("runtimes", help="show detected local compatibility runtimes")
    runtimes.add_argument("--capabilities", action="store_true", help="include read-only host and GPU capability evidence")
    for action, help_text in (
        ("plan", "build a deterministic dry-run GameWeave execution graph"),
        ("explain", "explain each selected execution layer"),
        ("compat", "show CompatDNA and the evidence ledger"),
        ("diagnose", "collect local runtime, host and launch diagnostics"),
    ):
        item = commands.add_parser(action, help=help_text)
        item.add_argument("game_id")
    report = commands.add_parser("report", help="emit a support report without a compatibility rating")
    report.add_argument("game_id")
    report.add_argument("--redact", action="store_true")
    capsule = commands.add_parser("capsule", help="manage Illidia runtime metadata capsules")
    capsule_commands = capsule.add_subparsers(dest="capsule_action", required=True)
    for action in ("init", "inspect", "snapshot"):
        item = capsule_commands.add_parser(action)
        item.add_argument("game_id")
    rollback = capsule_commands.add_parser("rollback")
    rollback.add_argument("game_id")
    rollback.add_argument("--snapshot", required=True)
    cache = commands.add_parser("cache", help="inspect or clear Illidia-owned ShaderVault metadata")
    cache_commands = cache.add_subparsers(dest="cache_action", required=True)
    for action in ("status", "clean"):
        item = cache_commands.add_parser(action)
        item.add_argument("game_id")
    benchmark = commands.add_parser("benchmark", help="analyze caller-supplied frame-time samples")
    benchmark.add_argument("game_id")
    benchmark.add_argument("--frame-times", required=True, type=Path)
    catalog = commands.add_parser("catalog", help="show Potreby entry and build readiness")
    catalog.add_argument("--root", type=Path)
    register = commands.add_parser("register-potreby", help="register a built Potreby executable")
    register.add_argument("--root", type=Path)
    build = commands.add_parser("build-potreby", help="explicitly build and test the native Potreby target")
    build.add_argument("--root", type=Path)
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.action == "add":
            _print({"schema": "dak.illidia-add-result.v1", "game": add_game(
                args.executable, name=args.name, backend=args.backend, bottle=args.bottle, arguments=args.arguments,
            )})
        elif args.action == "list":
            _print({"schema": LIBRARY_SCHEMA, "games": list_games()})
        elif args.action == "inspect":
            _print(inspect_game(args.game_id))
        elif args.action == "launch":
            _print(launch_game(
                args.game_id, confirm_unverified=args.confirm_unverified, wait=args.wait,
                backend=args.backend, bottle=args.bottle, extra_arguments=args.arguments,
            ))
        elif args.action == "remove":
            remove_game(args.game_id)
            _print({"schema": "dak.illidia-remove-result.v1", "removed": True, "game_id": args.game_id, "game_files_deleted": False})
        elif args.action == "runtimes":
            inventory = detect_runtimes()
            if args.capabilities:
                host = host_capabilities(platform_name=_host_os(), architecture=_host_architecture())
                _print({
                    **inventory,
                    "host_capabilities": host,
                    "runtime_fingerprint": runtime_fingerprint(inventory),
                })
            else:
                _print(inventory)
        elif args.action == "plan":
            _print(plan_game(args.game_id))
        elif args.action == "explain":
            _print(explain_game(args.game_id))
        elif args.action == "compat":
            _print(compatibility_game(args.game_id))
        elif args.action == "diagnose":
            _print(diagnose_game(args.game_id))
        elif args.action == "report":
            _print(report_game(args.game_id, redact=args.redact))
        elif args.action == "capsule":
            _print(capsule_operation(args.capsule_action, args.game_id, snapshot_id=getattr(args, "snapshot", None)))
        elif args.action == "cache":
            _print(shader_cache_operation(args.cache_action, args.game_id))
        elif args.action == "benchmark":
            samples = load_frame_time_samples(args.frame_times)
            _print(framepulse_report(samples))
        elif args.action == "catalog":
            _print(potreby_catalog(args.root))
        elif args.action == "register-potreby":
            _print(register_potreby(args.root))
        elif args.action == "build-potreby":
            _print(build_potreby(args.root))
        else:
            parser.error("unknown Illidia action")
    except (IllidiaError, OSError, ValueError) as error:
        print(f"illidia: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
