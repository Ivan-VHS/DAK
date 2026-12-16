"""DAK broker for verified IVHS user-space application packages.

This is separate from AUR system-image updates. It installs only under the
current user's DAK application-data root; no privilege elevation, system
package manager, package hooks, drivers or service changes are performed.
"""
from __future__ import annotations

import argparse
import ctypes
import ctypes.util
import hashlib
import json
import os
import platform
import posixpath
import re
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import time
import zipfile
from pathlib import Path, PurePosixPath
from typing import Any, Callable

REQUEST_SCHEMA = "dak.ivhs.app-install-request.v1"
STATE_SCHEMA = "dak.ivhs.app-install-state.v1"
MAX_REQUEST_BYTES = 64 * 1024
MAX_ARCHIVE_BYTES = 1024 * 1024 * 1024
MAX_UNPACKED_BYTES = 2 * 1024 * 1024 * 1024
MAX_FILE_BYTES = 512 * 1024 * 1024
MAX_ENTRIES = 100_000
MAX_COMPRESSION_RATIO = 1000
CHUNK_SIZE = 1024 * 1024

_ID_RE = re.compile(r"^[a-z][a-z0-9._-]{0,63}$")
_VERSION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9.+_-]{0,63}$")
_REPOSITORY_RE = re.compile(r"^Ivan-VHS/[A-Za-z0-9._-]+$")
_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
_TARGET_RE = re.compile(r"^[a-z0-9]+-[a-z0-9_]+$")


class AppInstallError(ValueError):
    """An app package, trust, host or transaction contract was violated."""


class _NativeManifest(ctypes.Structure):
    _fields_ = [
        ("abi_version", ctypes.c_uint32),
        ("struct_size", ctypes.c_uint32),
        ("package_id", ctypes.c_char * 64),
        ("version", ctypes.c_char * 64),
        ("target", ctypes.c_char * 48),
        ("repository", ctypes.c_char * 128),
        ("sha256", ctypes.c_char * 65),
        ("release_sequence", ctypes.c_uint64),
        ("payload_size", ctypes.c_uint64),
        ("security_epoch", ctypes.c_uint32),
        ("format_version", ctypes.c_uint32),
    ]


class _NativePolicy(ctypes.Structure):
    _fields_ = [
        ("abi_version", ctypes.c_uint32),
        ("struct_size", ctypes.c_uint32),
        ("expected_target", ctypes.c_char * 48),
        ("installed_sequence", ctypes.c_uint64),
        ("maximum_payload_size", ctypes.c_uint64),
        ("minimum_security_epoch", ctypes.c_uint32),
        ("reserved", ctypes.c_uint32),
    ]


def host_target() -> str:
    name = platform.system().lower()
    os_id = "windows" if name.startswith("win") else "macos" if name == "darwin" else name
    machine = platform.machine().lower().replace("-", "_")
    aliases = {
        "amd64": "x86_64", "x64": "x86_64", "x86_64": "x86_64",
        "i386": "x86", "i686": "x86", "x86": "x86",
        "arm64": "aarch64", "aarch64": "aarch64",
        "armv7l": "armv7", "armv7": "armv7",
        "riscv64": "riscv64", "ppc64le": "ppc64le", "s390x": "s390x",
    }
    return f"{os_id}-{aliases.get(machine, 'unknown')}"


def default_app_root() -> Path:
    os_id = host_target().split("-", 1)[0]
    if os_id == "windows":
        base = os.environ.get("LOCALAPPDATA") or str(Path.home() / "AppData" / "Local")
        return Path(base) / "DAK" / "Applications"
    if os_id == "macos":
        return Path.home() / "Library" / "Application Support" / "DAK" / "Applications"
    data_home = os.environ.get("XDG_DATA_HOME")
    if data_home and Path(data_home).is_absolute():
        return Path(data_home) / "DAK" / "applications"
    return Path.home() / ".local" / "share" / "DAK" / "applications"


def _text(value: Any, label: str, limit: int, pattern: re.Pattern[str] | None = None) -> str:
    if not isinstance(value, str) or not value or len(value) > limit:
        raise AppInstallError(f"{label} must be non-empty text of at most {limit} characters")
    if any(ord(char) < 32 for char in value):
        raise AppInstallError(f"{label} contains a control character")
    if pattern is not None and not pattern.fullmatch(value):
        raise AppInstallError(f"{label} has an invalid format")
    return value


def safe_relative_path(value: Any) -> PurePosixPath:
    if not isinstance(value, str) or not value or len(value) > 512:
        raise AppInstallError("archive path must be non-empty text under 512 characters")
    if "\x00" in value or "\\" in value or value.startswith("/") or value.startswith("//"):
        raise AppInstallError(f"unsafe archive path: {value!r}")
    if re.match(r"^[A-Za-z]:", value):
        raise AppInstallError(f"absolute drive path is not allowed: {value!r}")
    parts = value.split("/")
    if any(part in {"", ".", ".."} for part in parts):
        raise AppInstallError(f"unsafe archive path: {value!r}")
    path = PurePosixPath(value)
    if path.is_absolute() or not path.parts:
        raise AppInstallError(f"absolute or empty archive path: {value!r}")
    return path


