"""Capability-gated host broker for Duck's Reaper system-program catalogue.

Reaper remains the policy/control plane. This module is the host execution plane:
it resolves registered applets to installed OS tools or small, auditable adapters.
No command is evaluated by a shell and every child inherits the caller's uid.
"""

from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable, TextIO
import contextlib


SYSTEM_PATH = "/usr/sbin:/usr/bin:/sbin:/bin"
CATALOG_CANDIDATES = (
    Path(os.environ.get("DUCK_SYSTEM_PROGRAM_CATALOG", "")) if os.environ.get("DUCK_SYSTEM_PROGRAM_CATALOG") else None,
    Path("/usr/share/duck/system-programs.v1.json"),
    Path(__file__).resolve().parents[2] / "catalogs" / "system-programs.v1.json",
)
POLICY_CANDIDATES = (
    Path(os.environ.get("DUCK_SYSTEM_PROGRAM_POLICY", "")) if os.environ.get("DUCK_SYSTEM_PROGRAM_POLICY") else None,
    Path("/etc/dak/system-programs-policy.json"),
    Path("/etc/duck/system-programs-policy.json"),
)

# These aliases translate Duck-facing command names into the native Linux
# service/tool interface. Arguments are always appended as individual argv
# elements; no quoting, expansion or shell parser is involved.
COMMAND_ADAPTERS: dict[str, tuple[str, ...]] = {
    "dir": ("ls", "-C"),
    "vdir": ("ls", "-l"),
    "egrep": ("grep", "-E"),
    "fgrep": ("grep", "-F"),
    "iproute": ("ip",),
    "ip-neigh": ("ip", "neigh"),
    "ping6": ("ping", "-6"),
    "netstat": ("ss", "-a"),
    "logread": ("journalctl", "--no-pager"),
    "syslogctl": ("journalctl", "--no-pager"),
    "logdump": ("journalctl", "--no-pager"),
    "bootlog": ("journalctl", "-b", "--no-pager"),
    "bootstat": ("systemd-analyze", "time"),
    "core-dump": ("coredumpctl",),
    "sessionctl": ("loginctl",),
    "clockctl": ("timedatectl",),
    "timezonectl": ("timedatectl",),
    "systemd-boot": ("bootctl",),
    "bootctl-status": ("bootctl", "status"),
    "containerctl": ("podman",),
    "vmctl": ("virsh",),
    "qemu-system": ("qemu-system-x86_64",),
    "powerprofilesctl": ("powerprofilesctl",),
    "pkg-add": ("apt-get", "install"),
    "pkg-remove": ("apt-get", "remove"),
    "pkg-query": ("dpkg-query",),
    "pkg-info": ("apt-cache", "show"),
    "pkg-search": ("apt-cache", "search"),
    "pkg-update": ("apt-get", "update"),
    "pkg-upgrade": ("apt-get", "upgrade"),
    "pkg-verify": ("dpkg", "-V"),
    "pkg-audit": ("apt-get", "check"),
    "pkg-clean": ("apt-get", "clean"),
    "pkg-files": ("dpkg-query", "-L"),
    "pkg-owner": ("dpkg-query", "-S"),
    "pkg-deps": ("apt-cache", "depends"),
    "pkg-repo": ("apt-cache", "policy"),
    "pkg-cache": ("apt-cache",),
    "svc": ("systemctl",),
    "svc-start": ("systemctl", "start"),
    "svc-stop": ("systemctl", "stop"),
    "svc-restart": ("systemctl", "restart"),
    "svc-status": ("systemctl", "status"),
    "svc-enable": ("systemctl", "enable"),
    "svc-disable": ("systemctl", "disable"),
    "svc-mask": ("systemctl", "mask"),
    "svc-unmask": ("systemctl", "unmask"),
    "svc-list": ("systemctl", "list-units", "--type=service"),
    "svc-inspect": ("systemctl", "status"),
    "svc-logs": ("journalctl", "-u"),
    "svc-reload": ("systemctl", "daemon-reload"),
    "svc-reconcile": ("systemctl", "daemon-reload"),
    "restorecon": ("restorecon", "-v"),
    "eventctl": ("journalctl", "--no-pager"),
    "ftrace": ("trace-cmd",),
    "memleak": ("smem",),
    "pkg": ("apt-cache",),
}

