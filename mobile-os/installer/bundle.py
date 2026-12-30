"""Validate signed DAK ANTHEM OS bundles before any device operation."""

from __future__ import annotations

import base64
import hashlib
import json
import stat
import zipfile
from dataclasses import dataclass
from pathlib import PurePosixPath
from typing import Any

BUNDLE_CONTRACT = "dak-anthem.os-bundle.v1"
TRUST_CONTRACT = "dak-anthem.trusted-keys.v1"
PRODUCT_NAME = "DAK ANTHEM"
MAX_ENTRIES = 128
MAX_MANIFEST_BYTES = 256 * 1024
MAX_TOTAL_UNCOMPRESSED_BYTES = 8 * 1024**3
MAX_IMAGE_BYTES = 4 * 1024**3
ALLOWED_PARTITIONS = {
    "boot", "init_boot", "vendor_boot", "dtbo", "vbmeta", "vbmeta_system",
    "vbmeta_vendor", "recovery", "system", "system_ext", "product", "vendor",
}


class BundleError(ValueError):
    """The bundle is malformed, untrusted or incompatible with this installer."""


@dataclass(frozen=True)
class PartitionImage:
    partition: str
    archive_path: str
    sha256: str
    size: int


@dataclass(frozen=True)
class BundleInfo:
    release: str
    device_codename: str
    soc: str
    install_mode: str
    images: tuple[PartitionImage, ...]
    key_id: str
    manifest: dict[str, Any]


def _read_json(raw: bytes, label: str) -> dict[str, Any]:
    try:
        value = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise BundleError(f"{label} is not valid UTF-8 JSON") from exc
    if not isinstance(value, dict):
        raise BundleError(f"{label} must be a JSON object")
    return value


def _safe_archive_path(raw_path: str) -> str:
    if not isinstance(raw_path, str) or not raw_path or "\\" in raw_path:
        raise BundleError("Bundle contains an invalid archive path")
    path = PurePosixPath(raw_path)
    if path.is_absolute() or any(part in {"", ".", ".."} for part in path.parts):
        raise BundleError(f"Unsafe archive path: {raw_path!r}")
    if path.as_posix() != raw_path:
        raise BundleError(f"Non-canonical archive path: {raw_path!r}")
    return raw_path


def _load_trusted_keys(path: str) -> dict[str, bytes]:
    try:
        with open(path, "rb") as stream:
            raw = stream.read(128 * 1024)
    except OSError as exc:
        raise BundleError(f"Cannot read release trust store: {exc}") from exc

    data = _read_json(raw, "Trust store")
    if data.get("contract") != TRUST_CONTRACT or data.get("version") != 1:
        raise BundleError("Unsupported trust-store contract")

    keys: dict[str, bytes] = {}
    entries = data.get("keys")
    if not isinstance(entries, list):
        raise BundleError("Trust-store keys must be an array")

    for entry in entries:
        if not isinstance(entry, dict):
            raise BundleError("Invalid trust-store key entry")
        key_id = entry.get("id")
        encoded = entry.get("public_key_ed25519")
        if not isinstance(key_id, str) or not key_id or len(key_id) > 96:
            raise BundleError("Invalid trusted key identifier")
        if key_id in keys:
            raise BundleError(f"Duplicate trusted key identifier: {key_id}")
        if not isinstance(encoded, str):
            raise BundleError(f"Missing Ed25519 public key for {key_id}")
        try:
            public_key = base64.b64decode(encoded, validate=True)
        except (ValueError, base64.binascii.Error) as exc:
            raise BundleError(f"Invalid base64 public key for {key_id}") from exc
        if len(public_key) != 32:
            raise BundleError(f"Ed25519 public key for {key_id} must be 32 bytes")
        keys[key_id] = public_key
    return keys