def validate_request(value: Any) -> dict[str, Any]:
    required = {
        "schema", "package_id", "name", "version", "repository", "target",
        "sha256", "release_sequence", "security_epoch", "archive_format",
        "entrypoint", "arguments",
    }
    if not isinstance(value, dict) or set(value) != required:
        raise AppInstallError("request must contain exactly the versioned DAK app-install fields")
    if value["schema"] != REQUEST_SCHEMA:
        raise AppInstallError(f"request schema must be {REQUEST_SCHEMA}")

    request = dict(value)
    request["package_id"] = _text(request["package_id"], "package_id", 64, _ID_RE)
    request["name"] = _text(request["name"], "name", 160)
    request["version"] = _text(request["version"], "version", 64, _VERSION_RE)
    request["repository"] = _text(request["repository"], "repository", 127, _REPOSITORY_RE)
    request["target"] = _text(request["target"], "target", 47, _TARGET_RE)
    request["sha256"] = _text(request["sha256"], "sha256", 64, _SHA256_RE)
    if isinstance(request["release_sequence"], bool) or not isinstance(request["release_sequence"], int) or request["release_sequence"] <= 0:
        raise AppInstallError("release_sequence must be a positive integer")
    if isinstance(request["security_epoch"], bool) or not isinstance(request["security_epoch"], int) or not 0 <= request["security_epoch"] <= 0xFFFFFFFF:
        raise AppInstallError("security_epoch must be an unsigned 32-bit integer")
    if request["archive_format"] not in {"zip", "tar.gz", "tar.xz", "tar.bz2"}:
        raise AppInstallError("archive_format is not supported")
    request["entrypoint"] = safe_relative_path(request["entrypoint"]).as_posix()
    arguments = request["arguments"]
    if not isinstance(arguments, list) or len(arguments) > 32:
        raise AppInstallError("arguments must be a bounded array with at most 32 entries")
    request["arguments"] = [_text(argument, f"arguments[{index}]", 512) for index, argument in enumerate(arguments)]
    return request


class NativePolicy:
    """Loads the DAK C11 admission library; missing native policy denies installs."""

    def __init__(self, library_path: str | Path | None = None) -> None:
        candidates: list[str] = []
        if library_path is not None:
            candidates.append(str(Path(library_path).expanduser()))
        env_path = os.environ.get("DAK_APP_INSTALL_POLICY_LIBRARY")
        if env_path:
            candidates.append(env_path)
        found = ctypes.util.find_library("dak_app_install_policy")
        if found:
            candidates.append(found)

        self.library = None
        errors: list[str] = []
        for candidate in candidates:
            try:
                self.library = ctypes.CDLL(candidate)
                break
            except OSError as error:
                errors.append(str(error))
        if self.library is None:
            detail = f" ({'; '.join(errors)})" if errors else ""
            raise AppInstallError(
                "DAK native app-install policy library is unavailable; build "
                "dak_app_install_policy and set DAK_APP_INSTALL_POLICY_LIBRARY" + detail
            )

        self.library.dak_app_install_validate_v1.argtypes = [
            ctypes.POINTER(_NativeManifest), ctypes.POINTER(_NativePolicy)
        ]
        self.library.dak_app_install_validate_v1.restype = ctypes.c_int
        self.library.dak_app_install_status_name_v1.argtypes = [ctypes.c_int]
        self.library.dak_app_install_status_name_v1.restype = ctypes.c_char_p

    @staticmethod
    def _assign(target: Any, field: str, value: str, capacity: int) -> None:
        encoded = value.encode("ascii")
        if len(encoded) >= capacity or b"\x00" in encoded:
            raise AppInstallError(f"{field} does not fit the DAK native ABI")
        setattr(target, field, encoded)

    def validate(
        self,
        request: dict[str, Any],
        *,
        installed_sequence: int,
        maximum_payload_size: int,
        expected_target: str,
        minimum_security_epoch: int = 0,
    ) -> None:
        manifest = _NativeManifest()
        manifest.abi_version = 1
        manifest.struct_size = ctypes.sizeof(_NativeManifest)
        self._assign(manifest, "package_id", request["package_id"], 64)
        self._assign(manifest, "version", request["version"], 64)
        self._assign(manifest, "target", request["target"], 48)
        self._assign(manifest, "repository", request["repository"], 128)
        self._assign(manifest, "sha256", request["sha256"], 65)
        manifest.release_sequence = request["release_sequence"]
        manifest.payload_size = request["_archive_size"]
        manifest.security_epoch = request["security_epoch"]
        manifest.format_version = 1

        policy = _NativePolicy()
        policy.abi_version = 1
        policy.struct_size = ctypes.sizeof(_NativePolicy)
        self._assign(policy, "expected_target", expected_target, 48)
        policy.installed_sequence = installed_sequence
        policy.maximum_payload_size = maximum_payload_size
        policy.minimum_security_epoch = minimum_security_epoch

        result = int(self.library.dak_app_install_validate_v1(ctypes.byref(manifest), ctypes.byref(policy)))
        if result != 0:
            raw = self.library.dak_app_install_status_name_v1(result)
            reason = raw.decode("ascii", errors="replace") if raw else f"status-{result}"
            raise AppInstallError(f"DAK native admission policy denied package: {reason}")


