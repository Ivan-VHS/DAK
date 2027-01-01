#!/usr/bin/env python3
"""Run a fixed argv command in a rootless Bubblewrap isolation boundary.

This is a host-Linux sandbox using kernel namespaces, not a claim that the
experimental DAK kernel already implements general application isolation.
There is deliberately no unsandboxed fallback.
"""
from __future__ import annotations

import argparse
import ctypes
import os
import resource
import shutil
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

_LIMITS = {
    "wall_seconds": (1, 3600),
    "cpu_seconds": (1, 600),
    "memory_mib": (64, 16384),
    "file_size_mib": (1, 4096),
    "process_count": (1, 256),
}


def validate_limits(args: argparse.Namespace) -> None:
    for field, (minimum, maximum) in _LIMITS.items():
        value = getattr(args, field)
        if not isinstance(value, int) or value < minimum or value > maximum:
            raise ValueError(f"--{field.replace('_', '-')} must be between {minimum} and {maximum}")


def resolve_workspace(raw_path: str | Path) -> Path:
    raw = Path(raw_path)
    if not raw.is_absolute():
        raise ValueError("workspace must be an absolute path")
    resolved = raw.resolve(strict=True)
    if raw != resolved:
        raise ValueError("workspace path must not contain symlink or parent-traversal components")
    info = resolved.stat()
    if not stat.S_ISDIR(info.st_mode):
        raise ValueError("workspace must be a directory")
    if info.st_uid != os.geteuid():
        raise ValueError("workspace must be owned by the invoking user")
    if info.st_mode & 0o022:
        raise ValueError("workspace must not be group- or world-writable")
    return resolved


def _append_readonly_mount(command: list[str], host_path: str) -> None:
    if os.path.exists(host_path):
        command.extend(["--ro-bind-try", host_path, host_path])


def build_command(
    bwrap: str,
    workspace: Path,
    home: Path,
    argv: list[str],
    read_only: bool,
) -> list[str]:
    command = [
        bwrap,
        "--die-with-parent",
        "--new-session",
        "--unshare-all",
        "--proc", "/proc",
        "--dev", "/dev",
        "--tmpfs", "/tmp",
        "--tmpfs", "/run",
        "--tmpfs", "/var/tmp",
        "--dir", "/home",
        "--bind", str(home), "/home/agent",
        "--ro-bind", "/usr", "/usr",
    ]
    for system_path in ("/bin", "/sbin", "/lib", "/lib64"):
        _append_readonly_mount(command, system_path)

    command.extend(["--dir", "/etc", "--dir", "/etc/ssl"])
    for config_path in (
        "/etc/ld.so.cache",
        "/etc/nsswitch.conf",
        "/etc/passwd",
        "/etc/group",
        "/etc/localtime",
        "/etc/ssl/certs",
    ):
        _append_readonly_mount(command, config_path)

    command.extend(["--dir", "/workspace"])
    if read_only:
        command.extend(["--ro-bind", str(workspace), "/workspace"])
    else:
        command.extend(["--bind", str(workspace), "/workspace"])

    command.extend([
        "--chdir", "/workspace",
        "--clearenv",
        "--setenv", "PATH", "/usr/bin:/bin",
        "--setenv", "HOME", "/home/agent",
        "--setenv", "LANG", "C.UTF-8",
        "--setenv", "LC_ALL", "C.UTF-8",
        "--setenv", "TERM", "xterm",
        "--",
        *argv,
    ])
    return command


def _install_limits(cpu_seconds: int, memory_mib: int, file_size_mib: int, process_count: int) -> None:
    resource.setrlimit(resource.RLIMIT_CPU, (cpu_seconds, cpu_seconds))
    resource.setrlimit(resource.RLIMIT_FSIZE, (file_size_mib * 1024 * 1024,) * 2)
    resource.setrlimit(resource.RLIMIT_NOFILE, (64, 64))
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    if hasattr(resource, "RLIMIT_NPROC"):
        resource.setrlimit(resource.RLIMIT_NPROC, (process_count, process_count))
    if hasattr(resource, "RLIMIT_AS"):
        memory_bytes = memory_mib * 1024 * 1024
        resource.setrlimit(resource.RLIMIT_AS, (memory_bytes, memory_bytes))

    # PR_SET_NO_NEW_PRIVS: inherited by the sandboxed command and cannot be undone.
    libc = ctypes.CDLL(None, use_errno=True)
    if libc.prctl(38, 1, 0, 0, 0) != 0:
        error = ctypes.get_errno()
        raise OSError(error, os.strerror(error))


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--writable-workspace", action="store_true",
                        help="explicitly allow writes inside the mounted workspace")
    parser.add_argument("--wall-seconds", type=int, default=300)
    parser.add_argument("--cpu-seconds", type=int, default=60)
    parser.add_argument("--memory-mib", type=int, default=2048)
    parser.add_argument("--file-size-mib", type=int, default=256)
    parser.add_argument("--process-count", type=int, default=32)
    parser.add_argument("--bwrap", default="bwrap")
    parser.add_argument("command", nargs=argparse.REMAINDER)
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = _parser()
    args = parser.parse_args(argv)
    command_argv = list(args.command)
    if command_argv and command_argv[0] == "--":
        command_argv.pop(0)
    if not command_argv:
        parser.error("provide a command after --")
    if any("\0" in item for item in command_argv):
        parser.error("command arguments must not contain NUL bytes")

    shell_names = {"sh", "bash", "dash", "zsh", "fish", "csh", "tcsh"}
    if Path(command_argv[0]).name.lower() in shell_names:
        parser.error("shell execution is not accepted; provide a fixed executable and argv")

    if sys.platform != "linux":
        print("dak-sandbox: Linux namespaces are required; refusing an unsandboxed fallback", file=sys.stderr)
        return 2
    if os.geteuid() == 0:
        print("dak-sandbox: refusing root execution; use an unprivileged account", file=sys.stderr)
        return 2

    try:
        validate_limits(args)
        workspace = resolve_workspace(args.workspace)
    except (OSError, ValueError) as error:
        print(f"dak-sandbox: {error}", file=sys.stderr)
        return 2

    bwrap = shutil.which(args.bwrap)
    if bwrap is None:
        print("dak-sandbox: Bubblewrap is unavailable; refusing an unsandboxed fallback", file=sys.stderr)
        return 2

    try:
        with tempfile.TemporaryDirectory(prefix="dak-agent-home-") as home_dir:
            home = Path(home_dir)
            os.chmod(home, 0o700)
            sandbox_command = build_command(
                bwrap, workspace, home, command_argv, not args.writable_workspace
            )
            try:
                result = subprocess.run(
                    sandbox_command,
                    check=False,
                    timeout=args.wall_seconds,
                    close_fds=True,
                    env={"PATH": "/usr/bin:/bin", "LANG": "C.UTF-8", "LC_ALL": "C.UTF-8"},
                    preexec_fn=lambda: _install_limits(
                        args.cpu_seconds, args.memory_mib,
                        args.file_size_mib, args.process_count
                    ),
                )
                return int(result.returncode)
            except subprocess.TimeoutExpired:
                print("dak-sandbox: wall-clock limit exceeded", file=sys.stderr)
                return 124
            except OSError as error:
                print(f"dak-sandbox: sandbox could not start: {error}", file=sys.stderr)
                return 126
    except OSError as error:
        print(f"dak-sandbox: temporary environment failed: {error}", file=sys.stderr)
        return 126


if __name__ == "__main__":
    raise SystemExit(main())