def verify_bundle(bundle_path: str, trust_store_path: str) -> BundleInfo:
    """Verify archive layout, Ed25519 signature and each payload digest."""
    keys = _load_trusted_keys(trust_store_path)
    if not keys:
        raise BundleError("No release signing keys are trusted on this build")

    try:
        archive = zipfile.ZipFile(bundle_path, "r")
    except (OSError, zipfile.BadZipFile) as exc:
        raise BundleError("Selected file is not a valid DAK bundle") from exc

    with archive:
        infos = archive.infolist()
        if not infos or len(infos) > MAX_ENTRIES:
            raise BundleError("Bundle entry count is outside the allowed range")

        total_size = 0
        by_name: dict[str, zipfile.ZipInfo] = {}
        for info in infos:
            name = _safe_archive_path(info.filename)
            if name in by_name:
                raise BundleError(f"Duplicate archive entry: {name}")
            mode = info.external_attr >> 16
            if stat.S_ISLNK(mode):
                raise BundleError(f"Symbolic links are not allowed: {name}")
            if info.is_dir():
                continue
            total_size += info.file_size
            if total_size > MAX_TOTAL_UNCOMPRESSED_BYTES:
                raise BundleError("Bundle exceeds the maximum expanded size")
            by_name[name] = info

        if "manifest.json" not in by_name or "manifest.sig" not in by_name:
            raise BundleError("Bundle must contain manifest.json and manifest.sig")

        manifest_info = by_name["manifest.json"]
        if manifest_info.file_size > MAX_MANIFEST_BYTES:
            raise BundleError("Bundle manifest is too large")
        manifest_raw = archive.read(manifest_info)
        manifest = _read_json(manifest_raw, "Bundle manifest")
        signature_data = _read_json(archive.read(by_name["manifest.sig"]), "Manifest signature")
        key_id = signature_data.get("key_id")
        encoded_signature = signature_data.get("signature_ed25519")
        if not isinstance(key_id, str) or key_id not in keys:
            raise BundleError("Bundle was signed by an untrusted release key")
        if not isinstance(encoded_signature, str):
            raise BundleError("Manifest signature is missing")
        try:
            signature = base64.b64decode(encoded_signature, validate=True)
        except (ValueError, base64.binascii.Error) as exc:
            raise BundleError("Manifest signature is not valid base64") from exc

        try:
            from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
            Ed25519PublicKey.from_public_bytes(keys[key_id]).verify(signature, manifest_raw)
        except ImportError as exc:
            raise BundleError("Install cryptography from requirements.txt to verify signatures") from exc
        except Exception as exc:
            raise BundleError("Manifest signature verification failed") from exc

        if manifest.get("contract") != BUNDLE_CONTRACT or manifest.get("version") != 1:
            raise BundleError("Unsupported DAK bundle contract")
        if manifest.get("product") != PRODUCT_NAME:
            raise BundleError("Bundle belongs to a different product")

        release = manifest.get("release")
        codename = manifest.get("device_codename")
        soc = manifest.get("soc")
        install_mode = manifest.get("install_mode")
        if not all(isinstance(value, str) and value.strip() for value in (release, codename, soc)):
            raise BundleError("Manifest must identify release, device codename and SoC")
        if install_mode != "dual_boot":
            raise BundleError("Only explicitly qualified dual_boot bundles are accepted")

        image_entries = manifest.get("partition_images")
        if not isinstance(image_entries, list) or not image_entries:
            raise BundleError("Manifest must include at least one partition image")
        images: list[PartitionImage] = []
        seen_partitions: set[str] = set()
        referenced_paths: set[str] = {"manifest.json", "manifest.sig"}

        for entry in image_entries:
            if not isinstance(entry, dict):
                raise BundleError("Invalid partition image entry")
            partition = entry.get("partition")
            archive_path = _safe_archive_path(entry.get("path"))
            expected_hash = entry.get("sha256")
            expected_size = entry.get("size")
            if partition not in ALLOWED_PARTITIONS:
                raise BundleError(f"Partition is not permitted by the installer: {partition!r}")
            if partition in seen_partitions:
                raise BundleError(f"Duplicate partition image: {partition}")
            if not archive_path.startswith("images/"):
                raise BundleError("Partition images must be stored under images/")
            if archive_path in referenced_paths:
                raise BundleError(f"Duplicate bundle payload path: {archive_path}")
            if not isinstance(expected_hash, str) or len(expected_hash) != 64:
                raise BundleError(f"Invalid SHA-256 for {partition}")
            if any(ch not in "0123456789abcdef" for ch in expected_hash.lower()):
                raise BundleError(f"Invalid SHA-256 for {partition}")
            if not isinstance(expected_size, int) or expected_size <= 0 or expected_size > MAX_IMAGE_BYTES:
                raise BundleError(f"Invalid image size for {partition}")
            payload_info = by_name.get(archive_path)
            if payload_info is None or payload_info.file_size != expected_size:
                raise BundleError(f"Missing or incorrectly sized image: {archive_path}")

            digest = hashlib.sha256()
            with archive.open(payload_info, "r") as image_stream:
                while True:
                    chunk = image_stream.read(1024 * 1024)
                    if not chunk:
                        break
                    digest.update(chunk)
            if digest.hexdigest() != expected_hash.lower():
                raise BundleError(f"SHA-256 mismatch for {partition}")

            seen_partitions.add(partition)
            referenced_paths.add(archive_path)
            images.append(PartitionImage(partition, archive_path, expected_hash.lower(), expected_size))

        unexpected = set(by_name) - referenced_paths
        if unexpected:
            raise BundleError("Bundle contains unreferenced files: " + ", ".join(sorted(unexpected)))

        return BundleInfo(release, codename, soc, install_mode, tuple(images), key_id, manifest)