def read_request(path: str | Path) -> dict[str, Any]:
    source = Path(path).expanduser()
    if source.is_symlink() or not source.is_file() or source.stat().st_size > MAX_REQUEST_BYTES:
        raise AppInstallError("request must be a regular, non-symlink JSON file under 64 KiB")
    try:
        return validate_request(json.loads(source.read_text(encoding="utf-8")))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise AppInstallError(f"cannot read install request: {error}") from error


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(CHUNK_SIZE), b""):
            digest.update(block)
    return digest.hexdigest()


def verify_github_attestation(archive: Path, repository: str) -> None:
    """Require build provenance for the exact artifact and first-party repository."""
    gh = shutil.which("gh") or shutil.which("gh.exe")
    if not gh:
        raise AppInstallError("GitHub CLI is required for provenance verification; install gh and authenticate")
    try:
        result = subprocess.run(
            [gh, "attestation", "verify", str(archive), "--repo", repository],
            check=False, capture_output=True, text=True, timeout=90,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise AppInstallError(f"GitHub attestation verification could not run: {error}") from error
    if result.returncode != 0:
        detail = (result.stderr or result.stdout or "verification failed").strip()
        raise AppInstallError(f"GitHub build attestation was not verified: {detail[-2000:]}")


def prepare_root(value: str | Path | None) -> Path:
    root = Path(value).expanduser() if value is not None else default_app_root()
    if root.exists() and root.is_symlink():
        raise AppInstallError("application root must not be a symlink")
    try:
        root.mkdir(parents=True, exist_ok=True)
        resolved = root.resolve(strict=True)
        for folder in (".staging", ".dak", "apps"):
            child = resolved / folder
            if child.exists() and child.is_symlink():
                raise AppInstallError(f"application root contains a symlink: {folder}")
            child.mkdir(parents=True, exist_ok=True)
        return resolved
    except OSError as error:
        raise AppInstallError(f"cannot prepare DAK application root: {error}") from error


def state_path(root: Path) -> Path:
    return root / ".dak" / "installed-apps.v1.json"


def load_state(root: Path) -> dict[str, Any]:
    path = state_path(root)
    if not path.exists():
        return {"schema": STATE_SCHEMA, "packages": []}
    if path.is_symlink() or not path.is_file() or path.stat().st_size > 4 * 1024 * 1024:
        raise AppInstallError("DAK installed-app registry is not a bounded regular file")
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise AppInstallError(f"cannot read DAK installed-app registry: {error}") from error
    if not isinstance(data, dict) or data.get("schema") != STATE_SCHEMA or not isinstance(data.get("packages"), list):
        raise AppInstallError("DAK installed-app registry has an unsupported schema")
    return data


def atomic_json(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(f".{path.name}.{os.getpid()}.{time.time_ns()}.tmp")
    payload = json.dumps(value, ensure_ascii=False, sort_keys=True, indent=2).encode("utf-8") + b"\n"
    try:
        with temporary.open("xb") as stream:
            stream.write(payload)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
        if os.name != "nt":
            descriptor = os.open(path.parent, os.O_RDONLY)
            try:
                os.fsync(descriptor)
            finally:
                os.close(descriptor)
    except OSError as error:
        temporary.unlink(missing_ok=True)
        raise AppInstallError(f"cannot commit DAK application registry: {error}") from error


def acquire_lock(root: Path, package_id: str) -> Path:
    directory = root / ".dak" / "locks"
    directory.mkdir(parents=True, exist_ok=True)
    lock = directory / f"{package_id}.lock"
    try:
        descriptor = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as stream:
            stream.write(f"pid={os.getpid()}\n")
            stream.flush()
            os.fsync(stream.fileno())
    except FileExistsError as error:
        raise AppInstallError(f"another install or rollback is active for {package_id}") from error
    except OSError as error:
        raise AppInstallError(f"cannot acquire DAK package lock: {error}") from error
    return lock


def extract_archive(archive_path: Path, destination: Path, archive_format: str) -> dict[str, dict[str, str]]:
    """Extract regular files and safe internal relative symlinks only.

    MacOS framework bundles and Qt/Linux AppDirs use relative symlinks. Absolute
    links, escaping links, dangling links, links used as parent directories and
    hardlinks/special files remain forbidden. All links are created only after
    regular files/directories have been staged.
    """
    destination.mkdir(parents=True, exist_ok=False)
    entries = 0
    total_bytes = 0
    file_rows: list[tuple[str, int, Any]] = []
    directory_rows: set[str] = set()
    symlink_targets: dict[str, str] = {}
    entry_kinds: dict[str, str] = {}
    folded_names: set[str] = set()

    def normalize_link_target(link_name: str, raw_target: str) -> str:
        if (
            not isinstance(raw_target, str)
            or not raw_target
            or len(raw_target) > 4096
            or "\x00" in raw_target
            or "\\" in raw_target
            or raw_target.startswith(("/", "//"))
            or re.match(r"^[A-Za-z]:", raw_target)
            or any(ord(char) < 32 for char in raw_target)
        ):
            raise AppInstallError(f"unsafe or absolute symlink target for {link_name}")
        normalized = posixpath.normpath(posixpath.join(posixpath.dirname(link_name), raw_target))
        if normalized in {"", ".", ".."} or normalized.startswith("../") or normalized.startswith("/"):
            raise AppInstallError(f"symlink escapes the package root: {link_name} -> {raw_target}")
        return normalized

    def register(name: str, kind: str, size: int = 0, link_target: str | None = None) -> str:
        nonlocal entries, total_bytes
        entries += 1
        if entries > MAX_ENTRIES:
            raise AppInstallError("archive contains too many entries")
        path = safe_relative_path(name.rstrip("/") if kind == "directory" else name)
        relative = path.as_posix()
        folded = relative.casefold()
        if folded in folded_names:
            raise AppInstallError(f"archive contains duplicate or case-colliding path: {relative}")
        folded_names.add(folded)
        if folded in {".dak-app-package.json", ".dak-app-install.json"}:
            raise AppInstallError("archive contains a reserved DAK metadata path")
        entry_kinds[relative] = kind
        if kind == "file":
            if size < 0 or size > MAX_FILE_BYTES:
                raise AppInstallError("archive entry exceeds the per-file size limit")
            total_bytes += size
            if total_bytes > MAX_UNPACKED_BYTES:
                raise AppInstallError("archive exceeds the 2 GiB unpacked size limit")
            file_rows.append((relative, size, link_target))
        elif kind == "directory":
            directory_rows.add(relative)
        elif kind == "symlink":
            if link_target is None:
                raise AppInstallError("symlink entry is missing its target")
            symlink_targets[relative] = normalize_link_target(relative, link_target)
        else:
            raise AppInstallError(f"unsupported package entry type: {kind}")
        return relative

    if archive_format == "zip":
        try:
            with zipfile.ZipFile(archive_path, "r") as package:
                infos = package.infolist()
                if len(infos) > MAX_ENTRIES:
                    raise AppInstallError("archive contains too many entries")
                parsed: list[tuple[zipfile.ZipInfo, str, str | None]] = []
                for info in infos:
                    directory = info.is_dir()
                    mode = (info.external_attr >> 16) & 0xFFFF
                    kind = stat.S_IFMT(mode)
                    if directory:
                        if kind not in {0, stat.S_IFDIR}:
                            raise AppInstallError("ZIP directory entry has an inconsistent file type")
                        relative = register(info.filename, "directory")
                        parsed.append((info, relative, None))
                        continue
                    if kind == stat.S_IFLNK:
                        if info.file_size <= 0 or info.file_size > 4096:
                            raise AppInstallError("ZIP symlink target is empty or too large")
                        with package.open(info, "r") as stream:
                            raw_target = stream.read(4097)
                        if len(raw_target) > 4096:
                            raise AppInstallError("ZIP symlink target exceeds 4096 bytes")
                        try:
                            link_target = raw_target.decode("utf-8")
                        except UnicodeDecodeError as error:
                            raise AppInstallError("ZIP symlink target must be UTF-8") from error
                        relative = register(info.filename, "symlink", link_target=link_target)
                        parsed.append((info, relative, link_target))
                        continue
                    if kind not in {0, stat.S_IFREG}:
                        raise AppInstallError("ZIP archive contains a special file")
                    if info.file_size and (
                        info.compress_size == 0
                        or info.file_size > max(info.compress_size, 1) * MAX_COMPRESSION_RATIO
                    ):
                        raise AppInstallError("ZIP entry exceeds the compression-ratio limit")
                    relative = register(info.filename, "file", info.file_size)
                    parsed.append((info, relative, None))

                for info, relative, link_target in parsed:
                    if info.is_dir() or (link_target is not None):
                        continue
                    target = destination.joinpath(*safe_relative_path(relative).parts)
                    target.parent.mkdir(parents=True, exist_ok=True)
                    digest = hashlib.sha256()
                    copied = 0
                    with package.open(info, "r") as stream, target.open("xb") as output:
                        while True:
                            block = stream.read(CHUNK_SIZE)
                            if not block:
                                break
                            copied += len(block)
                            if copied > info.file_size or copied > MAX_FILE_BYTES:
                                raise AppInstallError("archive entry expanded beyond its declared size")
                            digest.update(block)
                            output.write(block)
                        output.flush()
                        os.fsync(output.fileno())
                    if copied != info.file_size:
                        raise AppInstallError("archive entry size does not match its declared size")
                    permissions = mode = (info.external_attr >> 16) & 0xFFFF
                    permissions &= 0o777
                    if permissions:
                        target.chmod(permissions & 0o755)
                    file_rows[file_rows.index((relative, info.file_size, None))] = (relative, info.file_size, digest.hexdigest())
        except zipfile.BadZipFile as error:
            raise AppInstallError("package is not a valid ZIP archive") from error
    elif archive_format in {"tar.gz", "tar.xz", "tar.bz2"}:
        try:
            with tarfile.open(archive_path, mode="r:*") as package:
                members = package.getmembers()
                if len(members) > MAX_ENTRIES:
                    raise AppInstallError("archive contains too many entries")
                regular_members: list[tuple[tarfile.TarInfo, str]] = []
                for member in members:
                    if member.isdir():
                        register(member.name, "directory")
                    elif member.isfile():
                        regular_members.append((member, register(member.name, "file", member.size)))
                    elif member.issym():
                        register(member.name, "symlink", link_target=member.linkname)
                    else:
                        raise AppInstallError("TAR archive contains a hardlink or special file")
                for member, relative in regular_members:
                    target = destination.joinpath(*safe_relative_path(relative).parts)
                    target.parent.mkdir(parents=True, exist_ok=True)
                    stream = package.extractfile(member)
                    if stream is None:
                        raise AppInstallError("TAR archive contains an unreadable file entry")
                    digest = hashlib.sha256()
                    copied = 0
                    with stream, target.open("xb") as output:
                        while True:
                            block = stream.read(CHUNK_SIZE)
                            if not block:
                                break
                            copied += len(block)
                            if copied > member.size or copied > MAX_FILE_BYTES:
                                raise AppInstallError("archive entry expanded beyond its declared size")
                            digest.update(block)
                            output.write(block)
                        output.flush()
                        os.fsync(output.fileno())
                    if copied != member.size:
                        raise AppInstallError("archive entry size does not match its declared size")
                    permissions = member.mode & 0o777
                    if permissions:
                        target.chmod(permissions & 0o755)
                    file_rows[file_rows.index((relative, member.size, None))] = (relative, member.size, digest.hexdigest())
        except tarfile.TarError as error:
            raise AppInstallError("package is not a valid TAR archive") from error
    else:
        raise AppInstallError(f"unsupported package format: {archive_format}")

    # A symlink may not be an ancestor of another archive entry: no extraction
    # write is ever permitted to traverse a link, even if its target is in-root.
    for link_name in symlink_targets:
        prefix = link_name + "/"
        if any(name.startswith(prefix) for name in entry_kinds):
            raise AppInstallError(f"symlink may not be used as a parent directory: {link_name}")

    def resolve_link(name: str, chain: set[str]) -> str:
        if name in chain:
            raise AppInstallError(f"symlink cycle detected at {name}")
        if name in symlink_targets:
            return resolve_link(symlink_targets[name], chain | {name})
        if name in entry_kinds:
            return name
        if any(candidate.startswith(name + "/") for candidate in entry_kinds):
            return name
        raise AppInstallError(f"symlink target is missing from package: {name}")

    for link_name, target_name in symlink_targets.items():
        resolve_link(target_name, {link_name})

    # Create real directories and files before any symlink becomes visible.
    for relative in sorted(directory_rows, key=lambda item: (item.count("/"), item)):
        destination.joinpath(*safe_relative_path(relative).parts).mkdir(parents=True, exist_ok=True)

    # Validate all parent paths are real directories and never traverse links.
    for relative, _, digest in file_rows:
        target = destination.joinpath(*safe_relative_path(relative).parts)
        parent = target.parent
        parent.mkdir(parents=True, exist_ok=True)
        current = destination
        for component in safe_relative_path(relative).parts[:-1]:
            current = current / component
            if current.is_symlink() or not current.is_dir():
                raise AppInstallError(f"archive entry parent is not a real directory: {relative}")

    # Resolve symlink chains dependency-first; every link is relative and its
    # final destination was proved to be an archive file or directory.
    created_links: set[str] = set()

    def create_link(relative: str) -> None:
        if relative in created_links:
            return
        target_name = symlink_targets[relative]
        if target_name in symlink_targets:
            create_link(target_name)
        link_path = destination.joinpath(*safe_relative_path(relative).parts)
        link_path.parent.mkdir(parents=True, exist_ok=True)
        target_path = destination.joinpath(*safe_relative_path(target_name).parts)
        try:
            os.symlink(posixpath.relpath(target_name, posixpath.dirname(relative) or "."), link_path, target_is_directory=target_path.is_dir())
        except (OSError, NotImplementedError) as error:
            raise AppInstallError(f"cannot create safe package symlink {relative}: {error}") from error
        created_links.add(relative)

    for relative in sorted(symlink_targets):
        create_link(relative)

    files = {relative: digest for relative, _, digest in file_rows if digest is not None}
    if not files:
        raise AppInstallError("package contains no regular files")
    return {"files": files, "symlinks": dict(symlink_targets)}


def find_package(state: dict[str, Any], package_id: str) -> dict[str, Any] | None:
    return next((row for row in state["packages"] if isinstance(row, dict) and row.get("package_id") == package_id), None)


def confirm_install(request: dict[str, Any]) -> bool:
    if not sys.stdin.isatty():
        return False
    phrase = f"install {request['package_id']}@{request['version']} on {request['target']}"
    print("\nDAK Application Broker — install approval", file=sys.stderr)
    print(f"Application: {request['name']}", file=sys.stderr)
    print(f"Version: {request['version']}", file=sys.stderr)
    print(f"Repository: {request['repository']}", file=sys.stderr)
    print(f"Target: {request['target']}", file=sys.stderr)
    print(f"SHA-256: {request['sha256']}", file=sys.stderr)
    print("Per-user install only; no administrator access is requested.", file=sys.stderr)
    print(f"Type exactly: {phrase}", file=sys.stderr)
    try:
        return input("> ").strip() == phrase
    except (EOFError, KeyboardInterrupt):
        return False


def install_archive(
    request_value: Any,
    archive_path: str | Path,
    *,
    root: str | Path | None = None,
    native_policy: NativePolicy | None = None,
    attestation_verifier: Callable[[Path, str], None] = verify_github_attestation,
    approval_callback: Callable[[dict[str, Any]], bool] = confirm_install,
    expected_target: str | None = None,
) -> dict[str, Any]:
    request = validate_request(request_value)
    archive = Path(archive_path).expanduser()
    if archive.is_symlink() or not archive.is_file():
        raise AppInstallError("package archive must be a regular, non-symlink file")
    archive_size = archive.stat().st_size
    if archive_size <= 0 or archive_size > MAX_ARCHIVE_BYTES:
        raise AppInstallError("package archive is empty or exceeds the 1 GiB download limit")
    if sha256_file(archive) != request["sha256"]:
        raise AppInstallError("package SHA-256 does not match trusted release metadata")
    attestation_verifier(archive, request["repository"])

    host = expected_target or host_target()
    if "unknown" in host.split("-") or request["target"] != host or host != host_target():
        raise AppInstallError(f"package target {request['target']} does not match this host {host_target()}")

    install_root = prepare_root(root)
    lock = acquire_lock(install_root, request["package_id"])
    staging: Path | None = None
    published: Path | None = None
    committed = False
    try:
        state = load_state(install_root)
        existing = find_package(state, request["package_id"])
        installed_sequence = int(existing.get("current_sequence", 0)) if existing else 0
        minimum_epoch = int(existing.get("minimum_security_epoch", 0)) if existing else 0
        policy = native_policy or NativePolicy()
        request["_archive_size"] = archive_size
        policy.validate(
            request,
            installed_sequence=installed_sequence,
            maximum_payload_size=MAX_ARCHIVE_BYTES,
            expected_target=host,
            minimum_security_epoch=minimum_epoch,
        )
        if not approval_callback(request):
            raise AppInstallError("installation was not approved by the user")

        version_root = install_root / "apps" / request["package_id"] / "versions"
        published = version_root / request["version"]
        if published.exists() or published.is_symlink():
            raise AppInstallError(f"{request['package_id']} version {request['version']} is already installed")

        staging = Path(tempfile.mkdtemp(prefix=f"{request['package_id']}-", dir=install_root / ".staging"))
        payload = staging / "payload"
        file_hashes = extract_archive(archive, payload, request["archive_format"])
        entrypoint = payload.joinpath(*safe_relative_path(request["entrypoint"]).parts)
        if not entrypoint.is_file() or entrypoint.is_symlink():
            raise AppInstallError("declared application entrypoint is missing or not a regular file")
        if os.name != "nt" and not os.access(entrypoint, os.X_OK):
            raise AppInstallError("declared application entrypoint is not executable on this host")

        marker = {
            "schema": "dak.ivhs.installed-package.v1",
            "package_id": request["package_id"],
            "name": request["name"],
            "version": request["version"],
            "repository": request["repository"],
            "target": request["target"],
            "sha256": request["sha256"],
            "release_sequence": request["release_sequence"],
            "security_epoch": request["security_epoch"],
            "entrypoint": request["entrypoint"],
            "arguments": request["arguments"],
            "files": file_hashes["files"],
            "symlinks": file_hashes["symlinks"],
            "provenance": "github-artifact-attestation-verified",
            "installed_at": int(time.time()),
        }
        marker_path = payload / ".dak-app-package.json"
        marker_path.write_text(json.dumps(marker, ensure_ascii=False, sort_keys=True, indent=2) + "\n", encoding="utf-8")
        with marker_path.open("rb") as stream:
            os.fsync(stream.fileno())

        version_root.mkdir(parents=True, exist_ok=True)
        os.replace(payload, published)
        record = existing or {
            "package_id": request["package_id"], "name": request["name"],
            "versions": [], "history": [], "current_version": "",
            "current_sequence": 0, "minimum_security_epoch": request["security_epoch"],
        }
        versions = list(record.get("versions", []))
        versions.append({
            "version": request["version"], "target": request["target"],
            "repository": request["repository"], "sha256": request["sha256"],
            "release_sequence": request["release_sequence"],
            "path": published.relative_to(install_root).as_posix(),
            "entrypoint": request["entrypoint"], "arguments": request["arguments"],
        })
        history = list(record.get("history", []))
        previous = record.get("current_version", "")
        if previous:
            history.append(previous)
        record.update({
            "name": request["name"], "versions": versions, "history": history,
            "current_version": request["version"], "current_sequence": request["release_sequence"],
            "minimum_security_epoch": request["security_epoch"], "updated_at": int(time.time()),
        })
        state["packages"] = [row for row in state["packages"] if row.get("package_id") != request["package_id"]]
        state["packages"].append(record)
        atomic_json(state_path(install_root), state)
        committed = True
        return {
            "status": "installed", "package_id": request["package_id"],
            "version": request["version"], "target": request["target"],
            "install_path": str(published), "sha256": request["sha256"],
            "provenance": "verified",
            "files": len(file_hashes["files"]),
            "symlinks": len(file_hashes["symlinks"]),
        }
    except OSError as error:
        raise AppInstallError(f"DAK application installation transaction failed: {error}") from error
    finally:
        if staging is not None:
            shutil.rmtree(staging, ignore_errors=True)
        if not committed and published is not None and published.exists():
            shutil.rmtree(published, ignore_errors=True)
        try:
            lock.unlink(missing_ok=True)
        except OSError:
            pass


def _read_marker(package_root: Path, package_id: str, version: str) -> dict[str, Any]:
    marker_path = package_root / ".dak-app-package.json"
    if marker_path.is_symlink() or not marker_path.is_file():
        raise AppInstallError("installed application marker is missing")
    try:
        marker = json.loads(marker_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise AppInstallError(f"cannot read installed application marker: {error}") from error
    if marker.get("package_id") != package_id or marker.get("version") != version:
        raise AppInstallError("installed application marker does not match registry")
    files = marker.get("files")
    symlinks = marker.get("symlinks", {})
    if not isinstance(files, dict) or not files:
        raise AppInstallError("installed application marker has no file hashes")
    if not isinstance(symlinks, dict):
        raise AppInstallError("installed application marker has an invalid symlink map")
    root_resolved = package_root.resolve(strict=True)
    for relative, expected in files.items():
        target = package_root.joinpath(*safe_relative_path(relative).parts)
        if target.is_symlink() or not target.is_file() or not isinstance(expected, str) or not _SHA256_RE.fullmatch(expected):
            raise AppInstallError(f"installed file is missing or unsafe: {relative}")
        try:
            target.resolve(strict=True).relative_to(root_resolved)
        except (OSError, ValueError) as error:
            raise AppInstallError(f"installed file resolves outside the package: {relative}") from error
        if sha256_file(target) != expected:
            raise AppInstallError(f"installed file hash mismatch: {relative}")
    for relative, expected_target in symlinks.items():
        link_path = package_root.joinpath(*safe_relative_path(relative).parts)
        if not link_path.is_symlink() or os.readlink(link_path) != posixpath.relpath(
            symlinks[relative],
            posixpath.dirname(relative) or ".",
        ):
            raise AppInstallError(f"installed symlink is missing or changed: {relative}")
        try:
            link_path.resolve(strict=True).relative_to(root_resolved)
        except (OSError, ValueError) as error:
            raise AppInstallError(f"installed symlink resolves outside the package: {relative}") from error
    return marker


def list_installed(root: str | Path | None = None) -> list[dict[str, Any]]:
    install_root = prepare_root(root)
    state = load_state(install_root)
    result = []
    for package in sorted(state["packages"], key=lambda row: str(row.get("package_id", ""))):
        version = package.get("current_version", "")
        selected = next((item for item in package.get("versions", []) if item.get("version") == version), None)
        path = install_root / selected["path"] if selected else None
        result.append({
            "package_id": package.get("package_id"), "name": package.get("name"),
            "current_version": version, "target": selected.get("target", "") if selected else "",
            "installed": bool(selected and path and path.is_dir()),
            "install_path": str(path) if path else "", "history": list(package.get("history", [])),
        })
    return result


def verify_package(package_id: str, root: str | Path | None = None) -> dict[str, Any]:
    if not _ID_RE.fullmatch(package_id):
        raise AppInstallError("package id is invalid")
    install_root = prepare_root(root)
    package = find_package(load_state(install_root), package_id)
    if package is None:
        raise AppInstallError(f"package is not installed: {package_id}")
    version = package.get("current_version", "")
    selected = next((item for item in package.get("versions", []) if item.get("version") == version), None)
    if selected is None:
        raise AppInstallError("current package version is not present in the registry")
    path = install_root / selected["path"]
    marker = _read_marker(path, package_id, version)
    return {
        "status": "verified", "package_id": package_id, "version": version,
        "target": marker["target"], "install_path": str(path),
        "entrypoint": marker["entrypoint"], "provenance": marker["provenance"],
    }


def confirm_phrase(phrase: str) -> bool:
    if not sys.stdin.isatty():
        return False
    print(f"Type exactly: {phrase}", file=sys.stderr)
    try:
        return input("> ").strip() == phrase
    except (EOFError, KeyboardInterrupt):
        return False


def rollback_package(
    package_id: str,
    *,
    root: str | Path | None = None,
    approval_callback: Callable[[str], bool] = confirm_phrase,
) -> dict[str, Any]:
    if not _ID_RE.fullmatch(package_id):
        raise AppInstallError("package id is invalid")
    install_root = prepare_root(root)
    lock = acquire_lock(install_root, package_id)
    try:
        state = load_state(install_root)
        package = find_package(state, package_id)
        if package is None or not package.get("history"):
            raise AppInstallError(f"{package_id} has no previous version to restore")
        previous = package["history"][-1]
        selected = next((item for item in package["versions"] if item.get("version") == previous), None)
        if selected is None:
            raise AppInstallError("previous application version is absent from registry")
        path = install_root / selected["path"]
        marker = _read_marker(path, package_id, previous)
        phrase = f"rollback {package_id} to {previous}"
        if not approval_callback(phrase):
            raise AppInstallError("rollback was not approved by the user")
        current = package["current_version"]
        history = list(package["history"])
        history.pop()
        if current:
            history.append(current)
        package.update({
            "current_version": previous, "current_sequence": int(selected["release_sequence"]),
            "history": history, "updated_at": int(time.time()),
        })
        atomic_json(state_path(install_root), state)
        return {
            "status": "rolled-back", "package_id": package_id,
            "previous": current, "current": previous, "install_path": str(path),
            "provenance": marker["provenance"],
        }
    finally:
        try:
            lock.unlink(missing_ok=True)
        except OSError:
            pass


def launch_package(
    package_id: str,
    *,
    root: str | Path | None = None,
    approval_callback: Callable[[str], bool] = confirm_phrase,
) -> subprocess.Popen[Any]:
    verified = verify_package(package_id, root)
    package_root = Path(verified["install_path"])
    marker = _read_marker(package_root, package_id, verified["version"])
    entrypoint = package_root.joinpath(*safe_relative_path(marker["entrypoint"]).parts)
    if entrypoint.is_symlink() or not entrypoint.is_file():
        raise AppInstallError("installed entrypoint is missing or unsafe")
    if os.name != "nt" and not os.access(entrypoint, os.X_OK):
        raise AppInstallError("installed entrypoint is not executable")
    phrase = f"launch {package_id}@{verified['version']}"
    if not approval_callback(phrase):
        raise AppInstallError("application launch was not approved by the user")
    arguments = marker.get("arguments", [])
    if not isinstance(arguments, list) or any(not isinstance(value, str) for value in arguments):
        raise AppInstallError("installed launch arguments are invalid")
    try:
        return subprocess.Popen(
            [str(entrypoint), *arguments], cwd=str(package_root),
            shell=False, close_fds=True,
        )
    except OSError as error:
        raise AppInstallError(f"cannot start application: {error}") from error


def parser() -> argparse.ArgumentParser:
    root_parser = argparse.ArgumentParser(prog="dak-app", description="DAK user-space application package broker.")
    commands = root_parser.add_subparsers(dest="command", required=True)
    install = commands.add_parser("install", help="verify provenance and install for the current user")
    install.add_argument("--request", required=True)
    install.add_argument("--archive", required=True)
    install.add_argument("--root")
    listing = commands.add_parser("list", help="list installed applications")
    listing.add_argument("--root")
    verify = commands.add_parser("verify", help="verify installed files and registry")
    verify.add_argument("package_id")
    verify.add_argument("--root")
    rollback = commands.add_parser("rollback", help="restore previous immutable app version")
    rollback.add_argument("package_id")
    rollback.add_argument("--root")
    launch = commands.add_parser("launch", help="launch a registered app after explicit approval")
    launch.add_argument("package_id")
    launch.add_argument("--root")
    return root_parser


def main(argv: list[str] | None = None) -> int:
    args = parser().parse_args(argv)
    try:
        if args.command == "install":
            result = install_archive(read_request(args.request), args.archive, root=args.root)
        elif args.command == "list":
            result = list_installed(args.root)
        elif args.command == "verify":
            result = verify_package(args.package_id, args.root)
        elif args.command == "rollback":
            result = rollback_package(args.package_id, root=args.root)
        elif args.command == "launch":
            process = launch_package(args.package_id, root=args.root)
            result = {"status": "started", "package_id": args.package_id, "pid": process.pid}
        else:
            raise AppInstallError("unsupported command")
        print(json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2))
        return 0
    except (AppInstallError, OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
        print(f"dak-app: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
