#!/usr/bin/env python3
"""Watch one trusted Linux directory and run one fixed command in a sandbox.

The command comes only from a private configuration file; filenames never
select executables or command fragments. Input is copied through O_NOFOLLOW
into a private, read-only job directory before it enters Bubblewrap.
"""
from __future__ import annotations

import argparse
import ctypes
import errno
import json
import os
import shutil
import signal
import stat
import struct
import subprocess
import sys
import tempfile
import time
from collections import deque
from pathlib import Path
from typing import Any

IN_CLOSE_WRITE = 0x00000008
IN_MOVED_TO = 0x00000080
IN_Q_OVERFLOW = 0x00004000
IN_IGNORED = 0x00008000
IN_DELETE_SELF = 0x00000400
IN_MOVE_SELF = 0x00000800
_EVENT_HEADER = struct.Struct("iIII")
_SANDBOX = Path(__file__).with_name("duck-sandbox.py")
_SHELLS = {"sh", "bash", "dash", "zsh", "fish", "csh", "tcsh"}
_EXEC_ROOTS = ("/usr/bin/", "/bin/", "/usr/sbin/", "/sbin/")
_STOP = False


def _stop(_signum: int, _frame: object) -> None:
    global _STOP
    _STOP = True


def _read_private_config(path: str) -> dict[str, Any]:
    config_path = Path(path)
    if not config_path.is_absolute():
        raise ValueError("configuration path must be absolute")
    fd = os.open(config_path, os.O_RDONLY | getattr(os, "O_CLOEXEC", 0) | getattr(os, "O_NOFOLLOW", 0))
    try:
        info = os.fstat(fd)
        if not stat.S_ISREG(info.st_mode) or info.st_uid != os.geteuid() or info.st_mode & 0o022:
            raise ValueError("configuration must be a private regular file owned by this user")
        if info.st_size > 32768:
            raise ValueError("configuration exceeds 32 KiB")
        chunks = []
        while True:
            block = os.read(fd, 8192)
            if not block:
                break
            chunks.append(block)
        raw = b"".join(chunks)
    finally:
        os.close(fd)
    value = json.loads(raw.decode("utf-8"))
    if not isinstance(value, dict) or value.get("version") != 1:
        raise ValueError("unsupported configuration version")
    allowed = {
        "version", "watch_directory", "match_suffixes", "command",
        "max_file_bytes", "wall_seconds", "cpu_seconds", "memory_mib",
        "process_count", "max_runs_per_minute",
    }
    if set(value) - allowed:
        raise ValueError("configuration contains unknown keys")
    return value


def _validate_config(config: dict[str, Any]) -> tuple[Path, tuple[str, ...], list[str], dict[str, int]]:
    raw_directory = config.get("watch_directory")
    if not isinstance(raw_directory, str) or not Path(raw_directory).is_absolute():
        raise ValueError("watch_directory must be an absolute path")
    directory = Path(raw_directory)
    resolved = directory.resolve(strict=True)
    if directory != resolved:
        raise ValueError("watch_directory must not traverse symlinks")
    info = resolved.stat()
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.geteuid() or info.st_mode & 0o022:
        raise ValueError("watch_directory must be a user-owned, non-writable-by-others directory")

    suffixes = config.get("match_suffixes")
    if not isinstance(suffixes, list) or not suffixes:
        raise ValueError("match_suffixes must be a non-empty list")
    safe_suffixes: list[str] = []
    for suffix in suffixes:
        if not isinstance(suffix, str) or not suffix.startswith(".") or len(suffix) > 24:
            raise ValueError("each suffix must be a short extension beginning with a dot")
        if not all(ch.isalnum() or ch in "._-" for ch in suffix):
            raise ValueError("unsafe suffix")
        safe_suffixes.append(suffix)

    command = config.get("command")
    if not isinstance(command, list) or not command or any(not isinstance(x, str) or "\0" in x for x in command):
        raise ValueError("command must be a non-empty argv array")
    if sum(item.count("{file}") for item in command) != 1:
        raise ValueError("command must contain exactly one {file} placeholder")
    executable = command[0]
    if not os.path.isabs(executable):
        raise ValueError("command executable must be an absolute path")
    resolved_executable = os.path.realpath(executable)
    if not any(resolved_executable.startswith(root) for root in _EXEC_ROOTS):
        raise ValueError("command executable must resolve inside /usr/bin, /bin, /usr/sbin or /sbin")
    if Path(resolved_executable).name.lower() in _SHELLS:
        raise ValueError("shell interpreters are not accepted by inotify-exec")
    if not os.path.isfile(resolved_executable) or not os.access(resolved_executable, os.X_OK):
        raise ValueError("command executable is unavailable")

    limits = {
        "max_file_bytes": int(config.get("max_file_bytes", 64 * 1024 * 1024)),
        "wall_seconds": int(config.get("wall_seconds", 120)),
        "cpu_seconds": int(config.get("cpu_seconds", 60)),
        "memory_mib": int(config.get("memory_mib", 1024)),
        "process_count": int(config.get("process_count", 16)),
        "max_runs_per_minute": int(config.get("max_runs_per_minute", 10)),
    }
    bounds = {
        "max_file_bytes": (1, 1024 * 1024 * 1024),
        "wall_seconds": (1, 3600),
        "cpu_seconds": (1, 600),
        "memory_mib": (64, 16384),
        "process_count": (1, 256),
        "max_runs_per_minute": (1, 100),
    }
    for key, (minimum, maximum) in bounds.items():
        if limits[key] < minimum or limits[key] > maximum:
            raise ValueError(f"{key} must be between {minimum} and {maximum}")
    return resolved, tuple(safe_suffixes), command, limits