SHELL_ONLY = {
    "alias", "unalias", "builtin", "command", "exec", "jobs", "bg", "fg",
    "disown", "waitpid", "newgrp", "logout",
}


@dataclass(frozen=True)
class Program:
    id: str
    name: str
    category: str
    capability: str
    mode: str
    privileged: bool
    summary: str


@dataclass(frozen=True)
class BrokerPolicy:
    allowed_capabilities: frozenset[str]
    allow_privileged: bool = False
    privileged_commands: frozenset[str] = frozenset()
    max_arguments: int = 32
    max_argument_bytes: int = 4096
    timeout_seconds: int = 120


class BrokerError(ValueError):
    """An invalid or unsafe broker input."""


def _first_existing(paths: Iterable[Path | None]) -> Path:
    for path in paths:
        if path is not None and path.is_file():
            return path
    searched = ", ".join(str(path) for path in paths if path is not None)
    raise FileNotFoundError(f"system-program catalogue not found; searched: {searched}")


def load_catalog(path: Path | None = None) -> dict[str, Program]:
    source = path or _first_existing(CATALOG_CANDIDATES)
    if source.is_symlink() or not source.is_file():
        raise BrokerError("catalogue must be a regular, non-symlink file")
    if source.stat().st_size > 2 * 1024 * 1024:
        raise BrokerError("catalogue exceeds 2 MiB")
    try:
        payload = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise BrokerError(f"cannot read catalogue: {error}") from error
    if not isinstance(payload, dict) or payload.get("os") != "Duck":
        raise BrokerError("catalogue has an invalid OS identity")
    entries = payload.get("programs")
    if payload.get("count") != 563 or not isinstance(entries, list) or len(entries) != 563:
        raise BrokerError("catalogue must contain exactly 563 program entries")
    result: dict[str, Program] = {}
    ids: set[str] = set()
    for row in entries:
        if not isinstance(row, dict):
            raise BrokerError("catalogue entry must be an object")
        fields = ("id", "name", "category", "capability", "mode", "privileged", "summary")
        if any(field not in row for field in fields):
            raise BrokerError("catalogue entry is missing a required field")
        name = row["name"]
        if not isinstance(name, str) or not name or any(ch not in "abcdefghijklmnopqrstuvwxyz0123456789.+_-" for ch in name):
            raise BrokerError(f"invalid applet name: {name!r}")
        if name in result or row["id"] in ids:
            raise BrokerError(f"duplicate applet identity: {name}")
        if row["mode"] not in {"reaper-native", "brokered"} or not isinstance(row["privileged"], bool):
            raise BrokerError(f"invalid execution contract for {name}")
        if row["privileged"] and row["mode"] == "reaper-native":
            raise BrokerError(f"privileged applet cannot execute directly: {name}")
        result[name] = Program(
            id=str(row["id"]),
            name=name,
            category=str(row["category"]),
            capability=str(row["capability"]),
            mode=str(row["mode"]),
            privileged=row["privileged"],
            summary=str(row["summary"]),
        )
        ids.add(str(row["id"]))
    if len(ids) != 563:
        raise BrokerError("catalogue IDs are not unique")
    return result


