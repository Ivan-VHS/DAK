"""Illidia GameWeave: deterministic compatibility planning and local evidence.

This module is deliberately host-side and read-only during planning. It does not
start runtimes, install components, change host policy, or claim gameplay proof.
"""
from __future__ import annotations

import hashlib
import json
import math
import os
import platform
import re
import shutil
import stat
import tempfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

PLAN_SCHEMA = "dak.illidia-gameweave-plan.v1"
DNA_SCHEMA = "dak.illidia-compat-dna.v1"
LEDGER_SCHEMA = "dak.illidia-compatibility-ledger.v1"
RUNTIME_LOCK_SCHEMA = "dak.illidia-runtime-lock.v1"
CAPSULE_SNAPSHOT_SCHEMA = "dak.illidia-capsule-snapshot.v1"
FRAMEPULSE_SCHEMA = "dak.illidia-framepulse.v1"
MAX_FRAME_SAMPLES = 250_000
MAX_CAPSULE_METADATA_BYTES = 256 * 1024
_SAFE_ID = re.compile(r"^[a-z0-9][a-z0-9-]{0,47}$")
_SAFE_SNAPSHOT = re.compile(r"^[0-9a-f]{16,64}$")


class GameWeaveError(ValueError):
    """Raised when an Illidia planning or evidence contract is invalid."""


def _now() -> str:
    return datetime.now(timezone.utc).isoformat()


def _safe_game_id(value: str) -> str:
    if not isinstance(value, str) or not _SAFE_ID.fullmatch(value):
        raise GameWeaveError("game ID must be a stable lowercase identifier")
    return value


def canonical_digest(value: Any) -> str:
    encoded = json.dumps(
        value, sort_keys=True, separators=(",", ":"), ensure_ascii=False,
        allow_nan=False,
    ).encode("utf-8")
    return hashlib.sha256(encoded).hexdigest()


def _host_architecture(value: str | None = None) -> str:
    machine = (value or platform.machine()).casefold()
    aliases = {
        "amd64": "x86_64", "x64": "x86_64", "x86_64": "x86_64",
        "i386": "x86", "i486": "x86", "i586": "x86", "i686": "x86",
        "x86": "x86", "arm64": "aarch64", "aarch64": "aarch64",
        "armv7l": "armv7", "armv7": "armv7",
    }
    return aliases.get(machine, machine.replace("-", "_"))


def _read_linux_cpu_features(path: Path = Path("/proc/cpuinfo")) -> list[str]:
    try:
        with path.open("r", encoding="utf-8", errors="replace") as stream:
            content = stream.read(2 * 1024 * 1024)
    except OSError:
        return []
    for line in content.splitlines():
        key, separator, value = line.partition(":")
        if separator and key.strip().casefold() in {"flags", "features"}:
            return sorted(set(value.split()))
    return []


def _read_linux_memory(path: Path = Path("/proc/meminfo")) -> int | None:
    try:
        with path.open("r", encoding="ascii", errors="replace") as stream:
            for line in stream:
                if line.startswith("MemTotal:"):
                    parts = line.split()
                    if len(parts) >= 2 and parts[1].isdigit():
                        return int(parts[1]) * 1024
    except OSError:
        pass
    return None


def _linux_gpu_inventory(root: Path = Path("/sys/class/drm")) -> list[dict[str, str]]:
    devices: list[dict[str, str]] = []
    if not root.is_dir():
        return devices
    try:
        entries = sorted(root.iterdir(), key=lambda item: item.name)
    except OSError:
        return devices
    for entry in entries[:64]:
        if not re.fullmatch(r"card[0-9]+", entry.name):
            continue
        device_root = entry / "device"
        values: dict[str, str] = {"drm_node": entry.name}
        for key in ("vendor", "device"):
            try:
                value = (device_root / key).read_text(encoding="ascii").strip().lower()
            except OSError:
                continue
            if re.fullmatch(r"0x[0-9a-f]{4}", value):
                values[key] = value
        if len(values) > 1:
            devices.append(values)
    return devices