def _inotify_open() -> int:
    libc = ctypes.CDLL(None, use_errno=True)
    libc.inotify_init1.argtypes = [ctypes.c_int]
    libc.inotify_init1.restype = ctypes.c_int
    fd = libc.inotify_init1(os.O_CLOEXEC | os.O_NONBLOCK)
    if fd < 0:
        error = ctypes.get_errno()
        raise OSError(error, os.strerror(error))
    return int(fd)


def _copy_stable_input(directory: Path, filename: str, suffixes: tuple[str, ...],
                       max_bytes: int, staging: Path,
                       expected_identity: tuple[int, int] | None = None) -> str | None:
    if not filename or filename in (".", "..") or "/" in filename or "\\" in filename:
        return None
    suffix = Path(filename).suffix
    if suffix not in suffixes:
        return None
    source_path = directory / filename
    flags = os.O_RDONLY | getattr(os, "O_CLOEXEC", 0) | getattr(os, "O_NOFOLLOW", 0)
    try:
        source_fd = os.open(source_path, flags)
    except OSError:
        return None

    destination_fd = -1
    try:
        before = os.fstat(source_fd)
        if not stat.S_ISREG(before.st_mode) or before.st_uid != os.geteuid():
            return None
        if expected_identity is not None and (before.st_dev, before.st_ino) != expected_identity:
            return None
        if before.st_size < 0 or before.st_size > max_bytes:
            return None
        staged_name = "input" + suffix
        destination_path = staging / staged_name
        destination_fd = os.open(
            destination_path,
            os.O_WRONLY | os.O_CREAT | os.O_EXCL |
            getattr(os, "O_CLOEXEC", 0) | getattr(os, "O_NOFOLLOW", 0),
            0o400,
        )
        remaining = max_bytes
        while remaining > 0:
            chunk = os.read(source_fd, min(65536, remaining))
            if not chunk:
                break
            view = memoryview(chunk)
            while view:
                written = os.write(destination_fd, view)
                if written <= 0:
                    raise OSError(errno.EIO, "short write while staging inotify input")
                view = view[written:]
            remaining -= len(chunk)
        if remaining == 0 and os.read(source_fd, 1):
            return None
        after = os.fstat(source_fd)
        stable_fields_before = (before.st_dev, before.st_ino, before.st_size, before.st_mtime_ns, before.st_ctime_ns)
        stable_fields_after = (after.st_dev, after.st_ino, after.st_size, after.st_mtime_ns, after.st_ctime_ns)
        if stable_fields_before != stable_fields_after:
            return None
        os.fsync(destination_fd)
        os.fchmod(destination_fd, 0o400)
        return staged_name
    except OSError:
        return None
    finally:
        if destination_fd >= 0:
            os.close(destination_fd)
        os.close(source_fd)


def _run_sandbox(staging: Path, command_argv: list[str], limits: dict[str, int]) -> int:
    invocation = [
        sys.executable, str(_SANDBOX),
        "--workspace", str(staging),
        "--wall-seconds", str(limits["wall_seconds"]),
        "--cpu-seconds", str(limits["cpu_seconds"]),
        "--memory-mib", str(limits["memory_mib"]),
        "--file-size-mib", "256",
        "--process-count", str(limits["process_count"]),
        "--",
        *command_argv,
    ]
    try:
        result = subprocess.run(
            invocation,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=False,
            close_fds=True,
            timeout=limits["wall_seconds"] + 15,
            env={"PATH": "/usr/bin:/bin", "LANG": "C.UTF-8", "LC_ALL": "C.UTF-8"},
        )
        return int(result.returncode)
    except subprocess.TimeoutExpired:
        return 124
    except OSError:
        return 126