def load_policy(path: Path | None, programs: dict[str, Program]) -> BrokerPolicy:
    source = path
    if source is None:
        source = next((item for item in POLICY_CANDIDATES if item is not None and item.is_file()), None)
    if source is None:
        # A missing policy is safe by default: unprivileged capabilities follow
        # the catalogue and Linux DAC; no privileged command is enabled.
        allowed = frozenset(p.capability for p in programs.values() if not p.privileged)
        return BrokerPolicy(allowed_capabilities=allowed)
    if source.is_symlink() or not source.is_file() or source.stat().st_size > 128 * 1024:
        raise BrokerError("policy must be a regular file no larger than 128 KiB")
    try:
        payload = json.loads(source.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise BrokerError(f"cannot read policy: {error}") from error
    if not isinstance(payload, dict) or payload.get("schema") != "duck.system-programs-policy/v1":
        raise BrokerError("unsupported policy schema")
    allowed = payload.get("allowed_capabilities", [])
    privileged_names = payload.get("privileged_commands", [])
    if not isinstance(allowed, list) or not all(isinstance(x, str) and x for x in allowed):
        raise BrokerError("allowed_capabilities must be an array of non-empty strings")
    if not isinstance(privileged_names, list) or not all(isinstance(x, str) for x in privileged_names):
        raise BrokerError("privileged_commands must be an array of command names")
    unknown = set(privileged_names) - set(programs)
    if unknown:
        raise BrokerError("policy contains unknown privileged applets: " + ", ".join(sorted(unknown)))
    max_arguments = payload.get("max_arguments", 32)
    max_argument_bytes = payload.get("max_argument_bytes", 4096)
    timeout_seconds = payload.get("timeout_seconds", 120)
    if not isinstance(max_arguments, int) or not 1 <= max_arguments <= 128:
        raise BrokerError("max_arguments must be between 1 and 128")
    if not isinstance(max_argument_bytes, int) or not 1 <= max_argument_bytes <= 65536:
        raise BrokerError("max_argument_bytes must be between 1 and 65536")
    if not isinstance(timeout_seconds, int) or not 1 <= timeout_seconds <= 3600:
        raise BrokerError("timeout_seconds must be between 1 and 3600")
    if not isinstance(payload.get("allow_privileged", False), bool):
        raise BrokerError("allow_privileged must be a boolean")
    return BrokerPolicy(
        allowed_capabilities=frozenset(allowed),
        allow_privileged=payload.get("allow_privileged", False),
        privileged_commands=frozenset(privileged_names),
        max_arguments=max_arguments,
        max_argument_bytes=max_argument_bytes,
        timeout_seconds=timeout_seconds,
    )


def safe_child_environment() -> dict[str, str]:
    allowed = {
        "HOME", "USER", "LOGNAME", "LANG", "LANGUAGE", "TERM", "TMPDIR",
        "DISPLAY", "WAYLAND_DISPLAY", "XDG_RUNTIME_DIR", "DBUS_SESSION_BUS_ADDRESS",
        "SSH_AUTH_SOCK",
    }
    clean = {key: value for key, value in os.environ.items() if key in allowed and "\x00" not in value}
    clean["PATH"] = SYSTEM_PATH
    clean.setdefault("LANG", "C.UTF-8")
    return clean


class SystemProgramBroker:
    def __init__(
        self,
        catalog_path: Path | None = None,
        policy_path: Path | None = None,
        system_path: str = SYSTEM_PATH,
        stdout: TextIO | None = None,
        stderr: TextIO | None = None,
    ) -> None:
        self.programs = load_catalog(catalog_path)
        self.policy = load_policy(policy_path, self.programs)
        self.system_path = system_path
        self.stdout = stdout or sys.stdout
        self.stderr = stderr or sys.stderr
        self._busybox_applets: set[str] | None = None

    def _diagnostic(self, message: str) -> None:
        print(f"duck-system: {message}", file=self.stderr)

    def _validate_argv(self, argv: list[str]) -> None:
        if len(argv) > self.policy.max_arguments:
            raise BrokerError(f"too many arguments (maximum {self.policy.max_arguments})")
        for argument in argv:
            if not isinstance(argument, str) or "\x00" in argument:
                raise BrokerError("arguments must be NUL-free strings")
            if len(argument.encode("utf-8")) > self.policy.max_argument_bytes:
                raise BrokerError(f"argument exceeds {self.policy.max_argument_bytes} bytes")

    def _builtin(self, name: str, argv: list[str]) -> int:
        if name == "true":
            return 0
        if name == "false":
            return 1
        if name == "version":
            print("Duck 0.1.0 — Reaper system userland (563 applets)", file=self.stdout)
            return 0
        if name == "help":
            if not argv:
                print("Usage: duck-system <program> [arguments...]", file=self.stdout)
                print("Inspect all applets with: duck-system --list", file=self.stdout)
                print("Use a command name directly through /usr/local/bin applet links.", file=self.stdout)
                return 0
            program = self.programs.get(argv[0])
            if program is None:
                self._diagnostic(f"unknown applet: {argv[0]}")
                return 127
            print(f"{program.name} [{program.id}] — {program.summary}", file=self.stdout)
            print(f"category={program.category} capability={program.capability} privileged={str(program.privileged).lower()}", file=self.stdout)
            return 0
        return 127

    def _custom(self, name: str, argv: list[str]) -> int | None:
        if name == "meminfo":
            path = Path("/proc/meminfo")
            if not path.is_file():
                self._diagnostic("/proc/meminfo is unavailable on this kernel")
                return 69
            self.stdout.write(path.read_text(encoding="utf-8", errors="replace"))
            return 0
        if name == "memory-pressure":
            path = Path("/proc/pressure/memory")
            if not path.is_file():
                self._diagnostic("kernel PSI memory pressure interface is unavailable")
                return 69
            self.stdout.write(path.read_text(encoding="utf-8", errors="replace"))
            return 0
        if name in {"healthctl", "statusctl", "reportctl", "sysinfo-snapshot", "metrics", "metricctl"}:
            report: dict[str, Any] = {
                "os": "Duck",
                "uptime_seconds": None,
                "load_average": None,
                "cpu_count": os.cpu_count(),
                "memory": {},
                "root_filesystem": {},
            }
            try:
                report["uptime_seconds"] = float(Path("/proc/uptime").read_text().split()[0])
            except (OSError, ValueError, IndexError):
                pass
            try:
                report["load_average"] = os.getloadavg()
            except (AttributeError, OSError):
                pass
            try:
                for line in Path("/proc/meminfo").read_text(encoding="ascii").splitlines():
                    key, _, value = line.partition(":")
                    if key in {"MemTotal", "MemAvailable", "SwapTotal", "SwapFree"}:
                        report["memory"][key] = value.strip()
            except OSError:
                pass
            try:
                disk = shutil.disk_usage("/")
                report["root_filesystem"] = {
                    "total_bytes": disk.total,
                    "used_bytes": disk.used,
                    "free_bytes": disk.free,
                }
            except OSError:
                pass
            print(json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2), file=self.stdout)
            return 0
        if name == "oomscore":
            if len(argv) > 1:
                self._diagnostic("Usage: oomscore [PID]")
                return 2
            try:
                pid = int(argv[0]) if argv else os.getpid()
                if pid <= 0:
                    raise ValueError("PID must be positive")
                score = Path(f"/proc/{pid}/oom_score").read_text(encoding="ascii").strip()
                adjustment = Path(f"/proc/{pid}/oom_score_adj").read_text(encoding="ascii").strip()
            except (OSError, ValueError) as error:
                self._diagnostic(f"cannot inspect OOM score: {error}")
                return 1
            print(f"pid={pid} oom_score={score} oom_score_adj={adjustment}", file=self.stdout)
            return 0
        if name in {"backup", "backupctl", "snapshot", "snapshotctl", "checkpoint"}:
            return self._create_snapshot(name, argv)
        if name in SHELL_ONLY:
            self._diagnostic(f"{name} is a shell builtin/control word, not a standalone process")
            return 2
        return None

    def _create_snapshot(self, name: str, argv: list[str]) -> int:
        if len(argv) != 2 or argv[0] in {"-h", "--help"}:
            print(f"Usage: {name} SOURCE DESTINATION.tar.gz", file=self.stdout)
            return 0 if argv and argv[0] in {"-h", "--help"} else 2
        source_arg = Path(argv[0]).expanduser()
        destination_arg = Path(argv[1]).expanduser()
        if source_arg.is_symlink():
            self._diagnostic("snapshot source must not be a symlink")
            return 2
        try:
            source = source_arg.resolve(strict=True)
            parent = destination_arg.parent.resolve(strict=True)
            destination = parent / destination_arg.name
            if not source.exists() or not parent.is_dir():
                raise OSError("source or destination directory does not exist")
            if destination.exists() or destination.is_symlink():
                raise FileExistsError(destination)
            try:
                destination.relative_to(source)
            except ValueError:
                pass
            else:
                raise BrokerError("snapshot destination cannot be inside the source tree")
            descriptor, temporary_name = tempfile.mkstemp(
                prefix=f".{destination.name}.",
                suffix=".tmp",
                dir=parent,
            )
            temporary = Path(temporary_name)
            try:
                with os.fdopen(descriptor, "wb") as stream:
                    with tarfile.open(fileobj=stream, mode="w:gz") as archive:
                        archive.add(source, arcname=source.name, recursive=True)
                    stream.flush()
                    os.fsync(stream.fileno())
                # A hard link publishes the completed file atomically and fails
                # when the destination already exists; os.replace would overwrite.
                os.link(temporary, destination, follow_symlinks=False)
                temporary.unlink()
                directory_fd = os.open(parent, os.O_RDONLY | getattr(os, "O_DIRECTORY", 0))
                try:
                    os.fsync(directory_fd)
                finally:
                    os.close(directory_fd)
            except Exception:
                with contextlib.suppress(OSError):
                    os.close(descriptor)
                with contextlib.suppress(OSError):
                    temporary.unlink()
                raise
        except (OSError, BrokerError) as error:
            self._diagnostic(f"cannot create snapshot: {error}")
            return 1
        print(destination, file=self.stdout)
        return 0

    def _busybox_has(self, applet: str, busybox: str) -> bool:
        if self._busybox_applets is None:
            try:
                result = subprocess.run(
                    [busybox, "--list"],
                    check=False,
                    capture_output=True,
                    text=True,
                    timeout=2,
                    env=safe_child_environment(),
                )
                self._busybox_applets = set(result.stdout.split()) if result.returncode == 0 else set()
            except (OSError, subprocess.TimeoutExpired):
                self._busybox_applets = set()
        return applet in self._busybox_applets

    def _resolve(self, name: str, argv: list[str]) -> list[str] | None:
        if name == "pkg" and argv:
            subcommand, *rest = argv
            pkg_map = {
                "add": ("apt-get", "install"),
                "install": ("apt-get", "install"),
                "remove": ("apt-get", "remove"),
                "delete": ("apt-get", "purge"),
                "update": ("apt-get", "update"),
                "upgrade": ("apt-get", "upgrade"),
                "search": ("apt-cache", "search"),
                "info": ("apt-cache", "show"),
                "query": ("dpkg-query",),
                "clean": ("apt-get", "clean"),
            }
            if subcommand not in pkg_map:
                self._diagnostic("pkg actions: add, install, remove, delete, update, upgrade, search, info, query, clean")
                return []
            prefix = pkg_map[subcommand]
            binary = shutil.which(prefix[0], path=self.system_path)
            return [binary, *prefix[1:], *rest] if binary else None

        prefix = COMMAND_ADAPTERS.get(name, (name,))
        binary = shutil.which(prefix[0], path=self.system_path)
        if binary:
            return [binary, *prefix[1:], *argv]
        busybox = shutil.which("busybox", path=self.system_path)
        if busybox and self._busybox_has(name, busybox):
            return [busybox, name, *argv]
        return None

    def execute(self, name: str, argv: list[str]) -> int:
        if name not in self.programs:
            self._diagnostic(f"unknown applet: {name}")
            return 127
        program = self.programs[name]
        try:
            self._validate_argv(argv)
        except BrokerError as error:
            self._diagnostic(str(error))
            return 2
        if program.capability not in self.policy.allowed_capabilities:
            self._diagnostic(f"denied: capability {program.capability} is not granted")
            return 126
        if program.privileged:
            if os.geteuid() != 0:
                self._diagnostic("denied: privileged system applet requires root execution")
                return 126
            if not self.policy.allow_privileged or name not in self.policy.privileged_commands:
                self._diagnostic("denied: privileged command is not enabled in /etc/dak/system-programs-policy.json")
                return 126
        if program.mode == "reaper-native":
            return self._builtin(name, argv)

        custom = self._custom(name, argv)
        if custom is not None:
            return custom

        command = self._resolve(name, argv)
        if command == []:
            return 2
        if command is None:
            self._diagnostic(f"provider unavailable: no installed executable or native adapter for {name}")
            return 127
        capture_streams = False
        try:
            self.stdout.fileno()
            self.stderr.fileno()
        except (AttributeError, OSError, ValueError):
            # In tests or embedding hosts StringIO-like streams have no OS fd.
            # Capture only in that case; terminal applets retain interactive TTYs.
            capture_streams = True
        run_options: dict[str, Any] = {
            "check": False,
            "shell": False,
            "env": safe_child_environment(),
            "timeout": self.policy.timeout_seconds,
        }
        if capture_streams:
            run_options.update({
                "capture_output": True,
                "text": True,
                "encoding": "utf-8",
                "errors": "replace",
            })
        else:
            run_options.update({"stdout": self.stdout, "stderr": self.stderr})
        try:
            completed = subprocess.run(command, **run_options)
            if capture_streams:
                self.stdout.write(completed.stdout or "")
                self.stderr.write(completed.stderr or "")
        except subprocess.TimeoutExpired:
            self._diagnostic(f"{name} exceeded the {self.policy.timeout_seconds}s execution limit")
            return 124
        except FileNotFoundError:
            self._diagnostic(f"provider disappeared while dispatching {name}")
            return 127
        except PermissionError as error:
            self._diagnostic(f"cannot execute {name}: {error}")
            return 126
        except OSError as error:
            self._diagnostic(f"cannot dispatch {name}: {error}")
            return 126
        return int(completed.returncode)

    def list_programs(self, category: str | None = None) -> int:
        for program in self.programs.values():
            if category is None or program.category == category:
                state = "root-gated" if program.privileged else program.mode
                print(f"{program.name:22} {program.category:16} {state}", file=self.stdout)
        return 0


def main(argv: list[str] | None = None) -> int:
    arguments = list(sys.argv[1:] if argv is None else argv)
    invoked_as = Path(sys.argv[0]).name
    forced_applet: str | None = None
    if invoked_as not in {"duck-system", "cli.py", "__main__.py"}:
        forced_applet = invoked_as
    elif arguments and arguments[0] == "--applet":
        if len(arguments) < 2:
            print("duck-system: --applet requires a command name", file=sys.stderr)
            return 2
        forced_applet = arguments[1]
        arguments = arguments[2:]

    try:
        broker = SystemProgramBroker()
    except (BrokerError, OSError) as error:
        print(f"duck-system: {error}", file=sys.stderr)
        return 78

    if forced_applet is not None:
        return broker.execute(forced_applet, arguments)
    if not arguments or arguments[0] in {"-h", "--help"}:
        return broker.execute("help", [])
    if arguments[0] == "--list":
        return broker.list_programs(arguments[1] if len(arguments) > 1 else None)
    if arguments[0] == "--version":
        return broker.execute("version", [])
    if arguments[0] == "info" and len(arguments) == 2:
        return broker.execute("help", [arguments[1]])
    return broker.execute(arguments[0], arguments[1:])
