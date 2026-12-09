#!/usr/bin/env python3
"""Write deterministic build and QEMU boot evidence for a DAK image."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from pathlib import Path
from typing import Any


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def validate_serial_log(path: Path) -> None:
    success_marker = "DAK_BOOT_OK stage=1"
    forbidden = (
        "DAK_BOOT_ERROR",
        "DAK_EXCEPTION",
        "KERNEL PANIC",
        "PANIC",
        "TRIPLE FAULT",
        "UNHANDLED EXCEPTION",
    )
    found_success = False
    with path.open("r", encoding="utf-8", errors="replace") as stream:
        for line_number, line in enumerate(stream, start=1):
            if success_marker in line:
                found_success = True
            folded = line.casefold()
            for pattern in forbidden:
                if pattern.casefold() in folded:
                    raise ValueError(
                        f"{path}: forbidden boot marker {pattern!r} on line {line_number}"
                    )
    if not found_success:
        raise ValueError(f"{path}: required marker {success_marker!r} was not found")


def relative_name(path: Path) -> str:
    try:
        return path.resolve().relative_to(Path.cwd().resolve()).as_posix()
    except ValueError:
        return path.name


def build_manifest(
    *,
    repository: str,
    commit: str,
    ref: str,
    architecture: str,
    boot_modes: list[str],
    artifact: Path,
    qemu_version: str,
    ovmf_code: Path | None,
    ovmf_vars: Path | None,
    logs: list[Path],
) -> dict[str, Any]:
    if not repository.strip() or not ref.strip():
        raise ValueError("repository and ref must be non-empty")
    if not re.fullmatch(r"[0-9a-fA-F]{7,64}", commit):
        raise ValueError("commit must be a hexadecimal Git revision")
    if architecture != "x86_64":
        raise ValueError("this DAK boot pipeline currently qualifies x86_64 only")
    if not boot_modes or any(mode not in {"bios", "uefi"} for mode in boot_modes):
        raise ValueError("boot_modes must contain bios and/or uefi")
    if len(set(boot_modes)) != len(boot_modes):
        raise ValueError("boot_modes must not contain duplicates")
    if not artifact.is_file():
        raise FileNotFoundError(f"boot artifact does not exist: {artifact}")
    if not qemu_version.strip():
        raise ValueError("qemu_version must be non-empty")

    firmware: dict[str, dict[str, str]] = {}
    if "uefi" in boot_modes:
        if ovmf_code is None or ovmf_vars is None:
            raise ValueError("UEFI evidence requires both OVMF CODE and VARS files")
        if not ovmf_code.is_file() or not ovmf_vars.is_file():
            raise FileNotFoundError("both OVMF CODE and VARS files must exist")
        firmware = {
            "ovmf_code": {"file": ovmf_code.name, "sha256": sha256_file(ovmf_code)},
            "ovmf_vars_template": {"file": ovmf_vars.name, "sha256": sha256_file(ovmf_vars)},
        }

    for log in logs:
        if not log.is_file():
            raise FileNotFoundError(f"QEMU evidence log does not exist: {log}")
        validate_serial_log(log)
    logged_modes = {
        mode for mode in boot_modes
        if any(
            f"serial-{mode}" in log.name or f"stage1-{mode}.serial" in log.name
            for log in logs
        )
    }
    missing_log_modes = sorted(set(boot_modes) - logged_modes)
    if missing_log_modes:
        raise ValueError(
            "missing serial logs for boot modes: " + ", ".join(missing_log_modes)
        )

    return {
        "schema": "dak.build-manifest.v1",
        "repository": repository,
        "source": {"commit": commit.lower(), "ref": ref},
        "target": {"architecture": architecture, "boot_modes": boot_modes},
        "artifact": {
            "file": relative_name(artifact),
            "size_bytes": artifact.stat().st_size,
            "sha256": sha256_file(artifact),
        },
        "validation": {
            "status": "verified_in_qemu",
            "success_marker": "DAK_BOOT_OK stage=1",
            "emulator": qemu_version.strip(),
            "firmware": firmware,
            "serial_logs": [
                {"file": relative_name(log), "sha256": sha256_file(log)}
                for log in logs
            ],
        },
    }


def write_manifest_and_checksums(
    manifest: dict[str, Any], artifact: Path, logs: list[Path],
    output: Path, checksum_output: Path,
) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    checksum_output.parent.mkdir(parents=True, exist_ok=True)
    payload = json.dumps(manifest, indent=2, sort_keys=True) + "\n"

    temporary_manifest = output.with_name(output.name + ".tmp")
    temporary_manifest.write_text(payload, encoding="utf-8")
    os.replace(temporary_manifest, output)

    checksum_paths = [artifact, *logs]
    lines = [f"{sha256_file(path)}  {path.name}" for path in checksum_paths]
    temporary_checksums = checksum_output.with_name(checksum_output.name + ".tmp")
    temporary_checksums.write_text("\n".join(lines) + "\n", encoding="utf-8")
    os.replace(temporary_checksums, checksum_output)


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--ref", required=True)
    parser.add_argument("--architecture", default="x86_64")
    parser.add_argument("--boot-modes", default="bios,uefi")
    parser.add_argument("--artifact", type=Path, required=True)
    parser.add_argument("--qemu-version", required=True)
    parser.add_argument("--ovmf-code", type=Path)
    parser.add_argument("--ovmf-vars", type=Path)
    parser.add_argument("--log", type=Path, action="append", default=[])
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--checksum-output", type=Path, required=True)
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    try:
        modes = [mode.strip() for mode in args.boot_modes.split(",") if mode.strip()]
        manifest = build_manifest(
            repository=args.repo,
            commit=args.commit,
            ref=args.ref,
            architecture=args.architecture,
            boot_modes=modes,
            artifact=args.artifact,
            qemu_version=args.qemu_version,
            ovmf_code=args.ovmf_code,
            ovmf_vars=args.ovmf_vars,
            logs=args.log,
        )
        write_manifest_and_checksums(
            manifest, args.artifact, args.log, args.output, args.checksum_output
        )
    except (OSError, ValueError) as error:
        print(f"boot manifest: {error}", file=sys.stderr)
        return 1
    print(f"DAK_BUILD_MANIFEST:PASS {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