def _vulkan_loader_present() -> bool:
    """Probe known loader directories without invoking ldconfig, gcc or other tools."""
    candidates: list[Path] = []
    for value in os.environ.get("LD_LIBRARY_PATH", "").split(os.pathsep):
        if value:
            candidates.append(Path(value).expanduser())
    roots = (Path("/lib"), Path("/lib64"), Path("/usr/lib"), Path("/usr/lib64"), Path("/usr/local/lib"))
    for root in roots:
        candidates.append(root)
        if root.is_dir():
            try:
                candidates.extend(item for item in root.iterdir() if item.is_dir())
            except OSError:
                continue
    seen: set[str] = set()
    for folder in candidates[:1024]:
        key = str(folder)
        if key in seen:
            continue
        seen.add(key)
        try:
            for entry in folder.glob("libvulkan.so*"):
                if entry.is_file():
                    return True
        except OSError:
            continue
    return False


def host_capabilities(*, platform_name: str | None = None,
                      architecture: str | None = None,
                      proc_root: str | Path = "/proc",
                      drm_root: str | Path = "/sys/class/drm") -> dict[str, Any]:
    """Collect bounded, read-only host facts without invoking external commands."""
    system = (platform_name or platform.system()).casefold()
    arch = _host_architecture(architecture)
    cpu_features: list[str] = []
    memory_total: int | None = None
    gpu_devices: list[dict[str, str]] = []
    render_nodes: list[str] = []
    vulkan_loader = False

    if system == "linux":
        root = Path(proc_root)
        cpu_features = _read_linux_cpu_features(root / "cpuinfo")
        memory_total = _read_linux_memory(root / "meminfo")
        drm_path = Path(drm_root)
        gpu_devices = _linux_gpu_inventory(drm_path)
        try:
            render_nodes = sorted(
                item.name for item in drm_path.iterdir()
                if re.fullmatch(r"renderD[0-9]+", item.name)
            )[:32]
        except OSError:
            render_nodes = []
        vulkan_loader = _vulkan_loader_present()

    return {
        "schema": "dak.illidia-host-capabilities.v1",
        "host_os": "windows" if system == "windows" else "macos" if system == "darwin" else system,
        "host_architecture": arch,
        "logical_cpu_count": os.cpu_count(),
        "cpu_features": cpu_features,
        "memory_total_bytes": memory_total,
        "gpu_devices": gpu_devices,
        "drm_render_nodes": render_nodes,
        "vulkan_loader_found": vulkan_loader,
        "probe_scope": "read-only-local",
        "network_access_performed": False,
        "commands_executed": False,
        "processes_started": False,
        "system_settings_changed": False,
    }


def runtime_fingerprint(runtimes: dict[str, Any]) -> str:
    """Fingerprint detected runtime entry points without executing them."""
    rows = []
    for item in runtimes.get("runtimes", []):
        if not isinstance(item, dict):
            continue
        command = item.get("command")
        identity: dict[str, Any] = {
            "id": item.get("id"),
            "available": bool(item.get("available")),
            "formats": item.get("formats", []),
        }
        if isinstance(command, list) and command and isinstance(command[0], str):
            path = Path(command[0])
            try:
                resolved = path.resolve(strict=True)
                metadata = resolved.stat()
                identity["entrypoint"] = {
                    "path": str(resolved),
                    "device": metadata.st_dev,
                    "inode": metadata.st_ino,
                    "size": metadata.st_size,
                    "mtime_ns": metadata.st_mtime_ns,
                    "mode": stat.S_IMODE(metadata.st_mode),
                    "regular_file": stat.S_ISREG(metadata.st_mode),
                }
                if stat.S_ISREG(metadata.st_mode) and metadata.st_size <= 512 * 1024 * 1024:
                    digest = hashlib.sha256()
                    with resolved.open("rb") as stream:
                        for block in iter(lambda: stream.read(1024 * 1024), b""):
                            digest.update(block)
                    identity["entrypoint"]["content_sha256"] = digest.hexdigest()
                else:
                    identity["entrypoint"]["content_sha256"] = None
            except OSError:
                identity["entrypoint"] = {"path": str(path), "present": False}
        rows.append(identity)
    rows.sort(key=lambda item: str(item.get("id", "")))
    return canonical_digest({"runtimes": rows})


