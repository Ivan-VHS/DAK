"""Read-only, local host snapshot utility for the DAK development environment.

Run with python -m tools.dak_pulse. JSONL watch mode is also supported.
The collector intentionally avoids process details, network state, sensors,
and application content.
"""
from __future__ import annotations

import argparse
import ctypes
import json
import math
import os
import platform
import shutil
import sys
import time
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SCHEMA = "dak.pulse.snapshot.v1"
MIN_WATCH_SECONDS = 1.0
MAX_WATCH_SECONDS = 60.0


def parse_meminfo(contents: str) -> dict[str, int]:
    """Parse aggregate memory fields exported by Linux procfs."""
    values: dict[str, tuple[int, str]] = {}
    for line in contents.splitlines():
        name, separator, remainder = line.partition(":")
        if not separator:
            continue
        fields = remainder.split()
        if name in {"MemTotal", "MemAvailable"}:
            if len(fields) != 2 or fields[1] != "kB" or not fields[0].isdigit():
                raise ValueError(f"invalid {name} field in /proc/meminfo")
            if name in values:
                raise ValueError(f"duplicate {name} field in /proc/meminfo")
            values[name] = (int(fields[0]), fields[1])
    if "MemTotal" not in values or "MemAvailable" not in values:
        raise ValueError("/proc/meminfo must contain MemTotal and MemAvailable")
    total = values["MemTotal"][0] * 1024
    available = values["MemAvailable"][0] * 1024
    if total <= 0 or available > total:
        raise ValueError("/proc/meminfo contains impossible memory totals")
    return {"total_bytes": total, "available_bytes": available}


def parse_loadavg(contents: str) -> tuple[float, float, float]:
    """Return the 1, 5 and 15 minute load averages."""
    fields = contents.split()
    if len(fields) < 3:
        raise ValueError("load average must contain three values")
    values: list[float] = []
    for field in fields[:3]:
        try:
            value = float(field)
        except ValueError as error:
            raise ValueError("load average contains a non-numeric value") from error
        if not math.isfinite(value) or value < 0:
            raise ValueError("load average values must be finite and non-negative")
        values.append(value)
    return values[0], values[1], values[2]


def parse_uptime(contents: str) -> float:
    """Return elapsed monotonic seconds from Linux procfs uptime text."""
    fields = contents.split()
    if not fields:
        raise ValueError("uptime input is empty")
    try:
        seconds = float(fields[0])
    except ValueError as error:
        raise ValueError("uptime contains a non-numeric value") from error
    if not math.isfinite(seconds) or seconds < 0:
        raise ValueError("uptime must be finite and non-negative")
    return seconds


