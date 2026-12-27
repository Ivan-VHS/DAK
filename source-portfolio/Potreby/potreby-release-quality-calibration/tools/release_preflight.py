#!/usr/bin/env python3
"""Inspect the Potreby staged install and build a SHA-256 release set."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tarfile
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
PROJECT_FILE = ROOT / "02-Current-Source/v0.4.0/project.json"
CMAKE_FILES = (ROOT / "CMakeLists.txt", ROOT / "02-Current-Source/v0.4.0/CMakeLists.txt")
MEDIA_SUFFIXES = {
    ".png", ".jpg", ".jpeg", ".gif", ".webp", ".svg", ".apng", ".bmp", ".avif",
    ".wav", ".mp3", ".ogg", ".flac", ".aif", ".aiff", ".m4a", ".aac",
    ".opus", ".oga", ".mid", ".midi", ".mp4", ".m4v", ".webm",
}


class PreflightError(ValueError):
    """A staged installation or release archive failed verification."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise PreflightError(message)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def get_version() -> str:
    try:
        project = json.loads(PROJECT_FILE.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise PreflightError(f"cannot read project version: {exc}") from exc
    require(isinstance(project, dict), "project.json must contain a JSON object")
    version = project.get("version")
    require(isinstance(version, str) and re.fullmatch(r"\d+\.\d+\.\d+(?:[-+][0-9A-Za-z.-]+)?", version),
            "project.json has an invalid semantic version")
    for path in CMAKE_FILES:
        source = path.read_text(encoding="utf-8")
        match = re.search(r"project\s*\(\s*Potreby\s+VERSION\s+([^\s)]+)", source, re.I)
        require(match is not None and match.group(1) == version,
                f"{path.name} version does not match project.json")
    return version


def safe_member(name: str) -> PurePosixPath:
    path = PurePosixPath(name)
    require(
        bool(name.strip())
        and "\\" not in name
        and re.match(r"^[A-Za-z]:", name) is None
        and not path.is_absolute()
        and ".." not in path.parts,
        f"unsafe archive path: {name}",
    )
    return path


def check_cli(binary: Path, version: str) -> None:
    for option in ("--help", "--version", "--self-test"):
        try:
            result = subprocess.run([str(binary), option], text=True,
                                    capture_output=True, timeout=20, check=False)
        except (OSError, subprocess.TimeoutExpired) as exc:
            raise PreflightError(f"{binary.name} {option} failed to execute: {exc}") from exc
        require(result.returncode == 0,
                f"{binary.name} {option} failed: {(result.stdout + result.stderr).strip()}")
        if option == "--version":
            require(version in result.stdout + result.stderr, "--version output does not match the release version")


def validate_stage(stage: Path, tested_binary: Path) -> None:
    binary = stage / "bin/potreby"
    readme = stage / "share/doc/potreby/README.md"
    license_file = stage / "share/doc/potreby/LICENSE"
    for path in (binary, readme, license_file):
        require(path.is_file() and not path.is_symlink() and path.stat().st_size > 0,
                f"staged install is missing or unsafe: {path.relative_to(stage)}")
    require(binary.read_bytes() == tested_binary.read_bytes(),
            "staged executable is not byte-identical to the tested build")


def inspect_archive(package: Path, tested_binary: Path) -> dict[str, Any]:
    try:
        archive = tarfile.open(package, "r:gz")
    except (OSError, tarfile.TarError) as exc:
        raise PreflightError(f"cannot open CPack archive: {exc}") from exc
    try:
        entries = []
        seen = set()
        for member in archive.getmembers():
            path = safe_member(member.name)
            normalized = PurePosixPath(*[part for part in path.parts if part not in ("", ".")])
            if not normalized.parts and member.isdir():
                continue
            require(normalized.as_posix() not in seen, f"duplicate archive member: {member.name}")
            seen.add(normalized.as_posix())
            require(member.isfile() or member.isdir(), f"unsupported archive entry: {member.name}")
            entries.append((member, normalized))

        binaries = [(m, p) for m, p in entries if p.parts[-2:] == ("bin", "potreby")]
        readmes = [(m, p) for m, p in entries if p.parts[-4:] == ("share", "doc", "potreby", "README.md")]
        licenses = [(m, p) for m, p in entries if p.parts[-4:] == ("share", "doc", "potreby", "LICENSE")]
        require(len(binaries) == len(readmes) == len(licenses) == 1,
                "archive must contain exactly one binary, README and license")
        require(readmes[0][0].size > 0 and licenses[0][0].size > 0,
                "packaged README and license must be non-empty")
        binary_member = binaries[0][0]
        require(bool(binary_member.mode & 0o111), "packaged executable is not marked executable")
        stream = archive.extractfile(binary_member)
        require(stream is not None, "cannot read packaged executable")
        with stream:
            packed_hash = hashlib.sha256(stream.read()).hexdigest()
        built_hash = sha256(tested_binary)
        require(packed_hash == built_hash, "archive binary differs from tested build")
        media = [path.as_posix() for _, path in entries if path.suffix.lower() in MEDIA_SUFFIXES]
        require(not media, f"unapproved media/audio payload found: {media[:5]}")
        return {
            "binary_path": binaries[0][1].as_posix(),
            "readme_path": readmes[0][1].as_posix(),
            "license_path": licenses[0][1].as_posix(),
            "binary_sha256": built_hash,
            "member_count": len(entries),
            "unapproved_media_count": 0,
        }
    finally:
        archive.close()


def validate_calibration_report(path: Path) -> dict[str, Any]:
    try:
        report = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise PreflightError(f"cannot read ecosystem calibration report: {exc}") from exc
    require(isinstance(report, dict), "ecosystem calibration report must be a JSON object")
    require(report.get("schema") == "potreby.ecosystem-calibration-report.v1",
            "unexpected ecosystem calibration report schema")
    require(report.get("source_checkout_verification") == "complete" and report.get("status") == "pass",
            "ecosystem source checkouts have not been fully verified")
    repositories = report.get("repositories")
    expected = {"Reaper", "Pytyliki", "OPlague", "VentuSample", "DAK", "Kaskad", "SAM", "Kungen"}
    require(isinstance(repositories, list), "ecosystem calibration repository inventory is missing")
    actual = {item.get("repository") for item in repositories if isinstance(item, dict)}
    require(len(repositories) == 8 and actual == expected,
            "ecosystem calibration must verify exactly the eight pinned peer repositories")
    for item in repositories:
        repository = str(item.get("repository", "unknown"))
        require(item.get("status") == "verified", f"{repository}: source inventory is not verified")
        object_format = item.get("object_format")
        expected_revision_length = 40 if object_format == "sha1" else 64 if object_format == "sha256" else 0
        revision = str(item.get("revision", ""))
        require(expected_revision_length > 0 and len(revision) == expected_revision_length,
                f"{repository}: invalid pinned revision or Git object format")
        for field in ("capability_domains", "module_surfaces", "integration_rules"):
            require(isinstance(item.get(field), list) and item[field],
                    f"{repository}: {field} inventory is missing")
        module_paths = item.get("module_paths")
        count = item.get("module_path_count")
        require(isinstance(module_paths, list) and isinstance(count, int) and count == len(module_paths) and count > 0,
                f"{repository}: source module path inventory is empty or inconsistent")
        require(all(isinstance(path_value, str) for path_value in module_paths),
                f"{repository}: source module inventory contains non-string paths")
        require(module_paths == sorted(set(module_paths)),
                f"{repository}: source module inventory must be sorted and unique")
        for module_path in module_paths:
            path = PurePosixPath(str(module_path))
            require(not path.is_absolute() and ".." not in path.parts and "\\" not in str(module_path),
                    f"{repository}: unsafe module path in calibration report: {module_path}")
        calculated_digest = hashlib.sha256("\n".join(module_paths).encode("utf-8")).hexdigest()
        require(calculated_digest == item.get("module_path_sha256"),
                f"{repository}: source module inventory digest does not match its paths")
    return report


def write_release_set(binary: Path, package: Path, output: Path, version: str,
                      source_ref: str, source_commit: str, layout: dict[str, Any],
                      calibration_report: Path | None = None) -> None:
    output.mkdir(parents=True, exist_ok=True)
    binary_out = output / "potreby-linux-x86_64"
    package_out = output / package.name
    shutil.copy2(binary, binary_out)
    shutil.copy2(package, package_out)
    artifacts = []
    for path in (binary_out, package_out):
        artifacts.append({"name": path.name, "sha256": sha256(path), "size_bytes": path.stat().st_size})
    calibration_out: Path | None = None
    calibration_metadata: dict[str, Any] | None = None
    if calibration_report is not None:
        verified_report = validate_calibration_report(calibration_report)
        calibration_out = output / "ECOSYSTEM-CALIBRATION.json"
        shutil.copy2(calibration_report, calibration_out)
        artifacts.append({
            "name": calibration_out.name,
            "sha256": sha256(calibration_out),
            "size_bytes": calibration_out.stat().st_size,
        })
        calibration_metadata = {
            "status": "verified",
            "repository_count": len(verified_report["repositories"]),
            "report": calibration_out.name,
            "sha256": sha256(calibration_out),
        }
    manifest = {
        "schema": "potreby.release-manifest.v1",
        "schema_version": 1,
        "product": "Potreby",
        "version": version,
        "platform": "linux-x86_64",
        "repository": "Ivan-VHS/Potreby",
        "source_ref": source_ref,
        "source_commit": source_commit,
        "created_at_utc": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "package_layout": layout,
        "ecosystem_calibration": calibration_metadata,
        "artifacts": artifacts,
        "claims": {
            "native_host": "C++20/X11",
            "canonical_simulation": "Reaper; deterministic 60 Hz contract",
            "audio_runtime": False,
            "online_pvp": False,
            "dak_native_process_launch": False,
            "supported_platform": "Linux x86_64",
        },
    }
    manifest_path = output / "RELEASE-MANIFEST.json"
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    checksummed = [binary_out, package_out, manifest_path]
    if calibration_out is not None:
        checksummed.append(calibration_out)
    sums_path = output / "SHA256SUMS"
    sums_path.write_text("\n".join(f"{sha256(path)}  {path.name}" for path in sorted(checksummed, key=lambda item: item.name)) + "\n",
                         encoding="utf-8")
    for line in sums_path.read_text(encoding="utf-8").splitlines():
        digest, name = line.split("  ", 1)
        require(sha256(output / name) == digest, f"checksum mismatch: {name}")


def self_test() -> None:
    safe_member("./usr/local/bin/potreby")
    for invalid in ("../outside", "/etc/passwd"):
        try:
            safe_member(invalid)
        except PreflightError:
            continue
        raise PreflightError(f"unsafe path accepted: {invalid}")
    print("POTREBY_RELEASE_PREFLIGHT_SELF_TEST:PASS")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--package", type=Path)
    parser.add_argument("--install-root", type=Path)
    parser.add_argument("--output-dir", type=Path)
    parser.add_argument("--source-ref", default="unknown")
    parser.add_argument("--source-commit", default="unknown")
    parser.add_argument("--version")
    parser.add_argument("--calibration-report", type=Path,
                        help="include a fully verified eight-repository calibration report in the release set")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.self_test:
            self_test()
            return 0
        require(args.binary is not None and args.package is not None and args.install_root is not None
                and args.output_dir is not None, "--binary, --package, --install-root and --output-dir are required")
        binary, package, stage = args.binary.resolve(), args.package.resolve(), args.install_root.resolve()
        require(binary.is_file() and binary.stat().st_size > 0, "tested build executable is missing")
        require(package.is_file() and package.stat().st_size > 0, "CPack archive is missing")
        version = get_version()
        require(not args.version or args.version == version, "requested version does not match project version")
        require(package.name == f"Potreby-{version}-Linux-x86_64.tar.gz", "unexpected CPack archive name")
        check_cli(binary, version)
        validate_stage(stage, binary)
        layout = inspect_archive(package, binary)
        if args.calibration_report is not None:
            require(args.calibration_report.is_file(), "ecosystem calibration report is missing")
        write_release_set(binary, package, args.output_dir.resolve(), version,
                          args.source_ref, args.source_commit, layout,
                          args.calibration_report.resolve() if args.calibration_report else None)
        print(f"POTREBY_RELEASE_PREFLIGHT:PASS version={version}")
        return 0
    except (PreflightError, OSError, ValueError, KeyError) as exc:
        print(f"POTREBY_RELEASE_PREFLIGHT:FAIL {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