def _runtime_ids(runtimes: dict[str, Any]) -> set[str]:
    result: set[str] = set()
    for item in runtimes.get("runtimes", []):
        if isinstance(item, dict) and item.get("available") is True:
            runtime_id = item.get("id")
            if isinstance(runtime_id, str):
                result.add(runtime_id)
    return result


def _cpu_route(binary: dict[str, Any], host: dict[str, Any],
               runtime_ids: set[str]) -> dict[str, Any]:
    target = str(binary.get("architecture", "unknown"))
    native = str(host.get("host_architecture", "unknown"))
    file_format = str(binary.get("format", ""))
    if target == native:
        return {"provider": "native", "status": "ready", "reason": "target ISA matches host ISA"}
    if target == "x86" and native == "x86_64":
        return {"provider": "native-x86-compat", "status": "ready",
                "reason": "x86 instructions execute on x86-64; OS ABI still needs its own layer"}
    if file_format.startswith("ELF"):
        if native == "aarch64" and target == "x86_64" and "box64" in runtime_ids:
            return {"provider": "box64", "status": "conditional",
                    "reason": "Box64 is present; target sysroot and libraries remain external requirements"}
        qemu_id = f"qemu-{target}"
        if qemu_id in runtime_ids:
            return {"provider": qemu_id, "status": "conditional",
                    "reason": "QEMU user-mode is present; target sysroot and libraries remain external requirements"}
    if file_format.startswith("PE") and native == "aarch64":
        candidates = [name for name in ("fex", "box64", "qemu-x86_64") if name in runtime_ids]
        if candidates:
            return {"provider": candidates[0], "status": "conditional",
                    "reason": "CPU translator detected; its Windows ABI integration is not implied"}
    return {"provider": None, "status": "unsupported",
            "reason": f"no qualified CPU route for {target} on {native}"}


def build_compat_dna(binary: dict[str, Any], runtimes: dict[str, Any],
                     host: dict[str, Any], bridge_plan: dict[str, Any] | None = None) -> dict[str, Any]:
    """Describe each compatibility dimension independently; never emit a game rating."""
    runtime_ids = _runtime_ids(runtimes)
    cpu = _cpu_route(binary, host, runtime_ids)
    file_format = str(binary.get("format", ""))
    host_os = str(host.get("host_os", "unknown"))
    backend = (bridge_plan or {}).get("backend")

    if file_format.startswith("ELF"):
        if host_os == "linux" and cpu["status"] == "ready":
            abi_status = "ready"
            abi_reason = "native Linux ABI requested"
        elif host_os == "linux" and cpu["status"] == "conditional":
            abi_status = "conditional"
            abi_reason = "CPU user-mode translation still requires a matching guest sysroot and libraries"
        else:
            abi_status = "unsupported"
            abi_reason = "ELF requires a Linux host and a qualified native or translated CPU route"
        abi = {
            "provider": "linux-native-abi" if host_os == "linux" else None,
            "status": abi_status,
            "reason": abi_reason,
        }
    elif file_format.startswith("PE") and host_os == "windows":
        abi = {"provider": "windows-native", "status": "ready",
               "reason": "PE is delegated to the Windows host loader"}
    elif file_format.startswith("PE") and host_os == "linux":
        available = backend in {"wine", "proton", "bottles", "crossover"} or bool(
            runtime_ids.intersection({"wine", "proton", "bottles", "crossover"})
        )
        abi = {
            "provider": backend if backend in {"wine", "proton", "bottles", "crossover"} else None,
            "status": "conditional" if available else "unavailable",
            "reason": "a detected Wine-compatible runtime is not proof of API or game compatibility",
        }
    else:
        abi = {"provider": None, "status": "unknown", "reason": "format or host ABI is not qualified"}

    graphics = {
        "provider": "vulkan-loader" if host.get("vulkan_loader_found") else None,
        "status": "detected" if host.get("vulkan_loader_found") else "unknown",
        "vulkan_render_nodes": list(host.get("drm_render_nodes", [])),
        "reason": "loader presence does not prove a driver feature set or Direct3D compatibility",
    }
    return {
        "schema": DNA_SCHEMA,
        "binary": {
            "format": binary.get("format"),
            "architecture": binary.get("architecture"),
            "machine": binary.get("machine"),
            "sha256": binary.get("sha256"),
        },
        "host": {
            "os": host_os,
            "architecture": host.get("host_architecture"),
            "logical_cpu_count": host.get("logical_cpu_count"),
            "memory_total_bytes": host.get("memory_total_bytes"),
            "gpu_devices": host.get("gpu_devices", []),
            "cpu_features": host.get("cpu_features", []),
        },
        "dimensions": {
            "cpu": cpu,
            "os_abi": abi,
            "graphics": graphics,
            "runtime": {
                "status": "detected" if runtime_ids else "unknown",
                "available": sorted(runtime_ids),
                "reason": "runtime discovery is local and does not execute providers",
            },
            "anti_cheat": {"status": "unknown", "reason": "no anti-cheat compatibility probe is performed"},
            "gameplay": {"status": "unknown", "reason": "no game process or gameplay test is performed"},
        },
        "confidence": "static-and-local-inventory-only",
        "game_compatibility_rating": None,
        "gameplay_verified": False,
        "processes_started": False,
        "network_access_performed": False,
    }


