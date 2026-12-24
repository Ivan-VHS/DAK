#!/usr/bin/env python3
"""Download-only DAK / DAK ANTHEM setup helper.

Discovers public GitHub Releases assets, requires a published SHA-256 digest
or checksum sidecar, verifies bytes before publishing the local file, and
never installs, executes or flashes anything.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import sys
import tempfile
from pathlib import Path
from typing import Any
from urllib.error import HTTPError, URLError
from urllib.parse import urlparse
from urllib.request import HTTPRedirectHandler, Request, build_opener

REPOSITORY = "Ivan-VHS/DAK"
RELEASES_API = f"https://api.github.com/repos/{REPOSITORY}/releases?per_page=100"
USER_AGENT = "DAK-Download-Center/1.0"
CHUNK_SIZE = 1024 * 1024
MAX_DOWNLOAD_BYTES = 8 * 1024 * 1024 * 1024
MAX_METADATA_BYTES = 16 * 1024 * 1024
SHA256_RE = re.compile(r"^[0-9a-fA-F]{64}$")
ALLOWED_HOSTS = {
    "api.github.com",
    "github.com",
    "objects.githubusercontent.com",
    "release-assets.githubusercontent.com",
}


class DownloadError(RuntimeError):
    """An artifact could not be safely discovered or downloaded."""


class GitHubRedirectHandler(HTTPRedirectHandler):
    """Keep release downloads on the GitHub HTTPS asset infrastructure."""

    def redirect_request(self, request, file_pointer, code, message, headers, new_url):
        parsed = urlparse(new_url)
        if parsed.scheme != "https" or parsed.hostname not in ALLOWED_HOSTS:
            raise HTTPError(new_url, code, "Refusing a redirect outside GitHub HTTPS hosts.", headers, file_pointer)
        return super().redirect_request(
            request, file_pointer, code, message, headers, new_url
        )


OPENER = build_opener(GitHubRedirectHandler())


def host_profile() -> tuple[str, str]:
    system = platform.system().lower()
    machine = platform.machine().lower()
    if machine in {"amd64", "x86_64", "x64"}:
        arch = "x86_64"
    elif machine in {"arm64", "aarch64"}:
        arch = "arm64"
    else:
        arch = machine or "unknown"
    family = {
        "windows": "windows",
        "darwin": "macos",
        "linux": "linux",
    }.get(system, system or "unknown")
    return family, arch


def _request(url: str) -> Request:
    parsed = urlparse(url)
    if parsed.scheme != "https" or parsed.hostname not in ALLOWED_HOSTS:
        raise DownloadError("Refusing a non-GitHub HTTPS URL.")
    return Request(url, headers={
        "User-Agent": USER_AGENT,
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
    })


def _open(url: str, timeout: int):
    return OPENER.open(_request(url), timeout=timeout)


def fetch_json(url: str = RELEASES_API) -> Any:
    try:
        with _open(url, timeout=30) as response:
            payload = response.read(MAX_METADATA_BYTES + 1)
    except (HTTPError, URLError, TimeoutError) as exc:
        raise DownloadError(f"GitHub release lookup failed: {exc}") from exc
    if len(payload) > MAX_METADATA_BYTES:
        raise DownloadError("Release catalogue exceeded the 16 MiB safety limit.")
    try:
        return json.loads(payload.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DownloadError("GitHub returned an invalid release catalogue.") from exc


def release_asset_list(releases: Any) -> list[tuple[dict[str, Any], dict[str, Any]]]:
    if not isinstance(releases, list):
        raise DownloadError("GitHub release response must be a list.")
    found: list[tuple[dict[str, Any], dict[str, Any]]] = []
    for release in releases:
        if not isinstance(release, dict) or release.get("draft", False):
            continue
        assets = release.get("assets", [])
        if not isinstance(assets, list):
            continue
        for asset in assets:
            if isinstance(asset, dict) and isinstance(asset.get("name"), str):
                found.append((release, asset))
    return found


def parse_checksum(text: str, filename: str) -> str | None:
    for line in text.splitlines():
        parts = line.strip().split()
        if not parts or not SHA256_RE.fullmatch(parts[0]):
            continue
        if len(parts) > 1:
            listed_name = parts[-1].lstrip("*")
            if Path(listed_name).name != filename:
                continue
        return parts[0].lower()
    return None


def fetch_text(url: str) -> str:
    try:
        with _open(url, timeout=30) as response:
            data = response.read(64 * 1024 + 1)
    except (HTTPError, URLError, TimeoutError) as exc:
        raise DownloadError(f"Could not read checksum sidecar: {exc}") from exc
    if len(data) > 64 * 1024:
        raise DownloadError("Checksum sidecar exceeded the 64 KiB safety limit.")
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise DownloadError("Checksum sidecar is not UTF-8 text.") from exc


def asset_checksum(release: dict[str, Any], asset: dict[str, Any]) -> str | None:
    digest = asset.get("digest")
    if isinstance(digest, str) and digest.startswith("sha256:"):
        value = digest.partition(":")[2].lower()
        if SHA256_RE.fullmatch(value):
            return value

    names = {
        f"{asset['name']}.sha256",
        f"{asset['name']}.sha256sum",
        "SHA256SUMS",
        "SHA256SUMS.txt",
    }
    for sidecar in release.get("assets", []):
        if not isinstance(sidecar, dict) or sidecar.get("name") not in names:
            continue
        content = fetch_text(str(sidecar.get("browser_download_url") or ""))
        value = parse_checksum(content, asset["name"])
        if value:
            return value
    return None


def _timestamp(release: dict[str, Any]) -> str:
    return str(release.get("published_at") or release.get("created_at") or "")


def find_artifact(
    releases: Any, kind: str
) -> tuple[dict[str, Any], dict[str, Any], str]:
    candidates: list[tuple[dict[str, Any], dict[str, Any]]] = []
    for release, asset in release_asset_list(releases):
        name = asset["name"].lower()
        tag = str(release.get("tag_name") or "")
        if kind == "dak-iso":
            matches = (name.endswith(".iso") or name.endswith(".iso.zst")) and (
                name.startswith("dak") or name.startswith("duckos")
            )
        elif kind == "anthem-apk":
            matches = name.endswith(".apk") and tag.startswith("dak-anthem-v")
        else:
            raise DownloadError(f"Unknown artifact type: {kind}")
        if matches:
            candidates.append((release, asset))

    candidates.sort(key=lambda pair: _timestamp(pair[0]), reverse=True)
    for release, asset in candidates:
        checksum = asset_checksum(release, asset)
        if checksum:
            return release, asset, checksum
    if kind == "anthem-apk":
        raise DownloadError(
            "No signed DAK ANTHEM APK with a verifiable SHA-256 is published yet."
        )
    raise DownloadError("No DAK ISO with a verifiable SHA-256 is published yet.")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(CHUNK_SIZE), b""):
            digest.update(chunk)
    return digest.hexdigest()


def download_asset(
    asset: dict[str, Any], expected_sha256: str, output_dir: Path, force: bool = False
) -> Path:
    name = asset.get("name")
    url = asset.get("browser_download_url")
    if (
        not isinstance(name, str) or not name or name in {".", ".."} or
        "/" in name or "\\" in name or ":" in name
    ):
        raise DownloadError("Release asset has an unsafe filename.")
    if not isinstance(url, str):
        raise DownloadError("Release asset has no download URL.")
    if not SHA256_RE.fullmatch(expected_sha256):
        raise DownloadError("Expected SHA-256 is malformed.")

    output_dir.mkdir(parents=True, exist_ok=True)
    if output_dir.is_symlink() or not output_dir.is_dir():
        raise DownloadError("Output path must be a regular directory.")
    destination = output_dir / name
    if destination.exists() and not force:
        raise DownloadError(f"{destination} already exists; use --force to replace it.")

    part_path: Path | None = None
    digest = hashlib.sha256()
    total = 0
    try:
        with _open(url, timeout=60) as response:
            declared = response.headers.get("Content-Length")
            if declared and int(declared) > MAX_DOWNLOAD_BYTES:
                raise DownloadError("Artifact exceeds the 8 GiB download limit.")
            descriptor, temporary_name = tempfile.mkstemp(
                prefix=f".{name}.", suffix=".part", dir=output_dir
            )
            os.close(descriptor)
            part_path = Path(temporary_name)
            with part_path.open("wb") as output:
                while True:
                    chunk = response.read(CHUNK_SIZE)
                    if not chunk:
                        break
                    total += len(chunk)
                    if total > MAX_DOWNLOAD_BYTES:
                        raise DownloadError("Artifact exceeded the 8 GiB download limit.")
                    digest.update(chunk)
                    output.write(chunk)
                output.flush()
                os.fsync(output.fileno())
        actual = digest.hexdigest()
        if actual.lower() != expected_sha256.lower():
            raise DownloadError(
                f"SHA-256 mismatch: expected {expected_sha256}, got {actual}."
            )
        if destination.exists() and not force:
            raise DownloadError(f"{destination} appeared during download.")
        os.replace(part_path, destination)
        part_path = None
        return destination
    except DownloadError:
        raise
    except (HTTPError, URLError, TimeoutError, OSError, ValueError) as exc:
        raise DownloadError(f"Artifact download failed: {exc}") from exc
    finally:
        if part_path is not None:
            try:
                part_path.unlink()
            except OSError:
                pass


def print_catalog(releases: Any) -> int:
    for kind, title in (
        ("dak-iso", "DAK x86_64 boot image"),
        ("anthem-apk", "DAK ANTHEM Android APK"),
    ):
        try:
            release, asset, checksum = find_artifact(releases, kind)
        except DownloadError as exc:
            print(f"{title}: unavailable — {exc}")
            continue
        print(
            f"{title}: {asset['name']} | tag={release.get('tag_name')} "
            f"| sha256={checksum}"
        )
    print("DAK ANTHEM PWA: source is published; use HTTPS hosting or the local preview.")
    return 0


def make_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Discover and download published DAK artifacts. Download only; no flashing."
    )
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("platform", help="show this host's OS and CPU architecture")
    sub.add_parser("catalog", help="show published downloadable release assets")
    pwa = sub.add_parser("pwa", help="show how to run the DAK ANTHEM web shell")
    pwa.add_argument("--repository", action="store_true", help="print the PWA source path")
    download = sub.add_parser("download", help="download one verified release asset")
    download.add_argument("artifact", choices=("dak-iso", "anthem-apk"))
    download.add_argument("--output-dir", type=Path, default=Path.home() / "Downloads" / "DAK")
    download.add_argument("--force", action="store_true", help="replace an existing file after verification")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = make_parser().parse_args(argv)
    if args.command == "platform":
        family, arch = host_profile()
        print(f"host={family} architecture={arch}")
        print("This profile is informational; device-specific boot support still requires qualification.")
        return 0
    if args.command == "pwa":
        if args.repository:
            print("PWA source: mobile-dak/")
        print("Local preview: from the DAK repository root run: python -m http.server 8000")
        print("Then open http://localhost:8000/mobile-dak/ and use Add to Home Screen.")
        print("The PWA is a web shell, not a replacement mobile operating system.")
        return 0

    releases = fetch_json()
    if args.command == "catalog":
        return print_catalog(releases)

    try:
        release, asset, checksum = find_artifact(releases, args.artifact)
        destination = download_asset(asset, checksum, args.output_dir, args.force)
    except DownloadError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    print(f"Downloaded and SHA-256 verified: {destination}")
    print(f"Release: {release.get('tag_name')} ({_timestamp(release)})")
    print("No installation or device modification was performed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