def process_file(directory: Path, filename: str, suffixes: tuple[str, ...],
                 command: list[str], limits: dict[str, int],
                 expected_identity: tuple[int, int] | None = None) -> int | None:
    with tempfile.TemporaryDirectory(prefix="dak-inotify-job-") as temporary:
        staging = Path(temporary)
        os.chmod(staging, 0o700)
        staged_name = _copy_stable_input(
            directory, filename, suffixes, limits["max_file_bytes"], staging,
            expected_identity
        )
        if staged_name is None:
            return None
        adjusted_command = [
            item.replace("{file}", "/workspace/" + staged_name)
            for item in command
        ]
        return _run_sandbox(staging, adjusted_command, limits)


def watch(config: dict[str, Any], once: bool = False) -> int:
    directory, suffixes, command, limits = _validate_config(config)
    fd = _inotify_open()
    try:
        libc = ctypes.CDLL(None, use_errno=True)
        libc.inotify_add_watch.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_uint32]
        libc.inotify_add_watch.restype = ctypes.c_int
        watch_descriptor = libc.inotify_add_watch(
            fd, os.fsencode(directory), IN_CLOSE_WRITE | IN_MOVED_TO |
            IN_DELETE_SELF | IN_MOVE_SELF
        )
        if watch_descriptor < 0:
            error = ctypes.get_errno()
            raise OSError(error, os.strerror(error))

        run_times: deque[float] = deque()
        seen: dict[tuple[int, int, int, int], float] = {}
        signal.signal(signal.SIGINT, _stop)
        signal.signal(signal.SIGTERM, _stop)

        while not _STOP:
            ready = __import__("select").select([fd], [], [], 1.0)[0]
            if not ready:
                continue
            try:
                data = os.read(fd, 65536)
            except BlockingIOError:
                continue
            offset = 0
            while offset + _EVENT_HEADER.size <= len(data):
                wd, mask, cookie, name_length = _EVENT_HEADER.unpack_from(data, offset)
                offset += _EVENT_HEADER.size
                name_bytes = data[offset:offset + name_length]
                offset += name_length
                if mask & IN_Q_OVERFLOW:
                    print("[inotify-exec] event queue overflow; manual rescan required", file=sys.stderr)
                    continue
                if wd != watch_descriptor:
                    continue
                if mask & (IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF):
                    print("[inotify-exec] watched directory changed; stopping", file=sys.stderr)
                    return 2
                if not mask & (IN_CLOSE_WRITE | IN_MOVED_TO):
                    continue
                name = os.fsdecode(name_bytes.split(b"\0", 1)[0])
                if not name or Path(name).suffix not in suffixes:
                    continue

                try:
                    file_stat = os.stat(directory / name, follow_symlinks=False)
                except OSError:
                    continue
                if not stat.S_ISREG(file_stat.st_mode):
                    continue
                identity = (file_stat.st_dev, file_stat.st_ino, file_stat.st_mtime_ns, file_stat.st_ctime_ns)
                now = time.monotonic()
                if identity in seen and now - seen[identity] < 5.0:
                    continue
                seen[identity] = now
                for key, timestamp in list(seen.items()):
                    if now - timestamp > 60.0:
                        seen.pop(key, None)

                while run_times and now - run_times[0] > 60.0:
                    run_times.popleft()
                if len(run_times) >= limits["max_runs_per_minute"]:
                    print("[inotify-exec] rate limit reached; event skipped", file=sys.stderr)
                    continue
                run_times.append(now)

                result = process_file(
                    directory, name, suffixes, command, limits,
                    (file_stat.st_dev, file_stat.st_ino)
                )
                if result is not None:
                    print(f"[inotify-exec] sandbox_exit={result}", file=sys.stderr)
                    if once:
                        return result
        return 0
    finally:
        os.close(fd)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", required=True, help="absolute path to a private JSON configuration")
    parser.add_argument("--once", action="store_true", help="exit after the first accepted event")
    args = parser.parse_args(argv)
    if sys.platform != "linux":
        print("inotify-exec: Linux inotify and namespace support are required", file=sys.stderr)
        return 2
    if os.geteuid() == 0:
        print("inotify-exec: refusing root execution", file=sys.stderr)
        return 2
    try:
        config = _read_private_config(args.config)
        return watch(config, args.once)
    except (OSError, ValueError, json.JSONDecodeError) as error:
        print(f"inotify-exec: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