def build_gameweave_plan(game_id: str, binary: dict[str, Any],
                         runtimes: dict[str, Any], host: dict[str, Any],
                         bridge_plan: dict[str, Any]) -> dict[str, Any]:
    """Create a deterministic multi-layer launch graph over the shared DuckBridge plan."""
    game_id = _safe_game_id(game_id)
    dna = build_compat_dna(binary, runtimes, host, bridge_plan)
    dimensions = dna["dimensions"]
    file_format = str(binary.get("format", ""))
    host_os = host.get("host_os")
    bridge_status = bridge_plan.get("status", "unsupported")
    backend = bridge_plan.get("backend")
    cpu = dimensions["cpu"]
    abi = dimensions["os_abi"]

    nodes = [
        {
            "id": "binary-inspection", "layer": "identity",
            "provider": "Illidia PE/ELF inspector", "status": "static-pass",
            "evidence": [binary.get("format"), binary.get("architecture"), binary.get("sha256")],
        },
        {
            "id": "cpu-translation", "layer": "cpu",
            "provider": cpu.get("provider"), "status": cpu.get("status"),
            "evidence": [cpu.get("reason")],
        },
        {
            "id": "os-abi", "layer": "operating-system",
            "provider": abi.get("provider"), "status": abi.get("status"),
            "evidence": [abi.get("reason")],
        },
        {
            "id": "graphics-translation", "layer": "graphics",
            "provider": "native-vulkan-or-host-graphics",
            "status": dimensions["graphics"]["status"],
            "evidence": [dimensions["graphics"]["reason"]],
        },
        {
            "id": "runtime-capsule", "layer": "runtime",
            "provider": "per-game-compatdata" if file_format.startswith("PE") and host_os == "linux" else "native-environment",
            "status": "planned-not-created" if bridge_status == "ready" else "pending",
            "evidence": ["Illidia creates per-game compatibility data only during explicit launch"],
        },
        {
            "id": "process-session", "layer": "session",
            "provider": "host-subprocess", "status": "awaiting-user-approval",
            "evidence": ["process creation is deferred until launch and digest approval"],
        },
    ]

    if bridge_status == "ready" and cpu["status"] in {"ready", "conditional"} and abi["status"] in {"ready", "conditional"}:
        status = "ready-to-review"
    elif bridge_status == "needs_configuration":
        status = "needs-configuration"
    else:
        status = "unsupported-or-blocked"

    argv = bridge_plan.get("argv", [])
    environment = bridge_plan.get("environment", {})
    if not isinstance(argv, list) or not all(isinstance(item, str) for item in argv):
        raise GameWeaveError("DuckBridge returned an invalid argv vector")
    if not isinstance(environment, dict) or not all(
        isinstance(key, str) and isinstance(value, str) for key, value in environment.items()
    ):
        raise GameWeaveError("DuckBridge returned an invalid environment map")

    fingerprint = runtime_fingerprint(runtimes)
    host_fingerprint = canonical_digest({
        "host_os": host_os,
        "host_architecture": host.get("host_architecture"),
        "logical_cpu_count": host.get("logical_cpu_count"),
        "cpu_features": sorted(host.get("cpu_features", [])),
        "memory_total_bytes": host.get("memory_total_bytes"),
        "gpu_devices": sorted(
            host.get("gpu_devices", []),
            key=lambda item: json.dumps(item, sort_keys=True),
        ),
        "drm_render_nodes": sorted(host.get("drm_render_nodes", [])),
        "vulkan_loader_found": bool(host.get("vulkan_loader_found")),
    })
    digest_payload = {
        "schema": PLAN_SCHEMA,
        "game_id": game_id,
        "binary_sha256": binary.get("sha256"),
        "host_os": host_os,
        "host_architecture": host.get("host_architecture"),
        "host_capability_fingerprint": host_fingerprint,
        "backend": backend,
        "argv": argv,
        "environment": environment,
        "runtime_fingerprint": fingerprint,
        "nodes": nodes,
    }
    plan_digest = canonical_digest(digest_payload)
    return {
        "schema": PLAN_SCHEMA,
        "game_id": game_id,
        "status": status,
        "plan_digest": plan_digest,
        "runtime_fingerprint": fingerprint,
        "host_capability_fingerprint": host_fingerprint,
        "binary": {
            "path": binary.get("path"),
            "format": binary.get("format"),
            "architecture": binary.get("architecture"),
            "sha256": binary.get("sha256"),
        },
        "host": {
            "os": host_os,
            "architecture": host.get("host_architecture"),
        },
        "backend": backend,
        "graph": nodes,
        "launch": {
            "argv": argv,
            "environment": environment,
            "required_configuration": bridge_plan.get("required_configuration", []),
            "warnings": bridge_plan.get("warnings", []),
        },
        "explanation": [
            f"CPU route: {cpu.get('provider') or 'none'} ({cpu.get('status')}).",
            f"OS ABI route: {abi.get('provider') or 'none'} ({abi.get('status')}).",
            f"Graphics evidence: {dimensions['graphics']['status']}; no per-game rendering test was performed.",
            "The plan is deterministic for the same executable, host facts and detected runtime entry points.",
        ],
        "execution_started": False,
        "system_mutations_performed": False,
        "network_access_performed": False,
        "gameplay_verified": False,
    }


