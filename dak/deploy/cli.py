"""Profile-aware DAK / DAK Anthem release downloader and verifier.

v1 downloads and verifies release bundles only. It never writes media,
installs an operating system, changes partitions, flashes firmware, extracts
archives or executes downloaded files.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import platform
import re
import shutil
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent
PROFILE_FILE = ROOT / "profiles.v1.json"
TRUST_FILE = ROOT / "trusted-keys.v1.json"
API_ROOT = "https://api.github.com/repos/Ivan-VHS/DAK/releases"
MANIFEST_NAME = "DAK-DEPLOY-MANIFEST.v1.json"
SIGNATURE_NAME = "DAK-DEPLOY-MANIFEST.v1.sig"
MAX_JSON = 1024 * 1024
MAX_SIGNATURE = 4096
MAX_IMAGE = 2 * 1024 * 1024 * 1024
TIMEOUT = 30
_SHA256 = re.compile(r"^[0-9a-f]{64}$")
_COMMIT = re.compile(r"^[0-9a-f]{40}$")
_SAFE_NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,180}$")
_SAFE_VERSION = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,63}$")
_PRODUCTS = {"dak", "dak-anthem"}


class DeployError(ValueError):
    """A release, trust or target contract was violated."""


def read_json(path: Path, limit: int = MAX_JSON) -> Any:
    try:
        raw = path.read_bytes()
        if len(raw) > limit:
            raise DeployError(f"{path.name} exceeds {limit} bytes")
        return json.loads(raw.decode("utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise DeployError(f"cannot read valid JSON from {path}: {error}") from error


def load_profiles(path: Path = PROFILE_FILE) -> dict[str, dict[str, Any]]:
    data = read_json(path)
    if not isinstance(data, dict) or data.get("schema") != "dak.deploy.target-catalog.v1" or data.get("version") != 1 or data.get("publisher") != "Ivan-VHS":
        raise DeployError("target catalog schema, version or publisher is invalid")
    targets = data.get("targets")
    if not isinstance(targets, list) or not targets:
        raise DeployError("target catalog is empty or malformed")
    found: dict[str, dict[str, Any]] = {}
    statuses = {"experimental", "adapter-pending", "verified", "blocked"}
    for item in targets:
        if not isinstance(item, dict):
            raise DeployError("target record must be an object")
        target_id = item.get("id")
        if not isinstance(target_id, str) or not re.fullmatch(r"[a-z0-9_-]{2,64}", target_id) or target_id in found:
            raise DeployError("target ID is invalid or duplicated")
        if item.get("status") not in statuses or not isinstance(item.get("reason"), str):
            raise DeployError(f"target {target_id} has invalid status or reason")
        if not isinstance(item.get("architecture"), str) or not isinstance(item.get("boot_protocol"), str):
            raise DeployError(f"target {target_id} is missing architecture or boot protocol")
        actions = item.get("actions")
        if not isinstance(actions, list) or "inspect" not in actions or any(a not in {"inspect", "fetch", "verify"} for a in actions):
            raise DeployError(f"target {target_id} has an unsupported action")
        found[target_id] = item
    return found


def detect_host() -> dict[str, str]:
    raw_os = platform.system().lower()
    host_os = "windows" if raw_os.startswith("win") else "macos" if raw_os == "darwin" else raw_os or "unknown"
    raw_arch = platform.machine().lower().replace("-", "_")
    arch = {"amd64": "x86_64", "x64": "x86_64", "arm64": "aarch64", "i386": "x86", "i686": "x86"}.get(raw_arch, raw_arch or "unknown")
    return {"os": host_os, "architecture": arch, "target": f"{host_os}-{arch}"}


def make_plan(product: str, target_id: str, profiles: dict[str, dict[str, Any]]) -> dict[str, Any]:
    if product not in _PRODUCTS:
        raise DeployError(f"unknown product: {product}")
    target = profiles.get(target_id)
    if target is None:
        raise DeployError(f"unknown target profile: {target_id}")
    status = target["status"]
    plan_status = {"blocked": "blocked", "verified": "download-verify-only",
                   "experimental": "experimental-download-only", "adapter-pending": "adapter-pending"}[status]
    return {
        "schema": "dak.deploy.plan.v1", "product_id": product, "repository": "Ivan-VHS/DAK",
        "target_id": target_id, "architecture": target["architecture"], "boot_protocol": target["boot_protocol"],
        "target_status": status, "status": plan_status, "allowed_actions": list(target["actions"]),
        "write_media_allowed": False, "install_allowed": False, "firmware_flash_allowed": False,
        "reason": target["reason"],
    }


def validate_manifest(value: Any, product: str, target_id: str, release_tag: str,
                      profiles: dict[str, dict[str, Any]]) -> dict[str, Any]:
    required = {"schema", "publisher", "key_id", "product_id", "version", "source_commit", "target", "artifact"}
    if not isinstance(value, dict) or set(value) != required or value.get("schema") != "dak.deploy.manifest.v1":
        raise DeployError("unsupported or malformed deploy manifest")
    if product not in _PRODUCTS or value["product_id"] != product or value["publisher"] != "Ivan-VHS":
        raise DeployError("manifest publisher or product does not match")
    version = value["version"]
    if not isinstance(version, str) or not _SAFE_VERSION.fullmatch(version) or version != release_tag:
        raise DeployError("manifest version and release tag do not match safely")
    if not isinstance(value["key_id"], str) or not re.fullmatch(r"[a-z0-9][a-z0-9._-]{2,63}", value["key_id"]):
        raise DeployError("manifest key identifier is invalid")
    if not isinstance(value["source_commit"], str) or not _COMMIT.fullmatch(value["source_commit"]):
        raise DeployError("manifest source_commit must be a full commit SHA")
    profile = profiles.get(target_id)
    if profile is None or profile["status"] == "blocked":
        raise DeployError("target is not eligible for artifact retrieval")
    target = value["target"]
    expected_target = {"id": target_id, "architecture": profile["architecture"], "boot_protocol": profile["boot_protocol"]}
    if target != expected_target:
        raise DeployError("manifest target does not match the registered hardware profile")
    artifact = value["artifact"]
    if not isinstance(artifact, dict) or set(artifact) != {"name", "format", "sha256", "size_bytes"}:
        raise DeployError("manifest artifact fields are invalid")
    name = artifact["name"]
    if not isinstance(name, str) or not _SAFE_NAME.fullmatch(name) or ".." in name:
        raise DeployError("artifact name is unsafe")
    if artifact["format"] not in {"iso", "img", "zip", "tar.gz", "tar.xz"}:
        raise DeployError("artifact format is unsupported")
    if not isinstance(artifact["sha256"], str) or not _SHA256.fullmatch(artifact["sha256"]):
        raise DeployError("artifact SHA-256 is invalid")
    size = artifact["size_bytes"]
    if isinstance(size, bool) or not isinstance(size, int) or not 1 <= size <= MAX_IMAGE:
        raise DeployError("artifact size is outside the configured limit")
    return value


def _request(url: str, limit: int, api: bool = False) -> bytes:
    headers = {"User-Agent": "DAK-Boot-Deploy/0.1",
               "Accept": "application/vnd.github+json" if api else "application/octet-stream",
               "X-GitHub-Api-Version": "2022-11-28"}
    try:
        with urllib.request.urlopen(urllib.request.Request(url, headers=headers), timeout=TIMEOUT) as response:
            final = urllib.parse.urlparse(response.geturl())
            if final.scheme != "https" or final.hostname not in {"api.github.com", "github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com"}:
                raise DeployError("HTTP redirect left the GitHub allowlist")
            payload = response.read(limit + 1)
    except (urllib.error.URLError, TimeoutError, OSError) as error:
        raise DeployError(f"HTTPS request failed: {error}") from error
    if len(payload) > limit:
        raise DeployError("remote object exceeds its size limit")
    return payload


def _asset(release: dict[str, Any], name: str) -> dict[str, Any]:
    assets = release.get("assets")
    matches = [item for item in assets if isinstance(item, dict) and item.get("name") == name] if isinstance(assets, list) else []
    if len(matches) != 1:
        raise DeployError(f"release must contain exactly one {name}")
    return matches[0]


def _asset_url(asset: dict[str, Any]) -> str:
    url = asset.get("browser_download_url")
    parsed = urllib.parse.urlparse(url) if isinstance(url, str) else None
    if parsed is None or parsed.scheme != "https" or parsed.hostname != "github.com":
        raise DeployError("release asset URL is not an allowlisted GitHub URL")
    return url


def _check_api_digest(asset: dict[str, Any], actual: str) -> None:
    api_digest = asset.get("digest")
    if api_digest is not None and (not isinstance(api_digest, str) or api_digest != "sha256:" + actual):
        raise DeployError("GitHub asset digest does not match downloaded bytes")


def _trusted_key(key_id: str, trust_path: Path) -> bytes:
    trust = read_json(trust_path)
    if not isinstance(trust, dict) or trust.get("schema") != "dak.deploy.trusted-keys.v1" or trust.get("version") != 1 or not isinstance(trust.get("keys"), list):
        raise DeployError("trusted key ring is malformed")
    for item in trust["keys"]:
        if not isinstance(item, dict) or set(item) != {"key_id", "algorithm", "public_key_b64"}:
            raise DeployError("trusted key entry is malformed")
        if item["key_id"] == key_id:
            if item["algorithm"] != "ed25519":
                raise DeployError("release signing key must use Ed25519")
            try:
                key = base64.b64decode(item["public_key_b64"], validate=True)
            except (ValueError, TypeError) as error:
                raise DeployError("trusted public key is not valid base64") from error
            if len(key) != 32:
                raise DeployError("Ed25519 public key must be 32 bytes")
            return key
    raise DeployError(f"no trusted release key configured for key_id={key_id!r}")


def _verify_signature(manifest: bytes, signature_text: bytes, public_key: bytes) -> None:
    try:
        signature = base64.b64decode(signature_text.decode("ascii").strip(), validate=True)
    except (UnicodeDecodeError, ValueError) as error:
        raise DeployError("detached signature must be base64 Ed25519 data") from error
    if len(signature) != 64:
        raise DeployError("Ed25519 signature must be 64 bytes")
    try:
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
    except ImportError as error:
        raise DeployError("install 'cryptography' to verify the Ed25519 release signature") from error
    try:
        Ed25519PublicKey.from_public_bytes(public_key).verify(signature, manifest)
    except Exception as error:
        raise DeployError("release manifest signature verification failed") from error


def _download_asset(asset: dict[str, Any], destination: Path, expected_size: int, expected_sha: str) -> None:
    request = urllib.request.Request(_asset_url(asset), headers={
        "User-Agent": "DAK-Boot-Deploy/0.1", "Accept": "application/octet-stream"})
    digest = hashlib.sha256()
    size = 0
    try:
        with urllib.request.urlopen(request, timeout=TIMEOUT) as response:
            final = urllib.parse.urlparse(response.geturl())
            if final.scheme != "https" or final.hostname not in {"github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com"}:
                raise DeployError("artifact redirect left the GitHub allowlist")
            with destination.open("xb") as stream:
                while True:
                    chunk = response.read(1024 * 1024)
                    if not chunk:
                        break
                    size += len(chunk)
                    if size > MAX_IMAGE or size > expected_size:
                        raise DeployError("artifact exceeds its signed size limit")
                    digest.update(chunk)
                    stream.write(chunk)
    except (urllib.error.URLError, TimeoutError, OSError):
        destination.unlink(missing_ok=True)
        raise
    if size != expected_size or digest.hexdigest() != expected_sha:
        destination.unlink(missing_ok=True)
        raise DeployError("artifact size or SHA-256 does not match the signed manifest")
    _check_api_digest(asset, digest.hexdigest())


def fetch_release(product: str, target_id: str, output: Path, tag: str | None, trust_path: Path) -> Path:
    profiles = load_profiles()
    plan = make_plan(product, target_id, profiles)
    if "fetch" not in plan["allowed_actions"]:
        raise DeployError(f"target is inspection-only: {plan['reason']}")
    endpoint = API_ROOT + ("/tags/" + urllib.parse.quote(tag, safe="") if tag else "/latest")
    release = json.loads(_request(endpoint, MAX_JSON, api=True).decode("utf-8"))
    if not isinstance(release, dict) or release.get("draft") is True:
        raise DeployError("GitHub did not return a published release")
    release_tag = release.get("tag_name")
    if not isinstance(release_tag, str) or not _SAFE_VERSION.fullmatch(release_tag) or (tag and tag != release_tag):
        raise DeployError("release tag is invalid or does not match the requested tag")
    manifest_asset = _asset(release, MANIFEST_NAME)
    signature_asset = _asset(release, SIGNATURE_NAME)
    manifest_bytes = _request(_asset_url(manifest_asset), MAX_JSON)
    signature_bytes = _request(_asset_url(signature_asset), MAX_SIGNATURE)
    _check_api_digest(manifest_asset, hashlib.sha256(manifest_bytes).hexdigest())
    _check_api_digest(signature_asset, hashlib.sha256(signature_bytes).hexdigest())
    manifest = json.loads(manifest_bytes.decode("utf-8"))
    if not isinstance(manifest, dict) or not isinstance(manifest.get("key_id"), str):
        raise DeployError("manifest does not declare a signing key")
    _verify_signature(manifest_bytes, signature_bytes, _trusted_key(manifest["key_id"], trust_path))
    validate_manifest(manifest, product, target_id, release_tag, profiles)
    artifact = manifest["artifact"]
    image_asset = _asset(release, artifact["name"])
    if isinstance(image_asset.get("size"), int) and image_asset["size"] != artifact["size_bytes"]:
        raise DeployError("GitHub release asset size differs from the signed manifest")

    target_dir = output.expanduser().resolve() / product / target_id
    target_dir.mkdir(parents=True, exist_ok=True)
    final_dir = target_dir / release_tag
    if final_dir.exists():
        raise DeployError(f"refusing to overwrite existing bundle: {final_dir}")
    staging = Path(tempfile.mkdtemp(prefix=".dak-deploy-", dir=target_dir))
    try:
        (staging / MANIFEST_NAME).write_bytes(manifest_bytes)
        (staging / SIGNATURE_NAME).write_bytes(signature_bytes)
        _download_asset(image_asset, staging / artifact["name"], artifact["size_bytes"], artifact["sha256"])
        receipt = {
            "schema": "dak.deploy.receipt.v1", "publisher": "Ivan-VHS", "product_id": product,
            "target_id": target_id, "release_tag": release_tag, "source_commit": manifest["source_commit"],
            "manifest_signature": "ed25519-verified", "artifact_sha256": artifact["sha256"],
            "artifact_bytes": artifact["size_bytes"], "operation": "download-and-verify-only",
            "booted_or_installed": False,
        }
        (staging / "DAK-DEPLOY-RECEIPT.v1.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        os.replace(staging, final_dir)
    except Exception:
        shutil.rmtree(staging, ignore_errors=True)
        raise
    return final_dir


def verify_file(path: Path, expected: str) -> dict[str, Any]:
    if not _SHA256.fullmatch(expected):
        raise DeployError("expected SHA-256 must be 64 lowercase hexadecimal characters")
    digest = hashlib.sha256()
    size = 0
    try:
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                size += len(chunk)
                if size > MAX_IMAGE:
                    raise DeployError("local image exceeds the size limit")
                digest.update(chunk)
    except OSError as error:
        raise DeployError(f"cannot read image: {error}") from error
    actual = digest.hexdigest()
    return {"path": str(path), "size_bytes": size, "sha256": actual, "matches": actual == expected}


def _emit(value: Any, as_json: bool) -> None:
    print(json.dumps(value, ensure_ascii=False, indent=2) if as_json else value if isinstance(value, str) else "\n".join(f"{k}: {v}" for k, v in value.items()))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dak-deploy", description="Verified DAK and DAK Anthem image retrieval.")
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("host", "profiles", "selftest"):
        sub = commands.add_parser(name)
        if name != "selftest":
            sub.add_argument("--json", action="store_true")
    plan = commands.add_parser("plan")
    plan.add_argument("--product", choices=sorted(_PRODUCTS), required=True)
    plan.add_argument("--target", required=True)
    plan.add_argument("--json", action="store_true")
    fetch = commands.add_parser("fetch")
    fetch.add_argument("--product", choices=sorted(_PRODUCTS), required=True)
    fetch.add_argument("--target", required=True)
    fetch.add_argument("--tag")
    fetch.add_argument("--output", type=Path, default=Path("dist/dak-deploy"))
    fetch.add_argument("--trust-file", type=Path, default=TRUST_FILE)
    verify = commands.add_parser("verify")
    verify.add_argument("image", type=Path)
    verify.add_argument("--sha256", required=True)
    verify.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.command == "host":
            _emit(detect_host(), args.json)
        elif args.command == "profiles":
            profiles = load_profiles()
            _emit(list(profiles.values()) if args.json else "\n".join(f"{k}: {v['status']} — {v['reason']}" for k, v in profiles.items()), args.json)
        elif args.command == "plan":
            _emit(make_plan(args.product, args.target, load_profiles()), args.json)
        elif args.command == "fetch":
            destination = fetch_release(args.product, args.target, args.output, args.tag, args.trust_file)
            print(f"Downloaded and verified; not installed or booted: {destination}")
        elif args.command == "verify":
            result = verify_file(args.image, args.sha256)
            _emit(result, args.json)
            return 0 if result["matches"] else 3
        elif args.command == "selftest":
            profiles = load_profiles()
            trust = read_json(TRUST_FILE)
            if not isinstance(trust, dict) or trust.get("schema") != "dak.deploy.trusted-keys.v1" or trust.get("version") != 1 or not isinstance(trust.get("keys"), list):
                raise DeployError("trusted key ring is invalid")
            print(f"OK: {len(profiles)} target profiles; {len(trust['keys'])} trusted release keys configured")
        return 0
    except DeployError as error:
        print(f"dak-deploy: {error}", file=sys.stderr)
        return 2
    except (urllib.error.URLError, TimeoutError, OSError, json.JSONDecodeError) as error:
        print(f"dak-deploy: request or data error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
