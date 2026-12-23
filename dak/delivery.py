"""Verified, device-aware downloads for DAK and DAK ANTHEM.

This module downloads published GitHub Release assets only. It never flashes a
partition, writes a disk, unlocks a bootloader, or installs an operating system.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable

CATALOG_PATH = Path(__file__).resolve().parent / "download-catalog.v1.json"
DEFAULT_TIMEOUT = 30
CHUNK_SIZE = 1024 * 1024


class DeliveryError(RuntimeError):
    """A release or download could not be safely used."""


@dataclass(frozen=True)
class ReleaseAsset:
    product_id: str
    release_tag: str
    release_name: str
    published_at: str
    prerelease: bool
    name: str
    url: str
    size: int
    digest: str


def load_catalog(path: Path | None = None) -> dict[str, Any]:
    catalog_path = path or CATALOG_PATH
    if catalog_path.is_symlink() or not catalog_path.is_file():
        raise DeliveryError("download catalog must be a regular, non-symlink file")
    if catalog_path.stat().st_size > 1024 * 1024:
        raise DeliveryError("download catalog exceeds 1 MiB")
    try:
        payload = json.loads(catalog_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise DeliveryError(f"cannot read download catalog: {error}") from error
    if not isinstance(payload, dict) or payload.get("schema") != "dak.download-catalog.v1":
        raise DeliveryError("unsupported download catalog schema")
    if payload.get("publisher") != "Ivan-VHS" or payload.get("repository") != "Ivan-VHS/DAK":
        raise DeliveryError("download catalog publisher or repository is not trusted")
    products = payload.get("products")
    if not isinstance(products, list) or not 1 <= len(products) <= 32:
        raise DeliveryError("download catalog product list is malformed")
    seen: set[str] = set()
    for product in products:
        if not isinstance(product, dict):
            raise DeliveryError("download catalog product entry must be an object")
        product_id = product.get("id")
        if not isinstance(product_id, str) or not re.fullmatch(r"[a-z0-9-]{3,64}", product_id):
            raise DeliveryError("download catalog contains an invalid product id")
        if product_id in seen:
            raise DeliveryError(f"duplicate product id: {product_id}")
        seen.add(product_id)
        if product.get("delivery") == "github-release-asset":
            pattern = product.get("asset_pattern")
            if not isinstance(pattern, str) or len(pattern) > 256:
                raise DeliveryError(f"{product_id}: asset pattern is invalid")
            try:
                re.compile(pattern)
            except re.error as error:
                raise DeliveryError(f"{product_id}: invalid asset pattern: {error}") from error
        elif product.get("delivery") not in {"hosted-pwa", "disabled-until-qualified-device"}:
            raise DeliveryError(f"{product_id}: unsupported delivery mode")
    return payload


def products(catalog: dict[str, Any] | None = None) -> list[dict[str, Any]]:
    return (catalog or load_catalog())["products"]


def product_by_id(product_id: str, catalog: dict[str, Any] | None = None) -> dict[str, Any]:
    for product in products(catalog):
        if product["id"] == product_id:
            return product
    raise DeliveryError(f"unknown product: {product_id}")


def _allowed_hosts(catalog: dict[str, Any]) -> set[str]:
    hosts = catalog.get("integrity", {}).get("allowed_download_hosts", [])
    if not isinstance(hosts, list) or not hosts or any(not isinstance(host, str) for host in hosts):
        raise DeliveryError("download host allowlist is missing or malformed")
    return {host.lower() for host in hosts}


def validate_download_url(url: str, catalog: dict[str, Any] | None = None) -> None:
    policy = catalog or load_catalog()
    parsed = urllib.parse.urlsplit(url)
    if parsed.scheme != "https" or not parsed.hostname or parsed.username or parsed.password:
        raise DeliveryError("download URL must use HTTPS without embedded credentials")
    if parsed.hostname.lower() not in _allowed_hosts(policy):
        raise DeliveryError(f"download host is not allowed: {parsed.hostname}")


def _request(url: str, *, token: str | None = None, binary: bool = False) -> urllib.request.Request:
    headers = {
        "User-Agent": "DAK-Delivery/1.0",
        "Accept": "application/octet-stream" if binary else "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
    }
    if token:
        headers["Authorization"] = f"Bearer {token}"
    return urllib.request.Request(url, headers=headers, method="GET")


def _open_checked(
    url: str,
    *,
    catalog: dict[str, Any],
    token: str | None = None,
    binary: bool = False,
    timeout: int = DEFAULT_TIMEOUT,
    opener: Callable[..., Any] | None = None,
):
    validate_download_url(url, catalog)
    open_fn = opener or urllib.request.urlopen
    try:
        response = open_fn(_request(url, token=token, binary=binary), timeout=timeout)
    except (OSError, urllib.error.URLError) as error:
        raise DeliveryError(f"network request failed: {error}") from error
    final_url = response.geturl() if hasattr(response, "geturl") else url
    validate_download_url(final_url, catalog)
    return response


def fetch_releases(
    *, token: str | None = None, catalog: dict[str, Any] | None = None,
    opener: Callable[..., Any] | None = None,
) -> list[dict[str, Any]]:
    policy = catalog or load_catalog()
    limit = int(policy.get("integrity", {}).get("maximum_release_count", 50))
    if not 1 <= limit <= 100:
        raise DeliveryError("release count limit is invalid")
    url = f"https://api.github.com/repos/Ivan-VHS/DAK/releases?per_page={limit}"
    token_value = token or os.getenv("GH_TOKEN") or os.getenv("GITHUB_TOKEN")
    with _open_checked(url, catalog=policy, token=token_value, opener=opener) as response:
        raw = response.read(4 * 1024 * 1024 + 1)
    if len(raw) > 4 * 1024 * 1024:
        raise DeliveryError("GitHub release metadata exceeds 4 MiB")
    try:
        data = json.loads(raw.decode("utf-8"))
    except (UnicodeError, json.JSONDecodeError) as error:
        raise DeliveryError(f"GitHub returned invalid release metadata: {error}") from error
    if not isinstance(data, list) or len(data) > limit:
        raise DeliveryError("GitHub returned an invalid release collection")
    return data


def find_release_assets(
    releases: list[dict[str, Any]], product_id: str, *, include_prereleases: bool = False,
    catalog: dict[str, Any] | None = None,
) -> list[ReleaseAsset]:
    policy = catalog or load_catalog()
    product = product_by_id(product_id, policy)
    if product.get("delivery") != "github-release-asset":
        return []
    pattern = re.compile(product["asset_pattern"])
    prefixes = product.get("release_tag_prefixes", [])
    maximum = int(product.get("maximum_bytes", 0))
    if maximum <= 0:
        raise DeliveryError(f"{product_id}: maximum download size is invalid")
    found: list[ReleaseAsset] = []
    for release in releases:
        if not isinstance(release, dict) or release.get("draft") is True:
            continue
        tag = release.get("tag_name")
        if not isinstance(tag, str) or not any(tag.startswith(prefix) for prefix in prefixes):
            continue
        prerelease = release.get("prerelease") is True
        if prerelease and not include_prereleases:
            continue
        assets = release.get("assets", [])
        if not isinstance(assets, list) or len(assets) > int(policy["integrity"]["maximum_asset_count_per_release"]):
            raise DeliveryError(f"{tag}: malformed release asset list")
        for asset in assets:
            if not isinstance(asset, dict):
                continue
            name = asset.get("name")
            url = asset.get("browser_download_url")
            size = asset.get("size")
            digest = asset.get("digest") or ""
            if not isinstance(name, str) or not pattern.fullmatch(name):
                continue
            if not isinstance(url, str):
                raise DeliveryError(f"{tag}/{name}: release asset has no download URL")
            validate_download_url(url, policy)
            if not isinstance(size, int) or isinstance(size, bool) or size <= 0 or size > maximum:
                raise DeliveryError(f"{tag}/{name}: asset size is outside the allowed range")
            if not isinstance(digest, str):
                digest = ""
            if digest and not re.fullmatch(r"sha256:[0-9a-fA-F]{64}", digest):
                raise DeliveryError(f"{tag}/{name}: malformed publisher digest")
            found.append(ReleaseAsset(
                product_id=product_id,
                release_tag=tag,
                release_name=str(release.get("name") or tag),
                published_at=str(release.get("published_at") or ""),
                prerelease=prerelease,
                name=name,
                url=url,
                size=size,
                digest=digest.lower(),
            ))
    found.sort(key=lambda item: (item.published_at, item.release_tag), reverse=True)
    return found


def download_asset(
    asset: ReleaseAsset,
    output_dir: Path,
    *,
    allow_unverified: bool = False,
    force: bool = False,
    catalog: dict[str, Any] | None = None,
    token: str | None = None,
    opener: Callable[..., Any] | None = None,
) -> Path:
    policy = catalog or load_catalog()
    product = product_by_id(asset.product_id, policy)
    required = policy.get("integrity", {}).get("require_release_asset_digest", True)
    if required and not asset.digest and not allow_unverified:
        raise DeliveryError("publisher SHA-256 digest is absent; refusing an unverified download")
    if not asset.digest and not allow_unverified:
        raise DeliveryError("asset has no publisher SHA-256 digest; use --allow-unverified only after review")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._+-]{0,199}", asset.name) or asset.name in {".", ".."}:
        raise DeliveryError("release asset filename is unsafe")
    output_dir.mkdir(parents=True, exist_ok=True)
    if output_dir.is_symlink() or not output_dir.is_dir():
        raise DeliveryError("output directory must be a real directory, not a symlink")
    target = output_dir / asset.name
    temporary = output_dir / (asset.name + ".part")
    if target.exists() and not force:
        raise DeliveryError(f"file already exists: {target} (use --force to replace it)")
    if temporary.is_symlink() or (temporary.exists() and not temporary.is_file()):
        raise DeliveryError("temporary download path is unsafe")
    if temporary.exists():
        temporary.unlink()

    maximum = int(product["maximum_bytes"])
    digest = hashlib.sha256()
    total = 0
    token_value = token or os.getenv("GH_TOKEN") or os.getenv("GITHUB_TOKEN")
    try:
        with _open_checked(asset.url, catalog=policy, token=token_value, binary=True, opener=opener) as response:
            declared_length = response.headers.get("Content-Length") if hasattr(response, "headers") else None
            if declared_length:
                try:
                    if int(declared_length) > maximum:
                        raise DeliveryError("server-declared download exceeds the configured size limit")
                except ValueError:
                    raise DeliveryError("server returned an invalid Content-Length")
            with temporary.open("xb") as stream:
                while True:
                    chunk = response.read(CHUNK_SIZE)
                    if not chunk:
                        break
                    total += len(chunk)
                    if total > maximum or total > asset.size:
                        raise DeliveryError("download exceeded its declared or configured size")
                    digest.update(chunk)
                    stream.write(chunk)
                stream.flush()
                os.fsync(stream.fileno())
        if total != asset.size:
            raise DeliveryError(f"download size mismatch: expected {asset.size}, received {total}")
        actual = digest.hexdigest()
        expected = asset.digest.removeprefix("sha256:").lower()
        if expected and actual != expected:
            raise DeliveryError("SHA-256 mismatch; downloaded asset was rejected")
        if target.exists() and not force:
            raise DeliveryError(f"file appeared during download: {target}")
        os.replace(temporary, target)
        return target
    except Exception:
        try:
            if temporary.exists() and not temporary.is_symlink():
                temporary.unlink()
        except OSError:
            pass
        raise


def describe_products(releases: list[dict[str, Any]], *, include_prereleases: bool = False,
                      catalog: dict[str, Any] | None = None) -> list[dict[str, Any]]:
    policy = catalog or load_catalog()
    rows: list[dict[str, Any]] = []
    for product in products(policy):
        delivery = product["delivery"]
        if delivery == "hosted-pwa":
            rows.append({"id": product["id"], "name": product["name"], "availability": "hosted-pwa", "notice": product["notice"]})
        elif delivery == "disabled-until-qualified-device":
            rows.append({"id": product["id"], "name": product["name"], "availability": "disabled", "notice": product["notice"]})
        else:
            assets = find_release_assets(releases, product["id"], include_prereleases=include_prereleases, catalog=policy)
            chosen = assets[0] if assets else None
            rows.append({
                "id": product["id"],
                "name": product["name"],
                "availability": "available" if chosen else "not-published",
                "release_tag": chosen.release_tag if chosen else None,
                "asset": chosen.name if chosen else None,
                "digest_verified": bool(chosen and chosen.digest),
                "notice": product["notice"],
            })
    return rows