def build_compatibility_ledger(game_id: str, dna: dict[str, Any],
                               plan: dict[str, Any]) -> dict[str, Any]:
    """Produce an evidence ledger with conservative maturity labels."""
    dimensions = dna.get("dimensions", {})
    records = []
    for key in ("cpu", "os_abi", "graphics", "runtime", "anti_cheat", "gameplay"):
        dimension = dimensions.get(key, {})
        records.append({
            "area": key,
            "status": str(dimension.get("status", "unknown")).upper().replace("-", "_"),
            "provider": dimension.get("provider"),
            "reason": dimension.get("reason", "no evidence"),
            "evidence_scope": "static-or-local-inventory",
        })
    return {
        "schema": LEDGER_SCHEMA,
        "game_id": _safe_game_id(game_id),
        "plan_digest": plan.get("plan_digest"),
        "overall": "NOT_VERIFIED",
        "areas": records,
        "claims": {
            "binary_inspected": True,
            "runtime_found": dimensions.get("runtime", {}).get("status") == "detected",
            "process_started": False,
            "gameplay_verified": False,
            "anti_cheat_verified": False,
        },
        "evidence_timestamp": _now(),
        "network_access_performed": False,
    }


def framepulse_report(frame_times_ms: list[float]) -> dict[str, Any]:
    """Summarize externally captured frame times; does not run or instrument a game."""
    if not isinstance(frame_times_ms, list) or not frame_times_ms or len(frame_times_ms) > MAX_FRAME_SAMPLES:
        raise GameWeaveError(f"frame times must contain 1..{MAX_FRAME_SAMPLES} samples")
    values: list[float] = []
    for index, value in enumerate(frame_times_ms):
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise GameWeaveError(f"frame_times_ms[{index}] must be a number")
        number = float(value)
        if not math.isfinite(number) or number <= 0 or number > 10_000:
            raise GameWeaveError(f"frame_times_ms[{index}] must be finite and within (0, 10000]")
        values.append(number)
    ordered = sorted(values)

    def percentile(fraction: float) -> float:
        position = max(0, min(len(ordered) - 1, math.ceil(fraction * len(ordered)) - 1))
        return ordered[position]

    mean = sum(values) / len(values)
    tail_1 = ordered[max(0, math.floor(len(ordered) * 0.99)):]
    tail_01 = ordered[max(0, math.floor(len(ordered) * 0.999)):]
    median = percentile(0.50)
    outliers = [value for value in values if value > max(2.0 * median, median + 8.0)]
    return {
        "schema": FRAMEPULSE_SCHEMA,
        "sample_count": len(values),
        "frame_time_ms": {
            "mean": round(mean, 4),
            "p50": round(median, 4),
            "p95": round(percentile(0.95), 4),
            "p99": round(percentile(0.99), 4),
        },
        "fps": {
            "mean_from_frame_time": round(1000.0 / mean, 2),
            "one_percent_low": round(1000.0 / (sum(tail_1) / len(tail_1)), 2),
            "zero_point_one_percent_low": round(1000.0 / (sum(tail_01) / len(tail_01)), 2),
        },
        "stutter_fingerprint": {
            "outlier_count": len(outliers),
            "outlier_ratio": round(len(outliers) / len(values), 6),
            "threshold_ms": round(max(2.0 * median, median + 8.0), 4),
            "likely_cause": "unknown",
            "cause_inference_performed": False,
        },
        "source": "caller-supplied-frame-time-samples",
        "game_process_started": False,
    }