def _memory_record(total_bytes: int, available_bytes: int) -> dict[str, int]:
    if total_bytes <= 0 or available_bytes < 0 or available_bytes > total_bytes:
        raise ValueError("memory provider returned impossible totals")
    used_bytes = total_bytes - available_bytes
    return {
        "total_bytes": total_bytes,
        "available_bytes": available_bytes,
        "used_bytes": used_bytes,
        "used_permille": (used_bytes * 1000 + total_bytes // 2) // total_bytes,
    }


def _read_windows_memory() -> tuple[int, int]:
    """Read aggregate physical memory through the documented Win32 API."""
    from ctypes import wintypes

    class MemoryStatusEx(ctypes.Structure):
        _fields_ = [
            ("dwLength", wintypes.DWORD),
            ("dwMemoryLoad", wintypes.DWORD),
            ("ullTotalPhys", ctypes.c_ulonglong),
            ("ullAvailPhys", ctypes.c_ulonglong),
            ("ullTotalPageFile", ctypes.c_ulonglong),
            ("ullAvailPageFile", ctypes.c_ulonglong),
            ("ullTotalVirtual", ctypes.c_ulonglong),
            ("ullAvailVirtual", ctypes.c_ulonglong),
            ("ullAvailExtendedVirtual", ctypes.c_ulonglong),
        ]

    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    get_status = kernel32.GlobalMemoryStatusEx
    get_status.argtypes = [ctypes.POINTER(MemoryStatusEx)]
    get_status.restype = wintypes.BOOL
    status = MemoryStatusEx()
    status.dwLength = ctypes.sizeof(status)
    if not get_status(ctypes.byref(status)):
        raise OSError(ctypes.get_last_error(), "GlobalMemoryStatusEx failed")
    return int(status.ullTotalPhys), int(status.ullAvailPhys)


def _read_memory(proc_root: Path, system_name: str) -> dict[str, int] | None:
    try:
        if system_name == "Linux":
            parsed = parse_meminfo((proc_root / "meminfo").read_text(encoding="ascii"))
            return _memory_record(parsed["total_bytes"], parsed["available_bytes"])
        if system_name == "Windows":
            return _memory_record(*_read_windows_memory())
    except (OSError, UnicodeError, ValueError, AttributeError):
        return None
    return None


def _read_uptime(proc_root: Path, system_name: str) -> float | None:
    try:
        if system_name == "Linux":
            return parse_uptime((proc_root / "uptime").read_text(encoding="ascii"))
        if system_name == "Windows":
            kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
            get_ticks = kernel32.GetTickCount64
            get_ticks.argtypes = []
            get_ticks.restype = ctypes.c_ulonglong
            return float(get_ticks()) / 1000.0
    except (OSError, UnicodeError, ValueError, AttributeError):
        return None
    return None


def _read_load_average(proc_root: Path, system_name: str) -> list[float] | None:
    try:
        if system_name == "Linux":
            values = parse_loadavg((proc_root / "loadavg").read_text(encoding="ascii"))
        else:
            get_loadavg = getattr(os, "getloadavg", None)
            if get_loadavg is None:
                return None
            values = tuple(float(item) for item in get_loadavg())
            if len(values) != 3 or any(not math.isfinite(item) or item < 0 for item in values):
                return None
        return [round(item, 2) for item in values]
    except (OSError, UnicodeError, ValueError, AttributeError):
        return None


def _read_filesystem(path: Path) -> dict[str, int] | None:
    try:
        usage = shutil.disk_usage(path)
    except OSError:
        return None
    total, available = int(usage.total), int(usage.free)
    if total <= 0 or available < 0 or available > total:
        return None
    used = total - available
    return {
        "total_bytes": total,
        "available_bytes": available,
        "used_bytes": used,
        "used_permille": (used * 1000 + total // 2) // total,
    }


def collect_snapshot(
    *,
    proc_root: Path = Path("/proc"),
    disk_path: Path | None = None,
) -> dict[str, Any]:
    """Collect one bounded, read-only snapshot without identifying processes."""
    system_name = platform.system()
    if disk_path is None:
        disk_path = Path(os.path.abspath(os.sep))
    cpu_count = os.cpu_count()
    return {
        "schema": SCHEMA,
        "captured_at": (
            datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")
        ),
        "host": {
            "system": system_name,
            "release": platform.release(),
            "machine": platform.machine(),
        },
        "cpu": {
            "logical_count": int(cpu_count) if cpu_count is not None and cpu_count > 0 else None,
            "load_average": _read_load_average(proc_root, system_name),
        },
        "memory": _read_memory(proc_root, system_name),
        "uptime_seconds": _read_uptime(proc_root, system_name),
        "filesystem": _read_filesystem(disk_path),
        "collection": {
            "mode": "read_only",
            "scope": "aggregate_host_metrics",
            "network_access": False,
            "process_details": False,
            "sensor_access": False,
        },
    }


def _format_bytes(value: int | None) -> str:
    if value is None:
        return "unavailable"
    amount = float(value)
    for unit in ("B", "KiB", "MiB", "GiB", "TiB"):
        if amount < 1024.0 or unit == "TiB":
            return f"{amount:.1f} {unit}"
        amount /= 1024.0
    return "unavailable"


def _format_uptime(seconds: float | None) -> str:
    if seconds is None:
        return "unavailable"
    days, remainder = divmod(int(seconds), 86_400)
    hours, remainder = divmod(remainder, 3_600)
    minutes, _ = divmod(remainder, 60)
    return f"{days}d {hours:02d}h {minutes:02d}m"


def render_text(snapshot: dict[str, Any]) -> str:
    """Render a compact terminal view from a collected snapshot."""
    host, cpu = snapshot["host"], snapshot["cpu"]
    memory, filesystem = snapshot["memory"], snapshot["filesystem"]
    load = cpu["load_average"]
    load_text = "unavailable" if load is None else " / ".join(f"{item:.2f}" for item in load)
    cpu_text = "unavailable" if cpu["logical_count"] is None else str(cpu["logical_count"])
    if memory is None:
        memory_text = "unavailable"
    else:
        memory_text = (
            f"{_format_bytes(memory['used_bytes'])} used / "
            f"{_format_bytes(memory['total_bytes'])} total "
            f"({memory['used_permille'] / 10:.1f}%)"
        )
    if filesystem is None:
        disk_text = "unavailable"
    else:
        disk_text = (
            f"{_format_bytes(filesystem['available_bytes'])} available / "
            f"{_format_bytes(filesystem['total_bytes'])} total "
            f"({filesystem['used_permille'] / 10:.1f}% used)"
        )
    return "\n".join([
        "DAK PULSE  |  HOST SNAPSHOT",
        f"Captured  {snapshot['captured_at']}",
        f"Host      {host['system']} {host['release']} · {host['machine']}",
        f"CPU       {cpu_text} logical · load avg 1/5/15m: {load_text}",
        f"Memory    {memory_text}",
        f"Uptime    {_format_uptime(snapshot['uptime_seconds'])}",
        f"Root disk {disk_text}",
        "",
        "READ-ONLY · LOCAL-ONLY · no process, network, sensor or app-content collection",
    ])


def _watch_interval(value: str) -> float:
    try:
        seconds = float(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError("watch interval must be a number of seconds") from error
    if not math.isfinite(seconds) or not MIN_WATCH_SECONDS <= seconds <= MAX_WATCH_SECONDS:
        raise argparse.ArgumentTypeError("watch interval must be between 1 and 60 seconds")
    return seconds


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dak-pulse",
        description="Read-only local snapshot of aggregate host resources",
    )
    parser.add_argument("--json", action="store_true", help="write one JSON object per sample")
    parser.add_argument(
        "--watch", type=_watch_interval, metavar="SECONDS",
        help="repeat at a bounded interval from 1 to 60 seconds",
    )
    parser.add_argument(
        "--root", type=Path, default=Path(os.path.abspath(os.sep)),
        help="filesystem path used for the disk-capacity snapshot (default: system root)",
    )
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        while True:
            snapshot = collect_snapshot(disk_path=args.root)
            if args.json:
                print(json.dumps(snapshot, ensure_ascii=False, sort_keys=True))
            else:
                if args.watch is not None and sys.stdout.isatty():
                    print("\033[2J\033[H", end="")
                print(render_text(snapshot))
            if args.watch is None:
                return 0
            time.sleep(args.watch)
    except KeyboardInterrupt:
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
