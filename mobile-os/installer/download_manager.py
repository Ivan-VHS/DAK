#!/usr/bin/env python3
"""List and download published DAK release assets without touching devices.

GitHub asset digests establish transport integrity only. They are not a
publisher signature, and a DAK ANTHEM bundle still needs Ed25519 verification
and an exact, physically qualified device profile before native deployment.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any
from urllib.parse import urlparse
from urllib.request import HTTPRedirectHandler, Request, build_opener

API_URL = "https://api.github.com/repos/Ivan-VHS/DAK/releases?per_page=100"
OWNER = "Ivan-VHS"
REPOSITORY = "DAK"
MAX_API_BYTES = 2 * 1024 * 1024
MAX_ASSET_BYTES = 8 * 1024**3
CHUNK_BYTES = 1024 * 1024
ALLOWED_REDIRECT_HOSTS = {
    "api.github.com",
    "github.com",
    "release-assets.githubusercontent.com",
    "objects.githubusercontent.com",
}
ALLOWED_ASSET_HOSTS = {
    "github.com",
    "release-assets.githubusercontent.com",
    "objects.githubusercontent.com",
}
ASSET_NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,179}$")
SHA256 = re.compile(r"^sha256:([0-9a-fA-F]{64})$")


class DownloadError(RuntimeError):
    """The release catalog or artifact failed a trust or integrity check."""


@dataclass(frozen=True)
class ReleaseAsset:
    name: str
    kind: str
    tag_name: str
    release_name: str
    published_at: str
    archival: bool
    size: int
    sha256: str
    download_url: str


class GitHubRedirectHandler(HTTPRedirectHandler):
    """Reject an untrusted redirect before urllib sends the next request."""

    def redirect_request(self, request, response, code, message, headers, new_url):
        try:
            parsed = urlparse(new_url)
            safe_port = parsed.port in (None, 443)
        except ValueError:
            safe_port = False
            parsed = urlparse("https://invalid.invalid")
        if (
            parsed.scheme != "https"
            or parsed.hostname not in ALLOWED_REDIRECT_HOSTS
            or not safe_port
        ):
            raise DownloadError("Redirect blocked: destination is not an approved GitHub HTTPS host")
        return super().redirect_request(
            request, response, code, message, headers, new_url
        )


def _open_request(request: Request, timeout: int = 30):
    opener = build_opener(GitHubRedirectHandler())
    return opener.open(request, timeout=timeout)


def _read_limited(response: Any, maximum: int) -> bytes:
    chunks: list[bytes] = []
    total = 0
    while True:
        chunk = response.read(min(CHUNK_BYTES, maximum + 1 - total))
        if not chunk:
            break
        total += len(chunk)
        if total > maximum:
            raise DownloadError("Server response exceeds the configured size limit")
        chunks.append(chunk)
    return b"".join(chunks)


def _allowed_asset_url(raw_url: str) -> bool:
    try:
        parsed = urlparse(raw_url)
        port_is_safe = parsed.port in (None, 443)
    except ValueError:
        return False
    expected_prefix = f"/{OWNER}/{REPOSITORY}/releases/download/"
    return (
        parsed.scheme == "https"
        and parsed.hostname == "github.com"
        and parsed.username is None
        and parsed.password is None
        and port_is_safe
        and parsed.path.startswith(expected_prefix)
    )


def _asset_kind(name: str) -> str | None:
    lowered = name.lower()
    if lowered.endswith(".dakbundle"):
        return "anthem-android-bundle"
    if lowered.endswith(".iso.zst") or lowered.endswith(".iso"):
        return "dak-desktop-image"
    return None


def _published_key(release: dict[str, Any]) -> str:
    value = release.get("published_at") or release.get("created_at") or ""
    return value if isinstance(value, str) else ""


def load_release_catalog(api_url: str = API_URL) -> list[ReleaseAsset]:
    request = Request(
        api_url,
        headers={
            "Accept": "application/vnd.github+json",
            "X-GitHub-Api-Version": "2022-11-28",
            "User-Agent": "DAK-Release-Downloader/1.0",
        },
    )
    try:
        with _open_request(request) as response:
            raw = _read_limited(response, MAX_API_BYTES)
    except DownloadError:
        raise
    except Exception as exc:
        raise DownloadError(f"Could not fetch GitHub release catalog: {exc}") from exc

    try:
        payload = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DownloadError("GitHub returned invalid release JSON") from exc
    if not isinstance(payload, list):
        raise DownloadError("GitHub release response is not a list")

    releases = [
        item for item in payload
        if isinstance(item, dict) and not item.get("draft", False)
    ]
    if not releases:
        return []

    newest = max(releases, key=_published_key)
    newest_tag = newest.get("tag_name")
    if not isinstance(newest_tag, str) or not newest_tag:
        raise DownloadError("Newest release has no valid tag")

    catalog: list[ReleaseAsset] = []
    for release in releases:
        tag = release.get("tag_name")
        if not isinstance(tag, str) or not tag:
            continue
        release_name = release.get("name")
        if not isinstance(release_name, str) or not release_name:
            release_name = tag
        published = _published_key(release)
        assets = release.get("assets", [])
        if not isinstance(assets, list):
            continue

        for asset in assets:
            if not isinstance(asset, dict):
                continue
            name = asset.get("name")
            kind = _asset_kind(name) if isinstance(name, str) else None
            if kind is None:
                continue
            if not ASSET_NAME.fullmatch(name) or Path(name).name != name:
                continue
            size = asset.get("size")
            if isinstance(size, bool) or not isinstance(size, int):
                continue
            if size <= 0 or size > MAX_ASSET_BYTES:
                continue
            digest_match = SHA256.fullmatch(str(asset.get("digest", "")))
            if digest_match is None:
                continue
            download_url = asset.get("browser_download_url")
            if not isinstance(download_url, str) or not _allowed_asset_url(download_url):
                continue

            catalog.append(ReleaseAsset(
                name=name,
                kind=kind,
                tag_name=tag,
                release_name=release_name,
                published_at=published,
                archival=tag != newest_tag,
                size=size,
                sha256=digest_match.group(1).lower(),
                download_url=download_url,
            ))

    catalog.sort(key=lambda item: (item.published_at, item.name), reverse=True)
    return catalog


def download_asset(
    asset: ReleaseAsset,
    destination: str | Path,
    *,
    allow_archival: bool = False,
    overwrite: bool = False,
) -> Path:
    if asset.archival and not allow_archival:
        raise DownloadError(
            "This artifact belongs to an older release. "
            "Pass allow_archival=True only after reviewing the release notes."
        )
    if not _allowed_asset_url(asset.download_url):
        raise DownloadError("Artifact URL is outside the official DAK release path")
    if not ASSET_NAME.fullmatch(asset.name) or Path(asset.name).name != asset.name:
        raise DownloadError("Artifact filename is not safe")
    if asset.size <= 0 or asset.size > MAX_ASSET_BYTES:
        raise DownloadError("Artifact size is outside the configured limit")
    if not re.fullmatch(r"[0-9a-f]{64}", asset.sha256):
        raise DownloadError("Catalog does not contain a valid SHA-256 digest")

    directory = Path(destination).expanduser().resolve()
    directory.mkdir(parents=True, exist_ok=True)
    final_path = directory / asset.name
    if final_path.exists() and not overwrite:
        raise DownloadError(f"Refusing to overwrite existing file: {final_path}")

    request = Request(
        asset.download_url,
        headers={"User-Agent": "DAK-Release-Downloader/1.0"},
    )
    temporary_path: str | None = None
    digest = hashlib.sha256()
    total = 0

    try:
        with _open_request(request, timeout=90) as response:
            final_url = response.geturl() if hasattr(response, "geturl") else asset.download_url
            final_host = urlparse(final_url).hostname
            try:
                final_url_parts = urlparse(final_url)
                final_port_is_safe = final_url_parts.port in (None, 443)
            except ValueError:
                final_port_is_safe = False
                final_url_parts = urlparse("https://invalid.invalid")
            if (
                final_url_parts.scheme != "https"
                or final_host not in ALLOWED_ASSET_HOSTS
                or not final_port_is_safe
            ):
                raise DownloadError("Download redirected outside approved GitHub hosts")

            with tempfile.NamedTemporaryFile(
                mode="wb",
                prefix=f".{asset.name}.",
                suffix=".part",
                dir=directory,
                delete=False,
            ) as output:
                temporary_path = output.name
                while True:
                    chunk = response.read(CHUNK_BYTES)
                    if not chunk:
                        break
                    total += len(chunk)
                    if total > asset.size or total > MAX_ASSET_BYTES:
                        raise DownloadError("Downloaded bytes exceed the declared artifact size")
                    digest.update(chunk)
                    output.write(chunk)

                output.flush()
                os.fsync(output.fileno())

        if total != asset.size:
            raise DownloadError(
                f"Downloaded size mismatch: expected {asset.size}, received {total}"
            )
        if digest.hexdigest() != asset.sha256:
            raise DownloadError("Downloaded SHA-256 does not match GitHub release metadata")
        if overwrite:
            os.replace(temporary_path, final_path)
        else:
            # link() is atomic and fails rather than replacing a concurrently
            # created destination on the same filesystem.
            os.link(temporary_path, final_path)
            os.unlink(temporary_path)
        temporary_path = None
        return final_path
    except DownloadError:
        raise
    except Exception as exc:
        raise DownloadError(f"Artifact download failed: {exc}") from exc
    finally:
        if temporary_path is not None:
            try:
                os.unlink(temporary_path)
            except FileNotFoundError:
                pass


def _print_catalog(items: list[ReleaseAsset]) -> None:
    if not items:
        print("No downloadable DAK / DAK ANTHEM release assets are published.")
        return
    for item in items:
        status = "ARCHIVAL" if item.archival else "LATEST RELEASE"
        print(
            f"{status:14} {item.kind:23} {item.name} "
            f"({item.size} bytes, {item.tag_name})"
        )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="List and safely download DAK release assets; never flashes a device."
    )
    parser.add_argument("--api-url", default=API_URL, help=argparse.SUPPRESS)
    parser.add_argument("--download", metavar="ASSET_NAME")
    parser.add_argument("--out", type=Path, default=Path("downloads"))
    parser.add_argument("--allow-archival", action="store_true")
    parser.add_argument("--overwrite", action="store_true")
    args = parser.parse_args(argv)

    try:
        catalog = load_release_catalog(args.api_url)
        if args.download is None:
            _print_catalog(catalog)
            return 0
        matches = [item for item in catalog if item.name == args.download]
        if len(matches) != 1:
            raise DownloadError("Asset is not present exactly once in the official release catalog")
        path = download_asset(
            matches[0],
            args.out,
            allow_archival=args.allow_archival,
            overwrite=args.overwrite,
        )
        print(f"Verified SHA-256 and saved: {path}")
        print("This is a downloaded artifact only; no disk, firmware or boot slot was changed.")
        return 0
    except DownloadError as exc:
        print(f"download-manager: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