def _atomic_json(path: Path, payload: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.parent.is_symlink() or path.is_symlink():
        raise GameWeaveError("Illidia metadata paths must not contain a symlink at the managed root")
    encoded = json.dumps(
        payload, ensure_ascii=False, sort_keys=True, indent=2, allow_nan=False,
    ) + "\n"
    if len(encoded.encode("utf-8")) > MAX_CAPSULE_METADATA_BYTES:
        raise GameWeaveError("Illidia capsule metadata exceeds the size limit")
    descriptor = -1
    temporary_name: str | None = None
    try:
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=f".{path.name}.", suffix=".tmp", dir=path.parent
        )
        if os.name != "nt":
            os.fchmod(descriptor, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as stream:
            descriptor = -1
            stream.write(encoded)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, path)
        if os.name != "nt":
            directory_fd = os.open(path.parent, os.O_RDONLY)
            try:
                os.fsync(directory_fd)
            finally:
                os.close(directory_fd)
    except OSError as error:
        if descriptor >= 0:
            os.close(descriptor)
        if temporary_name:
            Path(temporary_name).unlink(missing_ok=True)
        raise GameWeaveError(f"cannot commit Illidia metadata: {error}") from error


def _capsule_root(data_root: str | Path, game_id: str) -> Path:
    root = Path(data_root).expanduser()
    if root.is_symlink():
        raise GameWeaveError("Illidia data root must not be a symlink")
    capsules = root / "capsules"
    if capsules.is_symlink():
        raise GameWeaveError("Illidia capsule directory must not be a symlink")
    target = capsules / _safe_game_id(game_id)
    if target.is_symlink():
        raise GameWeaveError("per-game capsule directory must not be a symlink")
    target.mkdir(parents=True, exist_ok=True, mode=0o700)
    return target


