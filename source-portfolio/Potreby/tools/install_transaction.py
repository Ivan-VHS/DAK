#!/usr/bin/env python3
"""Atomic activation helper for verified, versioned Potreby releases.

The download, SHA-256 verification and archive inspection remain in
install_potreby.py. This module performs only the final local activation and
keeps user saves outside the versioned application directory.
"""
from __future__ import annotations

import argparse
import os
import shutil
import sys
import tempfile
from pathlib import Path, PurePosixPath


class InstallTransactionError(ValueError):
    """Unsafe or failed release activation."""


def _safe_executable(value: str) -> str:
    if not isinstance(value, str) or not value or "\\" in value or ":" in value:
        raise InstallTransactionError("executable path must be relative")
    path = PurePosixPath(value)
    if path.is_absolute() or str(path) != value or any(part in {"", ".", ".."} for part in path.parts):
        raise InstallTransactionError("executable path is not canonical")
    return value


def activate_payload(payload: str | Path, destination: str | Path,
                     launcher: str | Path, executable_relative_path: str) -> dict[str, object]:
    source = Path(payload)
    target = Path(destination)
    launcher_path = Path(launcher)
    executable_relative_path = _safe_executable(executable_relative_path)

    if source.is_symlink() or not source.is_dir():
        raise InstallTransactionError("staged payload must be a real directory")
    source = source.resolve(strict=True)
    target_parent = target.parent.resolve()
    if source.stat().st_dev != target_parent.stat().st_dev:
        raise InstallTransactionError("staged payload and destination must share a filesystem")
    if target.exists() or target.is_symlink():
        raise InstallTransactionError(f"release destination already exists: {target}")
    if source == target_parent or target_parent not in source.parents:
        raise InstallTransactionError("staged payload must be inside the install root")
    executable = source.joinpath(*PurePosixPath(executable_relative_path).parts)
    if executable.is_symlink() or not executable.is_file():
        raise InstallTransactionError("staged executable is missing or is a symbolic link")

    launcher_path.parent.mkdir(parents=True, exist_ok=True)
    replace_launcher = not launcher_path.exists() or launcher_path.is_symlink()
    temporary_link: Path | None = None
    if replace_launcher:
        descriptor, name = tempfile.mkstemp(prefix=".potreby-launcher-", dir=launcher_path.parent)
        os.close(descriptor)
        os.unlink(name)
        temporary_link = Path(name)
        temporary_link.symlink_to(target / executable_relative_path)

    moved = False
    try:
        os.replace(source, target)
        moved = True
        if temporary_link is not None:
            os.replace(temporary_link, launcher_path)
            temporary_link = None
    except OSError as error:
        if moved:
            try:
                os.replace(target, source)
            except OSError as rollback_error:
                raise InstallTransactionError(
                    f"activation failed ({error}); staged rollback also failed ({rollback_error})"
                ) from error
        raise InstallTransactionError(f"could not activate release: {error}") from error
    finally:
        if temporary_link is not None:
            temporary_link.unlink(missing_ok=True)

    return {
        "status": "installed",
        "destination": str(target),
        "launcher": str(launcher_path) if replace_launcher else None,
        "launcher_preserved": not replace_launcher,
        "user_data_path": str(Path.home() / ".local" / "share" / "potreby"),
        "application_launch_performed": False,
    }


def _self_test() -> None:
    import tempfile
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary) / "opt"
        root.mkdir()
        stage = root / ".stage" / "payload"
        binary = stage / "bin" / "potreby"
        binary.parent.mkdir(parents=True)
        binary.write_text("fixture", encoding="utf-8")
        launcher = Path(temporary) / "bin" / "potreby"
        result = activate_payload(stage, root / "0.1.0", launcher, "bin/potreby")
        assert result["status"] == "installed" and launcher.is_symlink()
        assert launcher.resolve().read_text(encoding="utf-8") == "fixture"
        try:
            _safe_executable("../outside")
        except InstallTransactionError:
            pass
        else:
            raise AssertionError("path traversal was not rejected")
    print("Potreby install transaction self-test: PASS")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        _self_test()
        return 0
    parser.print_help()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
