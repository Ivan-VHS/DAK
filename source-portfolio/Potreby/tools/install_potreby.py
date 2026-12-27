#!/usr/bin/env python3
"""Install a verified prebuilt Potreby release on Linux x86_64.

This installer never compiles source code. It downloads a published GitHub
Release archive, verifies SHA256SUMS, safely extracts the package, and installs
it under ~/.local/opt/potreby/<release-tag>.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import sys
import tarfile
import tempfile
import urllib.error
import urllib.request
from pathlib import Path, PurePosixPath
from typing import Any

try:
    from .install_transaction import activate_payload
except ImportError:  # direct execution: python tools/install_potreby.py
    from install_transaction import activate_payload

API = "https://api.github.com/repos/Ivan-VHS/Potreby"
MAX_ARCHIVE_BYTES = 300 * 1024 * 1024
MAX_MEMBER_BYTES = 128 * 1024 * 1024
MAX_ARCHIVE_MEMBERS = 256
MAX_UNCOMPRESSED_BYTES = 300 * 1024 * 1024
REQUIRED_PACKAGE_FILES = {"bin/potreby", "share/doc/potreby/README.md", "share/doc/potreby/LICENSE"}
ALLOWED_PACKAGE_DIRECTORIES = {"bin", "share", "share/doc", "share/doc/potreby"}
ASSET_PATTERN = re.compile(r"^Potreby-[0-9][A-Za-z0-9.+-]*-Linux-x86_64\.tar\.gz$")


class InstallError(RuntimeError):
    """A release, integrity, compatibility, or installation error."""


def request_bytes(url: str) -> bytes:
    request = urllib.request.Request(
        url,
        headers={
            "Accept": "application/vnd.github+json",
            "User-Agent": "Potreby-Release-Installer/1.0",
            "X-GitHub-Api-Version": "2022-11-28",
        },
    )
    try:
        with urllib.request.urlopen(request, timeout=45) as response:
            return response.read()
    except (urllib.error.URLError, TimeoutError) as exc:
        raise InstallError(f"Could not retrieve {url}: {exc}") from exc


def request_json(url: str) -> Any:
    try:
        return json.loads(request_bytes(url).decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise InstallError(f"GitHub returned invalid JSON for {url}.") from exc


def select_release(releases: list[dict[str, Any]], tag: str | None, include_prereleases: bool) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    candidates = sorted(releases, key=lambda item: item.get("published_at") or "", reverse=True)
    for release in candidates:
        if release.get("draft"):
            continue
        if tag and release.get("tag_name") != tag:
            continue
        if not tag and release.get("prerelease") and not include_prereleases:
            continue

        assets = {asset.get("name"): asset for asset in release.get("assets", [])}
        archive = next((asset for name, asset in assets.items() if name and ASSET_PATTERN.fullmatch(name)), None)
        checksums = assets.get("SHA256SUMS")
        if archive and checksums:
            return release, archive, checksums

    target = f"release {tag!r}" if tag else "a published stable release"
    raise InstallError(
        f"No compatible Linux x86_64 install package is available in {target}. "
        "The installer does not build from source. Check "
        "https://github.com/Ivan-VHS/Potreby/releases for a release containing "
        "Potreby-<version>-Linux-x86_64.tar.gz and SHA256SUMS."
    )


def download_to(url: str, destination: Path) -> None:
    request = urllib.request.Request(url, headers={"User-Agent": "Potreby-Release-Installer/1.0"})
    try:
        with urllib.request.urlopen(request, timeout=90) as response, destination.open("wb") as output:
            shutil.copyfileobj(response, output)
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise InstallError(f"Download failed: {exc}") from exc


def expected_digest(checksum_file: Path, asset_name: str) -> str:
    try:
        lines = checksum_file.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        raise InstallError(f"Could not read checksum file: {exc}") from exc

    for line in lines:
        parts = line.strip().split()
        if len(parts) >= 2 and parts[-1].lstrip("*") == asset_name:
            digest = parts[0].lower()
            if re.fullmatch(r"[0-9a-f]{64}", digest):
                return digest
    raise InstallError(f"SHA256SUMS does not contain a valid entry for {asset_name}.")


def safe_extract(archive_path: Path, destination: Path) -> None:
    if archive_path.stat().st_size > MAX_ARCHIVE_BYTES:
        raise InstallError("Release archive exceeds the 300 MiB safety limit.")
    root = destination.resolve()
    try:
        with tarfile.open(archive_path, "r:gz") as archive:
            members = archive.getmembers()
            if not members or len(members) > MAX_ARCHIVE_MEMBERS:
                raise InstallError("Release archive is empty or has too many entries.")
            seen: set[str] = set()
            files: set[str] = set()
            total_size = 0
            for member in members:
                relative = PurePosixPath(member.name)
                parts = tuple(part for part in relative.parts if part not in ("", "."))
                if relative.is_absolute() or not parts or ".." in parts:
                    raise InstallError(f"Unsafe archive path rejected: {member.name}")
                if re.match(r"^[A-Za-z]:", member.name) or "\\" in member.name:
                    raise InstallError(f"Non-portable archive path rejected: {member.name}")
                name = "/".join(parts)
                if name in seen:
                    raise InstallError(f"Duplicate archive path rejected: {name}")
                seen.add(name)
                if member.issym() or member.islnk() or member.isdev() or member.isfifo():
                    raise InstallError(f"Unsupported archive entry rejected: {member.name}")
                if not (member.isdir() or member.isfile()):
                    raise InstallError(f"Unsupported archive entry type: {member.name}")
                if member.size < 0 or member.size > MAX_MEMBER_BYTES:
                    raise InstallError(f"Archive member exceeds the size limit: {name}")
                if member.isfile():
                    files.add(name)
                    total_size += member.size
                    if name not in REQUIRED_PACKAGE_FILES:
                        raise InstallError(f"Unexpected file in minimal runtime package: {name}")
                elif name not in ALLOWED_PACKAGE_DIRECTORIES:
                    raise InstallError(f"Unexpected directory in runtime package: {name}")

                target = destination.joinpath(*parts).resolve()
                if target != root and root not in target.parents:
                    raise InstallError(f"Archive path escapes installation staging directory: {member.name}")

            if total_size > MAX_UNCOMPRESSED_BYTES:
                raise InstallError("Uncompressed package exceeds the 300 MiB safety limit.")
            missing = REQUIRED_PACKAGE_FILES - files
            if missing:
                raise InstallError("Release package is missing: " + ", ".join(sorted(missing)))

            binary_name = "bin/potreby"
            binary_member = next(
                member for member in members
                if "/".join(part for part in PurePosixPath(member.name).parts if part not in ("", ".")) == binary_name
            )
            if not (binary_member.mode & 0o111):
                raise InstallError("The packaged bin/potreby file is not executable.")

            for member in members:
                parts = tuple(part for part in PurePosixPath(member.name).parts if part not in ("", "."))
                target = destination.joinpath(*parts)
                if member.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                source = archive.extractfile(member)
                if source is None:
                    raise InstallError(f"Could not read archive entry: {member.name}")
                with source, target.open("xb") as output:
                    shutil.copyfileobj(source, output)
                target.chmod(member.mode & 0o755)
    except InstallError:
        raise
    except (tarfile.TarError, OSError) as exc:
        raise InstallError(f"Could not safely extract the release archive: {exc}") from exc


def install(args: argparse.Namespace) -> Path:
    system = platform.system().lower()
    machine = platform.machine().lower()
    if system != "linux" or machine not in {"x86_64", "amd64"}:
        raise InstallError(f"This release installer supports Linux x86_64 only; detected {platform.system()} {platform.machine()}.")

    releases = request_json(f"{API}/releases?per_page=100")
    if not isinstance(releases, list):
        raise InstallError("GitHub did not return a release list.")

    release, archive_asset, checksum_asset = select_release(releases, args.release, args.include_prereleases)
    install_root = args.install_root.expanduser().resolve()
    destination = install_root / release["tag_name"]
    if destination.exists():
        raise InstallError(f"This release is already installed at {destination}")

    install_root.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix=".potreby-install-", dir=install_root))
    try:
        archive_path = stage / archive_asset["name"]
        checksum_path = stage / "SHA256SUMS"
        download_to(archive_asset["browser_download_url"], archive_path)
        download_to(checksum_asset["browser_download_url"], checksum_path)

        expected = expected_digest(checksum_path, archive_asset["name"])
        digest = hashlib.sha256(archive_path.read_bytes()).hexdigest()
        if digest != expected:
            raise InstallError("SHA-256 verification failed. The package was not installed.")

        payload = stage / "payload"
        payload.mkdir()
        safe_extract(archive_path, payload)
        binary = payload / "bin" / "potreby"
        if not binary.is_file() or binary.is_symlink():
            raise InstallError("The verified archive does not contain the required bin/potreby executable.")

        local_bin = Path.home() / ".local" / "bin"
        launcher = local_bin / "potreby"
        activation = activate_payload(
            payload, destination, launcher, binary.relative_to(payload).as_posix()
        )
        if activation["launcher_preserved"]:
            print(f"Existing launcher was not replaced: {launcher}", file=sys.stdout)
        return destination
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def main() -> int:
    parser = argparse.ArgumentParser(description="Install a verified prebuilt Potreby Linux x86_64 release.")
    parser.add_argument("--release", help="Install an exact GitHub Release tag (including previews).")
    parser.add_argument("--include-prereleases", action="store_true", help="Allow preview releases when choosing the newest release.")
    parser.add_argument(
        "--install-root",
        type=Path,
        default=Path.home() / ".local" / "opt" / "potreby",
        help="Versioned install root (default: ~/.local/opt/potreby).",
    )
    args = parser.parse_args()
    try:
        destination = install(args)
    except InstallError as exc:
        print(f"potreby-installer: {exc}", file=sys.stderr)
        return 2
    print(f"Potreby installed to: {destination}")
    print(f"Launcher: {Path.home() / '.local' / 'bin' / 'potreby'}")
    print("Start with: ~/.local/bin/potreby")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