def write_runtime_lock(data_root: str | Path, game_id: str,
                       plan: dict[str, Any]) -> dict[str, Any]:
    """Persist only the selected runtime graph metadata, not an external Wine prefix."""
    if plan.get("schema") != PLAN_SCHEMA or plan.get("game_id") != game_id:
        raise GameWeaveError("runtime lock must match a validated GameWeave plan")
    lock = {
        "schema": RUNTIME_LOCK_SCHEMA,
        "game_id": _safe_game_id(game_id),
        "plan_digest": plan.get("plan_digest"),
        "runtime_fingerprint": plan.get("runtime_fingerprint"),
        "backend": plan.get("backend"),
        "host": plan.get("host"),
        "graph": plan.get("graph"),
        "created_at": _now(),
        "scope": "Illidia-managed-runtime-metadata-only",
        "external_prefix_snapshot_included": False,
    }
    path = _capsule_root(data_root, game_id) / "runtime-lock.v1.json"
    _atomic_json(path, lock)
    return lock


def inspect_capsule(data_root: str | Path, game_id: str) -> dict[str, Any]:
    root = _capsule_root(data_root, game_id)
    lock_path = root / "runtime-lock.v1.json"
    if lock_path.is_symlink():
        raise GameWeaveError("runtime lock must not be a symlink")
    if not lock_path.is_file():
        return {
            "schema": "dak.illidia-capsule-inspection.v1",
            "game_id": _safe_game_id(game_id),
            "state": "not-initialized",
            "external_prefix_snapshot_supported": False,
        }
    if lock_path.stat().st_size > MAX_CAPSULE_METADATA_BYTES:
        raise GameWeaveError("runtime lock exceeds the metadata size limit")
    try:
        lock = json.loads(lock_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise GameWeaveError(f"cannot read runtime lock: {error}") from error
    if not isinstance(lock, dict) or lock.get("schema") != RUNTIME_LOCK_SCHEMA:
        raise GameWeaveError("runtime lock schema is invalid")
    return {
        "schema": "dak.illidia-capsule-inspection.v1",
        "game_id": _safe_game_id(game_id),
        "state": "initialized",
        "runtime_lock": lock,
        "snapshot_directory": str(root / "snapshots"),
        "external_prefix_snapshot_supported": False,
    }


def snapshot_capsule(data_root: str | Path, game_id: str) -> dict[str, Any]:
    """Snapshot Illidia's lock metadata; external runtime prefix files are not copied."""
    root = _capsule_root(data_root, game_id)
    lock_path = root / "runtime-lock.v1.json"
    if lock_path.is_symlink() or not lock_path.is_file():
        raise GameWeaveError("initialize the per-game runtime lock before creating a snapshot")
    if lock_path.stat().st_size > MAX_CAPSULE_METADATA_BYTES:
        raise GameWeaveError("runtime lock exceeds the metadata size limit")
    try:
        lock = json.loads(lock_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise GameWeaveError(f"cannot read runtime lock: {error}") from error
    if not isinstance(lock, dict) or lock.get("schema") != RUNTIME_LOCK_SCHEMA:
        raise GameWeaveError("runtime lock schema is invalid")
    payload = {
        "schema": CAPSULE_SNAPSHOT_SCHEMA,
        "game_id": _safe_game_id(game_id),
        "runtime_lock": lock,
        "runtime_lock_digest": canonical_digest(lock),
        "created_at": _now(),
        "scope": "metadata-only",
        "external_prefix_snapshot_included": False,
    }
    snapshot_id = canonical_digest(payload)[:32]
    payload["snapshot_id"] = snapshot_id
    snapshots = root / "snapshots"
    if snapshots.is_symlink():
        raise GameWeaveError("capsule snapshot directory must not be a symlink")
    snapshots.mkdir(parents=True, exist_ok=True, mode=0o700)
    _atomic_json(snapshots / f"{snapshot_id}.json", payload)
    return {
        "schema": CAPSULE_SNAPSHOT_SCHEMA,
        "game_id": game_id,
        "snapshot_id": snapshot_id,
        "scope": "metadata-only",
        "external_prefix_snapshot_included": False,
    }


def rollback_capsule_metadata(data_root: str | Path, game_id: str,
                              snapshot_id: str) -> dict[str, Any]:
    """Restore the Illidia runtime lock only; never rewrite the Wine/Proton prefix."""
    if not isinstance(snapshot_id, str) or not _SAFE_SNAPSHOT.fullmatch(snapshot_id):
        raise GameWeaveError("snapshot ID must be a lowercase SHA-256 prefix")
    root = _capsule_root(data_root, game_id)
    snapshot_path = root / "snapshots" / f"{snapshot_id}.json"
    if snapshot_path.is_symlink() or not snapshot_path.is_file():
        raise GameWeaveError("capsule snapshot does not exist")
    if snapshot_path.stat().st_size > MAX_CAPSULE_METADATA_BYTES:
        raise GameWeaveError("capsule snapshot exceeds the metadata size limit")
    try:
        payload = json.loads(snapshot_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise GameWeaveError(f"cannot read capsule snapshot: {error}") from error
    if (
        not isinstance(payload, dict)
        or payload.get("schema") != CAPSULE_SNAPSHOT_SCHEMA
        or payload.get("game_id") != game_id
        or payload.get("snapshot_id") != snapshot_id
        or canonical_digest({key: value for key, value in payload.items() if key != "snapshot_id"})[:32] != snapshot_id
        or payload.get("runtime_lock_digest") != canonical_digest(payload.get("runtime_lock"))
        or not isinstance(payload.get("runtime_lock"), dict)
        or payload["runtime_lock"].get("schema") != RUNTIME_LOCK_SCHEMA
    ):
        raise GameWeaveError("capsule snapshot integrity or identity check failed")
    _atomic_json(root / "runtime-lock.v1.json", payload["runtime_lock"])
    return {
        "schema": "dak.illidia-capsule-rollback.v1",
        "game_id": game_id,
        "snapshot_id": snapshot_id,
        "restored": True,
        "scope": "metadata-only",
        "external_prefix_modified": False,
    }


def shader_vault_status(data_root: str | Path, game_id: str) -> dict[str, Any]:
    root = Path(data_root).expanduser()
    if root.is_symlink():
        raise GameWeaveError("Illidia data root must not be a symlink")
    cache_root = root / "shader-cache"
    if cache_root.is_symlink():
        raise GameWeaveError("ShaderVault cache root must not be a symlink")
    target = cache_root / _safe_game_id(game_id)
    if target.is_symlink():
        raise GameWeaveError("ShaderVault cache directory must not be a symlink")
    files = 0
    size_bytes = 0
    if target.is_dir():
        for current, directories, names in os.walk(target, followlinks=False):
            base = Path(current)
            directories[:] = [name for name in directories if not (base / name).is_symlink()]
            for name in names:
                path = base / name
                if path.is_symlink():
                    continue
                try:
                    metadata = path.stat()
                except OSError:
                    continue
                if stat.S_ISREG(metadata.st_mode):
                    files += 1
                    size_bytes += metadata.st_size
    return {
        "schema": "dak.illidia-shadervault.v1",
        "game_id": game_id,
        "cache_root": str(target),
        "files": files,
        "size_bytes": size_bytes,
        "driver_cache_managed": False,
        "dxvk_or_vkd3d_cache_attached": False,
        "state": "empty" if files == 0 else "present",
    }


def clean_shader_vault(data_root: str | Path, game_id: str) -> dict[str, Any]:
    root = Path(data_root).expanduser()
    cache_root = root / "shader-cache"
    target = cache_root / _safe_game_id(game_id)
    if root.is_symlink() or cache_root.is_symlink():
        raise GameWeaveError("ShaderVault root must not be a symlink")
    if target.is_symlink():
        raise GameWeaveError("ShaderVault game cache must not be a symlink")
    if target.exists():
        shutil.rmtree(target)
    return {
        "schema": "dak.illidia-shadervault-clean.v1",
        "game_id": game_id,
        "cleaned": True,
        "driver_cache_modified": False,
        "external_runtime_cache_modified": False,
    }
