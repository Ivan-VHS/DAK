#!/usr/bin/env python3
"""Fail-closed Linux sandbox compiler for Duck RCC user-space modules.

The source is treated as untrusted. The host compiler is trusted and selected
outside the generated manifest. Compilation runs in bubblewrap with a read-only
toolchain/root view, a private network namespace and a single writable workspace.
This tool does not load or activate the resulting module.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import pathlib
import platform
try:
    import resource
except ImportError:  # Windows has no resource module; this backend fails closed there.
    resource = None  # type: ignore[assignment]
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
import time
from typing import Sequence


class SandboxError(RuntimeError):
    pass


def safe_relative_path(value: str) -> pathlib.PurePosixPath:
    if not isinstance(value, str) or not value or len(value) > 240:
        raise SandboxError("invalid-relative-path")
    path = pathlib.PurePosixPath(value.replace("\\", "/"))
    if path.is_absolute() or any(part in ("", ".", "..") for part in path.parts):
        raise SandboxError("path-traversal-denied")
    if ":" in value or "\x00" in value:
        raise SandboxError("invalid-relative-path")
    return path


def _inside(root: pathlib.Path, candidate: pathlib.Path) -> bool:
    try:
        candidate.relative_to(root)
        return True
    except ValueError:
        return False


def resolve_workspace(path: str) -> pathlib.Path:
    raw = pathlib.Path(path)
    if raw.is_symlink() or not raw.is_dir():
        raise SandboxError("workspace-must-be-real-directory")
    root = raw.resolve(strict=True)
    if not root.is_absolute():
        raise SandboxError("workspace-path-invalid")
    return root


def resolve_regular_workspace_file(
    workspace: pathlib.Path,
    relative: str,
    *,
    must_exist: bool,
) -> pathlib.Path:
    rel = safe_relative_path(relative)
    candidate = workspace.joinpath(*rel.parts)
    parent = candidate.parent
    if must_exist:
        try:
            resolved = candidate.resolve(strict=True)
        except OSError as exc:
            raise SandboxError("workspace-input-not-found") from exc
        if candidate.is_symlink() or not resolved.is_file() or not _inside(workspace, resolved):
            raise SandboxError("workspace-input-not-regular-file")
        return resolved

    # Walk every existing parent to reject symlinks before creating output.
    current = workspace
    for part in rel.parts[:-1]:
        current = current / part
        if current.exists() and (current.is_symlink() or not current.is_dir()):
            raise SandboxError("unsafe-output-parent")
    parent.mkdir(parents=True, exist_ok=True)
    if candidate.exists() and (candidate.is_symlink() or not candidate.is_file()):
        raise SandboxError("unsafe-output-target")
    resolved_parent = parent.resolve(strict=True)
    if not _inside(workspace, resolved_parent):
        raise SandboxError("output-outside-workspace")
    return resolved_parent / rel.name


def resolve_compiler(compiler: str, toolchain_root: str) -> tuple[pathlib.Path, pathlib.Path]:
    root = pathlib.Path(toolchain_root)
    if root.is_symlink() or not root.is_dir():
        raise SandboxError("toolchain-root-invalid")
    root = root.resolve(strict=True)
    executable = pathlib.Path(compiler)
    if not executable.is_absolute():
        found = shutil.which(compiler)
        if not found:
            raise SandboxError("compiler-not-found")
        executable = pathlib.Path(found)
    try:
        resolved = executable.resolve(strict=True)
    except OSError as exc:
        raise SandboxError("compiler-not-found") from exc
    metadata = resolved.stat()
    if not stat.S_ISREG(metadata.st_mode) or not os.access(resolved, os.X_OK):
        raise SandboxError("compiler-not-executable")
    if not _inside(root, resolved):
        raise SandboxError("compiler-outside-trusted-toolchain")
    return root, resolved


def _mount_readonly(args: list[str], path: pathlib.Path) -> None:
    if not path.exists() and not path.is_symlink():
        return
    target = str(path)
    if path.is_symlink():
        args.extend(["--symlink", os.readlink(path), target])
    elif path.is_dir():
        args.extend(["--ro-bind", target, target])
    elif path.is_file():
        args.extend(["--ro-bind", target, target])


def build_bwrap_command(
    *,
    bwrap: str,
    workspace: pathlib.Path,
    toolchain_root: pathlib.Path,
    compiler: pathlib.Path,
    source: pathlib.Path,
    output: pathlib.Path,
    sdk_root: pathlib.Path | None = None,
) -> list[str]:
    root = pathlib.Path("/")
    command = [
        bwrap,
        "--unshare-all",
        "--die-with-parent",
        "--new-session",
        "--proc", "/proc",
        "--dev", "/dev",
        "--tmpfs", "/tmp",
        "--dir", "/etc",
    ]
    for host_path in (
        root / "usr",
        root / "bin",
        root / "sbin",
        root / "lib",
        root / "lib64",
        root / "lib32",
        root / "etc" / "ld.so.cache",
        root / "etc" / "ld.so.conf",
    ):
        _mount_readonly(command, host_path)

    if not _inside(pathlib.Path("/usr").resolve(), toolchain_root) and str(toolchain_root) != "/usr":
        command.extend(["--ro-bind", str(toolchain_root), "/toolchain"])
        compiler_in_sandbox = "/toolchain/" + compiler.relative_to(toolchain_root).as_posix()
    else:
        compiler_in_sandbox = str(compiler)

    if sdk_root is not None:
        command.extend(["--ro-bind", str(sdk_root), "/rcc-sdk"])

    command.extend([
        "--bind", str(workspace), "/workspace",
        "--clearenv",
        "--chdir", "/workspace",
        "--setenv", "HOME", "/workspace/.rcc-home",
        "--setenv", "TMPDIR", "/tmp",
        "--setenv", "PATH", "/usr/bin:/bin:/toolchain/bin",
        "--",
        compiler_in_sandbox,
        "-std=c11",
        "-O2",
        "-fPIC",
        "-fvisibility=hidden",
        "-fstack-protector-strong",
        "-D_FORTIFY_SOURCE=2",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        "-Werror",
        "-shared",
        "-Wl,-z,relro,-z,now,-z,noexecstack,-z,defs",
        "-o",
        output.relative_to(workspace).as_posix(),
    ])
    if sdk_root is not None:
        command.extend(["-I", "/rcc-sdk"])
    command.append(source.relative_to(workspace).as_posix())
    return command


def _apply_limits(
    *,
    cpu_seconds: int,
    memory_bytes: int,
    output_bytes: int,
) -> None:
    if resource is None:
        raise SandboxError("resource-limits-unavailable")
    resource.setrlimit(resource.RLIMIT_CPU, (cpu_seconds, cpu_seconds + 1))
    resource.setrlimit(resource.RLIMIT_AS, (memory_bytes, memory_bytes))
    resource.setrlimit(resource.RLIMIT_FSIZE, (output_bytes, output_bytes))
    resource.setrlimit(resource.RLIMIT_NOFILE, (64, 64))
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    if hasattr(resource, "RLIMIT_NPROC"):
        resource.setrlimit(resource.RLIMIT_NPROC, (16, 16))


def _sha256(path: pathlib.Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def compile_module(
    *,
    workspace_path: str,
    source_relative: str,
    output_relative: str,
    compiler_path: str,
    toolchain_root_path: str,
    sdk_root_path: str | None,
    cpu_seconds: int,
    memory_bytes: int,
    wall_seconds: int,
    max_output_bytes: int,
) -> dict[str, object]:
    if platform.system() != "Linux":
        raise SandboxError("sandbox-backend-unavailable: linux-bubblewrap-only")
    bwrap = shutil.which("bwrap")
    if not bwrap:
        raise SandboxError("sandbox-backend-unavailable: bubblewrap-required")
    if not (1 <= cpu_seconds <= 30 and 64 * 1024 * 1024 <= memory_bytes <= 1024 * 1024 * 1024):
        raise SandboxError("resource-budget-out-of-range")
    if not (2 <= wall_seconds <= 90 and 4096 <= max_output_bytes <= 256 * 1024 * 1024):
        raise SandboxError("resource-budget-out-of-range")

    workspace = resolve_workspace(workspace_path)
    source = resolve_regular_workspace_file(workspace, source_relative, must_exist=True)
    output = resolve_regular_workspace_file(workspace, output_relative, must_exist=False)
    if output.suffix != ".so":
        raise SandboxError("linux-user-module-output-must-be-so")
    if source.suffix != ".c":
        raise SandboxError("rcc-v1-accepts-c11-source-only")

    toolchain_root, compiler = resolve_compiler(compiler_path, toolchain_root_path)
    sdk_root = None
    if sdk_root_path:
        sdk_raw = pathlib.Path(sdk_root_path)
        if sdk_raw.is_symlink() or not sdk_raw.is_dir():
            raise SandboxError("sdk-root-invalid")
        sdk_root = sdk_raw.resolve(strict=True)
        api_header = sdk_root / "duck" / "rcc_module_api.h"
        if api_header.is_symlink() or not api_header.is_file():
            raise SandboxError("rcc-module-sdk-header-not-found")
        resolved_header = api_header.resolve(strict=True)
        if not _inside(sdk_root, resolved_header):
            raise SandboxError("rcc-module-sdk-header-outside-root")
        if resolved_header.stat().st_size > 65536:
            raise SandboxError("rcc-module-sdk-header-size-limit")

    temporary_output = output.with_name(output.name + ".rcc-tmp")
    if temporary_output.exists() or temporary_output.is_symlink():
        if temporary_output.is_symlink() or not temporary_output.is_file():
            raise SandboxError("unsafe-temporary-output")
        temporary_output.unlink()

    output_placeholder = temporary_output
    command = build_bwrap_command(
        bwrap=bwrap,
        workspace=workspace,
        toolchain_root=toolchain_root,
        compiler=compiler,
        source=source,
        output=output_placeholder,
        sdk_root=sdk_root,
    )
    output_limit = max(64 * 1024, min(max_output_bytes, 2 * 1024 * 1024))
    started = time.monotonic()
    with tempfile.TemporaryFile() as stdout_file, tempfile.TemporaryFile() as stderr_file:
        process = subprocess.Popen(
            command,
            stdin=subprocess.DEVNULL,
            stdout=stdout_file,
            stderr=stderr_file,
            close_fds=True,
            start_new_session=True,
            preexec_fn=lambda: _apply_limits(
                cpu_seconds=cpu_seconds,
                memory_bytes=memory_bytes,
                output_bytes=max_output_bytes,
            ),
        )
        try:
            return_code = process.wait(timeout=wall_seconds)
        except subprocess.TimeoutExpired:
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            process.wait()
            raise SandboxError("compiler-wall-timeout") from None

        stdout_file.seek(0)
        stderr_file.seek(0)
        stdout = stdout_file.read(output_limit).decode("utf-8", errors="replace")
        stderr = stderr_file.read(output_limit).decode("utf-8", errors="replace")

    if return_code != 0:
        temporary_output.unlink(missing_ok=True)
        raise SandboxError(
            "compiler-failed: exit={}: {}".format(return_code, stderr[-4096:] or stdout[-4096:])
        )
    if temporary_output.is_symlink() or not temporary_output.is_file():
        raise SandboxError("compiler-produced-no-regular-module")
    module_size = temporary_output.stat().st_size
    if module_size == 0 or module_size > max_output_bytes:
        temporary_output.unlink(missing_ok=True)
        raise SandboxError("compiled-module-size-invalid")
    with temporary_output.open("rb") as stream:
        if stream.read(4) != b"\x7fELF":
            temporary_output.unlink(missing_ok=True)
            raise SandboxError("compiled-module-not-elf")
    digest = _sha256(temporary_output)
    os.replace(temporary_output, output)
    return {
        "schema": "duck.rcc.compilation-receipt.v1",
        "status": "compiled",
        "source": source_relative,
        "output": output.relative_to(workspace).as_posix(),
        "sha256": digest,
        "size_bytes": module_size,
        "compiler": str(compiler),
        "sandbox": "bubblewrap.user-namespace.network-isolated.v1",
        "elapsed_ms": int((time.monotonic() - started) * 1000),
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--source", required=True, help="Workspace-relative C11 source path")
    parser.add_argument("--output", required=True, help="Workspace-relative .so output path")
    parser.add_argument("--compiler", default="/usr/bin/cc")
    parser.add_argument("--toolchain-root", default="/usr")
    parser.add_argument("--sdk-root", default=None)
    parser.add_argument("--cpu-seconds", type=int, default=8)
    parser.add_argument("--memory-mib", type=int, default=384)
    parser.add_argument("--wall-seconds", type=int, default=30)
    parser.add_argument("--max-output-mib", type=int, default=64)
    args = parser.parse_args(argv)
    try:
        receipt = compile_module(
            workspace_path=args.workspace,
            source_relative=args.source,
            output_relative=args.output,
            compiler_path=args.compiler,
            toolchain_root_path=args.toolchain_root,
            sdk_root_path=args.sdk_root,
            cpu_seconds=args.cpu_seconds,
            memory_bytes=args.memory_mib * 1024 * 1024,
            wall_seconds=args.wall_seconds,
            max_output_bytes=args.max_output_mib * 1024 * 1024,
        )
        print(json.dumps(receipt, sort_keys=True))
        return 0
    except (SandboxError, OSError, ValueError) as exc:
        print(json.dumps({"schema": "duck.rcc.compilation-receipt.v1",
                          "status": "blocked", "reason": str(exc)}, sort_keys=True),
              file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
