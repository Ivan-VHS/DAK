#!/usr/bin/env python3
"""Download DAK release artifacts for explicitly supported target profiles.

This tool is deliberately a downloader, not a disk imager or firmware flasher.
It downloads only repository release assets, verifies a release-published
SHA-256 checksum, and atomically publishes the verified file in a user-selected
directory. It never executes files or writes to a device.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "mobile-os" / "contracts" / "device-delivery-targets.v1.json"
USER_AGENT = "DAK-Device-Loader/1.0 (+https://github.com/Ivan-VHS/DAK)"
CHUNK_SIZE = 1024 * 1024
MAX_CHECKSUM_BYTES = 64 * 1024
ALLOWED_ASSET_HOST_SUFFIXES = (".github.com", ".githubusercontent.com")
ALLOWED_ASSET_HOSTS = {"github.com", "api.github.com"}


class LoaderError(ValueError):
    """Invalid target, unavailable artifact, or failed integrity check."""


class HttpsOnlyRedirect(urllib.request.HTTPRedirectHandler):
    """Reject redirects to non-HTTPS or non-GitHub asset hosts."""

    def redirect_request(self, request, response, code, message, headers, new_url):
        parsed = urllib.parse.urlparse(new_url)
        host = (parsed.hostname or "").lower()
        allowed = host in ALLOWED_ASSET_HOSTS or any(
            host.endswith(suffix) for suffix in ALLOWED_ASSET_HOST_SUFFIXES
        )
        if parsed.scheme != "https" or not allowed:
            raise LoaderError("download redirected outside the trusted HTTPS GitHub asset hosts")
        return super().redirect_request(request, response, code, message, headers, new_url)


def _opener() -> urllib.request.OpenerDirector:
    return urllib.request.build_opener(HttpsOnlyRedirect())


def load_catalog(path: Path = CATALOG_PATH) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise LoaderError(f"cannot read device target catalog: {error}") from error
    if not isinstance(value, dict) or value.get("schema") != "dak.device-delivery-targets.v1":
        raise LoaderError("device target catalog has an unsupported schema")
    if value.get("repository") != "Ivan-VHS/DAK":
        raise LoaderError("device target catalog points to an unexpected repository")
    products = value.get("products")
    if not isinstance(products, list) or not products:
        raise LoaderError("device target catalog contains no products")
    return value


def get_profile(catalog: dict[str, Any], product_id: str, target_id: str) -> dict[str, Any]:
    for product in catalog["products"]:
        if product.get("id") != product_id:
            continue
        for profile in product.get("profiles", []):
            if profile.get("id") == target_id:
                return profile
        raise LoaderError(f"unknown target '{target_id}' for product '{product_id}'")
    raise LoaderError(f"unknown product '{product_id}'")


def _safe_asset_name(name: str) -> str:
    if not isinstance(name, str) or not name or name in {".", ".."}:
        raise LoaderError("release asset has an invalid name")
    if Path(name).name != name or "/" in name or "\\" in name or "\x00" in name:
        raise LoaderError("release asset name contains a path")
    return name


def _allowed_api_url(url: str) -> bool:
    parsed = urllib.parse.urlparse(url)
    return parsed.scheme == "https" and parsed.hostname == "api.github.com"


def _open_url(url: str, timeout: int = 30):
    parsed = urllib.parse.urlparse(url)
    if parsed.scheme != "https":
        raise LoaderError("HTTPS is required")
    host = (parsed.hostname or "").lower()
    allowed = host in ALLOWED_ASSET_HOSTS or any(
        host.endswith(suffix) for suffix in ALLOWED_ASSET_HOST_SUFFIXES
    )
    if not allowed:
        raise LoaderError("URL is outside the trusted GitHub domains")
    request = urllib.request.Request(
        url,
        headers={"User-Agent": USER_AGENT, "Accept": "application/vnd.github+json"},
    )
    try:
        return _opener().open(request, timeout=timeout)
    except (urllib.error.URLError, TimeoutError, OSError) as error:
        raise LoaderError(f"network request failed: {error}") from error


def fetch_json(url: str) -> Any:
    if not _allowed_api_url(url):
        raise LoaderError("release API URL is not an approved GitHub API endpoint")
    with _open_url(url) as response:
        payload = response.read(8 * 1024 * 1024 + 1)
    if len(payload) > 8 * 1024 * 1024:
        raise LoaderError("release API response is too large")
    try:
        return json.loads(payload.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise LoaderError("GitHub returned invalid release JSON") from error


def _find_asset(release: dict[str, Any], pattern: str) -> dict[str, Any] | None:
    try:
        matcher = re.compile(pattern)
    except re.error as error:
        raise LoaderError(f"invalid asset pattern in target catalog: {error}") from error
    assets = release.get("assets", [])
    if not isinstance(assets, list):
        return None
    for asset in assets:
        if not isinstance(asset, dict):
            continue
        name = asset.get("name")
        if isinstance(name, str) and matcher.fullmatch(name):
            _safe_asset_name(name)
            url = asset.get("browser_download_url")
            if isinstance(url, str) and url.startswith("https://github.com/"):
                return asset
    return None


def select_release_asset(
    releases: list[dict[str, Any]],
    profile: dict[str, Any],
    requested_tag: str | None = None,
    include_prerelease: bool = False,
) -> tuple[dict[str, Any], dict[str, Any]] | None:
    """Return the newest matching, non-draft release asset and its release."""
    pattern = profile.get("release_asset_pattern")
    if not isinstance(pattern, str) or not pattern:
        raise LoaderError("this target does not publish a downloadable binary")
    for release in releases:
        if not isinstance(release, dict):
            continue
        if release.get("draft") is True:
            continue
        if requested_tag and release.get("tag_name") != requested_tag:
            continue
        if not include_prerelease and release.get("prerelease") is True:
            continue
        asset = _find_asset(release, pattern)
        if asset is not None:
            return release, asset
    return None


def _checksum_asset(
    release: dict[str, Any],
    artifact_name: str,
    checksum_config: dict[str, Any],
) -> dict[str, Any] | None:
    mode = checksum_config.get("mode")
    expected_name = (
        artifact_name + str(checksum_config.get("suffix", ""))
        if mode == "sidecar"
        else checksum_config.get("asset")
        if mode == "manifest"
        else None
    )
    if not isinstance(expected_name, str) or not expected_name:
        raise LoaderError("target checksum configuration is invalid")
    for asset in release.get("assets", []):
        if isinstance(asset, dict) and asset.get("name") == expected_name:
            url = asset.get("browser_download_url")
            if isinstance(url, str) and url.startswith("https://github.com/"):
                return asset
    return None


def parse_checksum(text: str, artifact_name: str, allow_unlabeled: bool = False) -> str:
    """Read either a sidecar containing a digest or a standard sha256sum manifest."""
    for raw_line in text.splitlines():
        line = raw_line.strip()
        if not line:
            continue
        match = re.fullmatch(r"([0-9a-fA-F]{64})(?:\s+[* ]?(.+))?", line)
        if not match:
            continue
        name = match.group(2)
        if (name is None and allow_unlabeled) or (name is not None and name.strip() == artifact_name):
            return match.group(1).lower()
    raise LoaderError(f"checksum file does not contain a SHA-256 entry for {artifact_name}")


def _read_checksum(asset: dict[str, Any], artifact_name: str, allow_unlabeled: bool = False) -> str:
    url = asset.get("browser_download_url")
    if not isinstance(url, str):
        raise LoaderError("checksum asset has no download URL")
    with _open_url(url) as response:
        payload = response.read(MAX_CHECKSUM_BYTES + 1)
    if len(payload) > MAX_CHECKSUM_BYTES:
        raise LoaderError("checksum asset exceeds the configured size limit")
    try:
        content = payload.decode("utf-8")
    except UnicodeDecodeError as error:
        raise LoaderError("checksum asset is not UTF-8 text") from error
    return parse_checksum(content, artifact_name, allow_unlabeled=allow_unlabeled)


def _hash_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while True:
            chunk = stream.read(CHUNK_SIZE)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def download_verified_asset(
    asset: dict[str, Any],
    expected_sha256: str,
    output_dir: Path,
    max_bytes: int,
) -> Path:
    """Download, verify, and atomically place one release asset in output_dir."""
    name = _safe_asset_name(asset.get("name"))
    url = asset.get("browser_download_url")
    if not isinstance(url, str) or not url.startswith("https://github.com/"):
        raise LoaderError("release asset does not have an approved HTTPS URL")
    if not re.fullmatch(r"[0-9a-f]{64}", expected_sha256):
        raise LoaderError("expected SHA-256 digest is invalid")
    if output_dir.is_symlink():
        raise LoaderError("output directory must not be a symbolic link")
    output_dir.mkdir(parents=True, exist_ok=True)
    if output_dir.is_symlink() or not output_dir.is_dir():
        raise LoaderError("output path is not a regular directory")
    output_dir = output_dir.resolve()
    destination = output_dir / name
    if destination.exists():
        if destination.is_symlink() or not destination.is_file():
            raise LoaderError("existing destination must be a regular file")
        if _hash_file(destination) == expected_sha256:
            return destination
        raise LoaderError("destination already exists with different contents; refusing to overwrite it")

    temporary_path: Path | None = None
    try:
        with _open_url(url, timeout=60) as response:
            content_length = response.headers.get("Content-Length")
            if content_length and int(content_length) > max_bytes:
                raise LoaderError("release asset exceeds the configured download limit")
            with tempfile.NamedTemporaryFile(
                mode="wb", prefix=".dak-download-", suffix=".part",
                dir=output_dir, delete=False,
            ) as output:
                temporary_path = Path(output.name)
                total = 0
                digest = hashlib.sha256()
                while True:
                    chunk = response.read(CHUNK_SIZE)
                    if not chunk:
                        break
                    total += len(chunk)
                    if total > max_bytes:
                        raise LoaderError("release asset exceeded the configured download limit")
                    digest.update(chunk)
                    output.write(chunk)
                output.flush()
                os.fsync(output.fileno())
        if digest.hexdigest() != expected_sha256:
            raise LoaderError("downloaded file SHA-256 does not match the release checksum")
        os.replace(temporary_path, destination)
        temporary_path = None
        return destination
    except (urllib.error.URLError, TimeoutError, OSError, ValueError) as error:
        if isinstance(error, LoaderError):
            raise
        raise LoaderError(f"download failed: {error}") from error
    finally:
        if temporary_path is not None:
            try:
                temporary_path.unlink()
            except FileNotFoundError:
                pass


def list_targets(catalog: dict[str, Any]) -> list[dict[str, str]]:
    rows: list[dict[str, str]] = []
    for product in catalog["products"]:
        for profile in product.get("profiles", []):
            rows.append({
                "product": product["id"],
                "product_name": product["name"],
                "target": profile["id"],
                "delivery": profile["delivery"],
                "support": profile["support"],
                "name": profile["name"],
            })
    return rows


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Download verified DAK / DAK ANTHEM release assets for declared target profiles."
    )
    subparsers = parser.add_subparsers(dest="command", required=True)
    subparsers.add_parser("targets", help="list declared products and device profiles")

    download = subparsers.add_parser("download", help="download one compatible release asset")
    download.add_argument("--product", required=True)
    download.add_argument("--target", required=True)
    download.add_argument("--output-dir", type=Path, default=Path.cwd())
    download.add_argument("--release-tag", default=None, help="pin an exact GitHub release tag")
    download.add_argument("--include-prerelease", action="store_true")

    return parser


def main(argv: list[str] | None = None) -> int:
    args = _build_parser().parse_args(argv)
    try:
        catalog = load_catalog()
        if args.command == "targets":
            print(json.dumps(list_targets(catalog), indent=2, ensure_ascii=False))
            return 0

        profile = get_profile(catalog, args.product, args.target)
        delivery = profile.get("delivery")
        if delivery == "pwa":
            print(f"DAK ANTHEM PWA: {profile.get('entry_url')}")
            print("Open this URL in a modern browser and use its Add to Home Screen / Install action.")
            print("This is a web app shell, not a mobile firmware image.")
            return 0
        if profile.get("support") == "unsupported":
            raise LoaderError("this device profile is explicitly unsupported; no image will be offered")
        if profile.get("support") == "release-pending":
            workflow = profile.get("build_workflow_url")
            raise LoaderError(
                "no signed Android companion APK is published as a GitHub Release asset yet; "
                f"build/release workflow: {workflow}"
            )
        if delivery != "image-download" or profile.get("support") != "experimental":
            raise LoaderError("this target is not enabled for binary download")

        releases_url = catalog.get("releases_api_url")
        releases = fetch_json(releases_url)
        if not isinstance(releases, list):
            raise LoaderError("GitHub release API did not return a release list")
        selected = select_release_asset(
            releases, profile, args.release_tag, args.include_prerelease
        )
        if selected is None:
            raise LoaderError("no published release asset matches this target profile")
        release, asset = selected
        checksum_config = profile.get("checksum")
        if not isinstance(checksum_config, dict):
            raise LoaderError("target profile has no checksum policy")
        checksum_asset = _checksum_asset(release, asset["name"], checksum_config)
        if checksum_asset is None:
            raise LoaderError("matching release does not contain the required SHA-256 checksum asset")
        expected = _read_checksum(
            checksum_asset,
            asset["name"],
            allow_unlabeled=checksum_config.get("mode") == "sidecar",
        )
        api_digest = asset.get("digest")
        if isinstance(api_digest, str) and api_digest.startswith("sha256:"):
            if api_digest.split(":", 1)[1].lower() != expected:
                raise LoaderError("release API digest and checksum sidecar disagree")
        destination = download_verified_asset(
            asset,
            expected,
            args.output_dir,
            int(catalog.get("max_download_bytes", 0)),
        )
        print(json.dumps({
            "status": "downloaded-and-verified",
            "product": args.product,
            "target": args.target,
            "release_tag": release.get("tag_name"),
            "release_published_at": release.get("published_at"),
            "asset": asset["name"],
            "sha256": expected,
            "path": str(destination),
            "next_step": profile.get("manual_next_step"),
            "device_writes_performed": False,
            "executed_downloaded_content": False,
        }, indent=2, ensure_ascii=False))
        return 0
    except (LoaderError, OSError, urllib.error.URLError) as error:
        print(f"dak-device-loader: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
