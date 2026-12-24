#!/usr/bin/env python3
"""Duck / Duck Anthem cross-platform bundle downloader and safety validator.

This tool downloads and verifies release artifacts. It never flashes devices,
changes bootloader state, writes device partitions, or extracts archives.
Python 3.10+; standard library only.
"""
from __future__ import annotations

import argparse
import hashlib
import hmac
import json
import os
import platform as py_platform
import re
import shutil
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any, Iterable

TOOL_VERSION = "0.1.0"
CHUNK_SIZE = 1024 * 1024
MAX_MANIFEST_BYTES = 4 * 1024 * 1024
MAX_ARTIFACT_BYTES = 32 * 1024 * 1024 * 1024
NETWORK_TIMEOUT_SECONDS = 30
DOWNLOAD_ATTEMPTS = 3
PRODUCTS = {"Duck", "Duck_Anthem"}
MODES = {"probe_only", "dry_run", "staged_dev"}
SHA256_RE = re.compile(r"^[0-9a-f]{64}$")

EXIT_CODES = {
    "E_OK": 0,
    "E_NO_DEVICE": 10,
    "E_UNLISTED_TARGET": 11,
    "E_LOCKED_CHAIN": 12,
    "E_ANTI_ROLLBACK": 13,
    "E_MANIFEST_INVALID": 20,
    "E_HASH_MISMATCH": 21,
    "E_PART_OVERLAP": 22,
    "E_POWER_LOW": 30,
    "E_THERMAL_HOLD": 31,
    "E_SLOT_AMBIGUOUS": 32,
    "E_STAGE_ABORTED": 40,
    "E_NETWORK": 50,
    "E_SOURCE_INVALID": 51,
    "E_SIZE_MISMATCH": 52,
}

ERROR_RECOVERY = {
    "E_OK": "Store the audit report; continue only under the caller's policy.",
    "E_NO_DEVICE": "No device probing backend is enabled in this build; connect a supported target only after a profile-specific backend exists.",
    "E_UNLISTED_TARGET": "Stop. Add a reviewed hardware profile and validate its recovery path before enabling any device operation.",
    "E_LOCKED_CHAIN": "Stop. Do not bypass the boot chain. Use probe_only or dry_run, or follow the OEM recovery procedure.",
    "E_ANTI_ROLLBACK": "Stop. Obtain a bundle whose rollback index satisfies the device security floor.",
    "E_MANIFEST_INVALID": "Reject the bundle. Correct its schema, paths, duplicate entries, or metadata before retrying.",
    "E_HASH_MISMATCH": "Quarantine and remove the incomplete artifact; obtain a fresh manifest and payload from the trusted release source.",
    "E_PART_OVERLAP": "Reject the layout. Review partition boundaries against the exact device descriptor.",
    "E_POWER_LOW": "Stop. Stabilize power and re-run device-specific preflight checks.",
    "E_THERMAL_HOLD": "Stop. Allow the device to cool, then re-run preflight checks.",
    "E_SLOT_AMBIGUOUS": "Do not switch slots automatically. Preserve state and request manual recovery inspection.",
    "E_STAGE_ABORTED": "Stop and preserve the audit trace. No device storage was modified by this tool.",
    "E_NETWORK": "Check the HTTPS source and network, then retry within the configured retry bound.",
    "E_SOURCE_INVALID": "Use an HTTPS URL without embedded credentials and a valid redirect chain.",
    "E_SIZE_MISMATCH": "Remove the partial file and fetch the complete artifact again.",
}


class LoaderError(Exception):
    def __init__(self, code: str, message: str):
        super().__init__(message)
        self.code = code
        self.message = message


def utc_now() -> str:
    return datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


def duplicate_key_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise LoaderError("E_MANIFEST_INVALID", f"Duplicate JSON key: {key}")
        result[key] = value
    return result


def read_json(path: Path) -> dict[str, Any]:
    try:
        raw = path.read_bytes()
        if len(raw) > MAX_MANIFEST_BYTES:
            raise LoaderError("E_MANIFEST_INVALID", f"JSON file exceeds {MAX_MANIFEST_BYTES} bytes")
        data = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=duplicate_key_object)
    except LoaderError:
        raise
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise LoaderError("E_MANIFEST_INVALID", f"Cannot read JSON {path.name}: {exc}") from exc
    if not isinstance(data, dict):
        raise LoaderError("E_MANIFEST_INVALID", "Top-level JSON value must be an object")
    return data


def validate_https_url(value: Any, field: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise LoaderError("E_MANIFEST_INVALID", f"{field} must be a non-empty URL")
    parsed = urllib.parse.urlsplit(value.strip())
    if parsed.scheme.lower() != "https" or not parsed.hostname or parsed.username or parsed.password:
        raise LoaderError("E_SOURCE_INVALID", f"{field} must be HTTPS and must not embed credentials")
    return value.strip()


def safe_relative_path(raw: Any, field: str = "file") -> PurePosixPath:
    if not isinstance(raw, str) or not raw.strip():
        raise LoaderError("E_MANIFEST_INVALID", f"{field} must be a non-empty relative path")
    # Manifests use POSIX separators independent of the host operating system.
    if "\\" in raw or "\x00" in raw:
        raise LoaderError("E_MANIFEST_INVALID", f"Unsafe path in {field}")
    p = PurePosixPath(raw)
    if p.is_absolute() or any(part in ("", ".", "..") for part in p.parts) or re.match(r"^[A-Za-z]:", raw):
        raise LoaderError("E_MANIFEST_INVALID", f"Path traversal or absolute path is forbidden in {field}")
    return p


def contained_path(root: Path, rel: PurePosixPath) -> Path:
    root_resolved = root.resolve()
    candidate = root_resolved.joinpath(*rel.parts)
    resolved = candidate.resolve(strict=False)
    try:
        resolved.relative_to(root_resolved)
    except ValueError as exc:
        raise LoaderError("E_MANIFEST_INVALID", f"Path escapes bundle root: {rel}") from exc
    return resolved


def validate_manifest(manifest: dict[str, Any], expected_product: str | None = None) -> list[dict[str, Any]]:
    required = ("schema_version", "product", "bundle_version", "images", "provenance")
    for key in required:
        if key not in manifest:
            raise LoaderError("E_MANIFEST_INVALID", f"Missing manifest field: {key}")
    if manifest["schema_version"] != 1:
        raise LoaderError("E_MANIFEST_INVALID", "Unsupported schema_version; expected 1")
    product = manifest["product"]
    if product not in PRODUCTS:
        raise LoaderError("E_MANIFEST_INVALID", "product must be Duck or Duck_Anthem")
    if expected_product and product != expected_product:
        raise LoaderError("E_MANIFEST_INVALID", f"Manifest product {product} does not match requested {expected_product}")
    version = manifest["bundle_version"]
    if not isinstance(version, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.+_-]{0,63}", version):
        raise LoaderError("E_MANIFEST_INVALID", "bundle_version has an invalid format")
    images = manifest["images"]
    if not isinstance(images, list) or not images:
        raise LoaderError("E_MANIFEST_INVALID", "images must be a non-empty array")
    provenance = manifest["provenance"]
    if not isinstance(provenance, dict):
        raise LoaderError("E_MANIFEST_INVALID", "provenance must be an object")
    for key in ("build_origin", "tool_version", "security_class"):
        if not isinstance(provenance.get(key), str) or not provenance[key].strip():
            raise LoaderError("E_MANIFEST_INVALID", f"provenance.{key} is required")
    if provenance["security_class"] not in {"UNSIGNED_DEV_ONLY", "SIGNATURE_REQUIRED"}:
        raise LoaderError("E_MANIFEST_INVALID", "Unknown provenance.security_class")
    sbom = provenance.get("sbom")
    if not isinstance(sbom, dict) or sbom.get("format") != "Duck-SBOM-v1":
        raise LoaderError("E_MANIFEST_INVALID", "provenance.sbom must be a Duck-SBOM-v1 object")
    for sbom_field in ("generated_utc", "artifacts"):
        if sbom_field not in sbom:
            raise LoaderError("E_MANIFEST_INVALID", f"provenance.sbom.{sbom_field} is required")
    if not isinstance(sbom["artifacts"], list):
        raise LoaderError("E_MANIFEST_INVALID", "provenance.sbom.artifacts must be an array")
    try:
        datetime.fromisoformat(str(sbom["generated_utc"]).replace("Z", "+00:00"))
    except ValueError as exc:
        raise LoaderError("E_MANIFEST_INVALID", "provenance.sbom.generated_utc must be an ISO-8601 timestamp") from exc

    seen_names: set[str] = set()
    seen_files: set[str] = set()
    normalized: list[dict[str, Any]] = []
    for index, image in enumerate(images):
        if not isinstance(image, dict):
            raise LoaderError("E_MANIFEST_INVALID", f"images[{index}] must be an object")
        for key in ("name", "file", "platform", "arch", "download_url", "size_bytes", "sha256", "target_id", "partition", "slot_policy", "required_for_dry_run"):
            if key not in image:
                raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].{key} is required")
        name = image["name"]
        if not isinstance(name, str) or not name.strip() or name in seen_names:
            raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].name is empty or duplicated")
        seen_names.add(name)
        rel = safe_relative_path(image["file"], f"images[{index}].file")
        rel_text = rel.as_posix()
        if rel_text in seen_files:
            raise LoaderError("E_MANIFEST_INVALID", f"Duplicate image file path: {rel_text}")
        seen_files.add(rel_text)
        size = image["size_bytes"]
        if isinstance(size, bool) or not isinstance(size, int) or size <= 0 or size > MAX_ARTIFACT_BYTES:
            raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].size_bytes must be 1..{MAX_ARTIFACT_BYTES}")
        digest = image["sha256"]
        if not isinstance(digest, str) or not SHA256_RE.fullmatch(digest):
            raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].sha256 must be 64 lowercase hex characters")
        for key in ("platform", "arch", "target_id", "partition", "slot_policy"):
            if not isinstance(image[key], str) or not image[key].strip():
                raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].{key} must be a non-empty string")
        if not isinstance(image["required_for_dry_run"], bool):
            raise LoaderError("E_MANIFEST_INVALID", f"images[{index}].required_for_dry_run must be boolean")
        image_copy = dict(image)
        image_copy["file"] = rel_text
        image_copy["download_url"] = validate_https_url(image["download_url"], f"images[{index}].download_url")
        normalized.append(image_copy)

    verify_sbom(provenance, normalized)
    return normalized


def verify_sbom(provenance: dict[str, Any], images: list[dict[str, Any]]) -> None:
    """Verify the embedded Duck-SBOM-v1 provenance index covers every asset."""
    sbom = provenance["sbom"]
    sbom_records = sbom["artifacts"]
    if len(sbom_records) != len(images):
        raise LoaderError("E_MANIFEST_INVALID", "SBOM artifact count must exactly match manifest images")
    sbom_names: set[str] = set()
    for record in sbom_records:
        if not isinstance(record, dict):
            raise LoaderError("E_MANIFEST_INVALID", "Each SBOM artifact record must be an object")
        for field in ("name", "build_origin", "tool_version", "license_classification"):
            if not isinstance(record.get(field), str) or not record[field].strip():
                raise LoaderError("E_MANIFEST_INVALID", f"SBOM artifact record requires {field}")
        if record["name"] in sbom_names:
            raise LoaderError("E_MANIFEST_INVALID", f"Duplicate SBOM artifact record: {record['name']}")
        sbom_names.add(record["name"])
        if record["build_origin"] != provenance["build_origin"] or record["tool_version"] != provenance["tool_version"]:
            raise LoaderError("E_MANIFEST_INVALID", f"SBOM provenance mismatch for {record['name']}")
        if provenance["security_class"] == "UNSIGNED_DEV_ONLY" and record["license_classification"] != "UNSIGNED_DEV_ONLY":
            raise LoaderError("E_MANIFEST_INVALID", f"SBOM license/security classification mismatch for {record['name']}")
    image_names = {image["name"] for image in images}
    if sbom_names != image_names:
        raise LoaderError("E_MANIFEST_INVALID", "SBOM must declare every manifest image exactly once")


class HTTPSOnlyRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        validate_https_url(newurl, "redirect URL")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


OPENER = urllib.request.build_opener(HTTPSOnlyRedirect())


def fetch_manifest(url: str) -> dict[str, Any]:
    url = validate_https_url(url, "manifest URL")
    req = urllib.request.Request(url, headers={"User-Agent": f"Duck-Loader/{TOOL_VERSION}", "Accept": "application/json"})
    try:
        with OPENER.open(req, timeout=NETWORK_TIMEOUT_SECONDS) as response:
            validate_https_url(response.geturl(), "manifest final URL")
            raw = response.read(MAX_MANIFEST_BYTES + 1)
    except LoaderError:
        raise
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise LoaderError("E_NETWORK", f"Manifest download failed: {exc}") from exc
    if len(raw) > MAX_MANIFEST_BYTES:
        raise LoaderError("E_MANIFEST_INVALID", "Remote manifest exceeds size limit")
    try:
        data = json.loads(raw.decode("utf-8-sig"), object_pairs_hook=duplicate_key_object)
    except LoaderError:
        raise
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise LoaderError("E_MANIFEST_INVALID", f"Remote manifest is not valid UTF-8 JSON: {exc}") from exc
    if not isinstance(data, dict):
        raise LoaderError("E_MANIFEST_INVALID", "Remote manifest must be a JSON object")
    return data


def detect_host() -> tuple[str, str]:
    sys_name = sys.platform.lower()
    if os.environ.get("TERMUX_VERSION"):
        os_name = "android"
    elif sys_name.startswith("win"):
        os_name = "windows"
    elif sys_name == "darwin":
        os_name = "macos"
    elif sys_name.startswith("linux"):
        os_name = "linux"
    elif sys_name.startswith("ios"):
        os_name = "ios"
    else:
        os_name = sys_name
    machine = py_platform.machine().lower()
    aliases = {
        "amd64": "x86_64", "x64": "x86_64", "x86_64": "x86_64",
        "aarch64": "arm64", "arm64": "arm64", "armv8l": "arm64",
        "armv7l": "armv7", "armv6l": "armv6", "i386": "x86", "i686": "x86",
    }
    return os_name, aliases.get(machine, machine)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as handle:
            while True:
                block = handle.read(CHUNK_SIZE)
                if not block:
                    break
                digest.update(block)
    except OSError as exc:
        raise LoaderError("E_NETWORK", f"Cannot read artifact {path.name}: {exc}") from exc
    return digest.hexdigest()


def verify_files(manifest: dict[str, Any], root: Path, expected_product: str | None = None) -> list[str]:
    images = validate_manifest(manifest, expected_product)
    verified: list[str] = []
    for image in images:
        path = contained_path(root, PurePosixPath(image["file"]))
        if not path.is_file():
            raise LoaderError("E_SIZE_MISMATCH", f"Missing artifact: {image['file']}")
        actual_size = path.stat().st_size
        if actual_size != image["size_bytes"]:
            raise LoaderError("E_SIZE_MISMATCH", f"Size mismatch for {image['name']}: expected {image['size_bytes']}, got {actual_size}")
        actual_hash = sha256_file(path)
        if not hmac.compare_digest(actual_hash, image["sha256"]):
            raise LoaderError("E_HASH_MISMATCH", f"SHA-256 mismatch for {image['name']}")
        verified.append(image["name"])
    return verified


def matching_images(images: list[dict[str, Any]], host: tuple[str, str]) -> list[dict[str, Any]]:
    os_name, arch = host
    matches = [img for img in images if img["platform"] in (os_name, "any") and img["arch"] in (arch, "any")]
    if not matches:
        raise LoaderError("E_UNLISTED_TARGET", f"No package matches host platform={os_name}, arch={arch}")
    return matches


def stream_download(image: dict[str, Any], root: Path) -> Path:
    rel = PurePosixPath(image["file"])
    target = contained_path(root, rel)
    target.parent.mkdir(parents=True, exist_ok=True)
    # Re-resolve after mkdir to catch symlink manipulation in an existing destination tree.
    target = contained_path(root, rel)
    if target.exists():
        if target.is_file() and target.stat().st_size == image["size_bytes"] and hmac.compare_digest(sha256_file(target), image["sha256"]):
            return target
        target.unlink(missing_ok=True)
    url = validate_https_url(image["download_url"], "download URL")
    last_error: Exception | None = None
    for attempt in range(DOWNLOAD_ATTEMPTS):
        temp_name: str | None = None
        try:
            request = urllib.request.Request(url, headers={"User-Agent": f"Duck-Loader/{TOOL_VERSION}", "Accept": "application/octet-stream"})
            with OPENER.open(request, timeout=NETWORK_TIMEOUT_SECONDS) as response:
                validate_https_url(response.geturl(), "artifact final URL")
                fd, temp_name = tempfile.mkstemp(prefix=".duck-download-", dir=str(target.parent))
                digest = hashlib.sha256()
                total = 0
                with os.fdopen(fd, "wb") as output:
                    while True:
                        block = response.read(CHUNK_SIZE)
                        if not block:
                            break
                        total += len(block)
                        if total > image["size_bytes"] or total > MAX_ARTIFACT_BYTES:
                            raise LoaderError("E_SIZE_MISMATCH", f"Artifact exceeds declared size: {image['name']}")
                        digest.update(block)
                        output.write(block)
                    output.flush()
                    os.fsync(output.fileno())
            if total != image["size_bytes"]:
                raise LoaderError("E_SIZE_MISMATCH", f"Truncated artifact {image['name']}: expected {image['size_bytes']}, received {total}")
            if not hmac.compare_digest(digest.hexdigest(), image["sha256"]):
                raise LoaderError("E_HASH_MISMATCH", f"SHA-256 mismatch for downloaded artifact {image['name']}")
            os.replace(temp_name, target)
            return target
        except LoaderError:
            if temp_name and os.path.exists(temp_name):
                os.unlink(temp_name)
            raise
        except (urllib.error.URLError, TimeoutError, OSError) as exc:
            last_error = exc
            if temp_name and os.path.exists(temp_name):
                os.unlink(temp_name)
            if attempt + 1 < DOWNLOAD_ATTEMPTS:
                time.sleep(min(2 ** attempt, 4))
    raise LoaderError("E_NETWORK", f"Artifact download failed after {DOWNLOAD_ATTEMPTS} bounded attempts: {last_error}")


def canonical_audit_digest(report: dict[str, Any]) -> str:
    safe_report = {key: value for key, value in report.items() if key != "audit_sha256"}
    payload = json.dumps(safe_report, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
    return hashlib.sha256(payload).hexdigest()


def write_report(report: dict[str, Any], path: Path) -> None:
    report["audit_sha256"] = canonical_audit_digest(report)
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_suffix(path.suffix + ".tmp")
    temp.write_text(json.dumps(report, indent=2, sort_keys=True, ensure_ascii=False) + "\n", encoding="utf-8")
    os.replace(temp, path)


def base_report(product: str | None, target_id: str | None, mode: str) -> dict[str, Any]:
    return {
        "tool": "Duck Universal Loader",
        "tool_version": TOOL_VERSION,
        "status": "REJECTED",
        "product": product,
        "target_id": target_id,
        "mode": mode,
        "host": {"platform": detect_host()[0], "arch": detect_host()[1]},
        "verified_artifacts": [],
        "guard_trace": [],
        "error_code": "E_STAGE_ABORTED",
        "recovery_action": ERROR_RECOVERY["E_STAGE_ABORTED"],
        "timestamp_utc": utc_now(),
        "device_mutations": 0,
    }


def load_matrix(path: Path) -> list[dict[str, Any]]:
    matrix = read_json(path)
    if matrix.get("schema_version") != 1 or not isinstance(matrix.get("profiles"), list):
        raise LoaderError("E_MANIFEST_INVALID", "Target matrix must contain schema_version=1 and profiles[]")
    profiles = matrix["profiles"]
    ids: set[str] = set()
    for profile in profiles:
        if not isinstance(profile, dict):
            raise LoaderError("E_MANIFEST_INVALID", "Every target profile must be an object")
        required = ("target_id", "family", "soc", "board_revisions", "launch_modes_allowed", "partitions", "min_battery_pct", "anti_rollback_policy", "recovery_entry", "device_install_enabled")
        for field in required:
            if field not in profile:
                raise LoaderError("E_MANIFEST_INVALID", f"Target profile missing {field}")
        target_id = profile["target_id"]
        if not isinstance(target_id, str) or not target_id or target_id in ids:
            raise LoaderError("E_MANIFEST_INVALID", "target_id is empty or duplicated")
        ids.add(target_id)
        if profile["family"] not in {"android_aosp", "linux_mobile", "ios_diag_sim", "custom_dev"}:
            raise LoaderError("E_MANIFEST_INVALID", f"Unsupported family in profile {target_id}")
        if not isinstance(profile["launch_modes_allowed"], list) or any(mode not in MODES for mode in profile["launch_modes_allowed"]):
            raise LoaderError("E_MANIFEST_INVALID", f"Invalid launch_modes_allowed in profile {target_id}")
        if not isinstance(profile["board_revisions"], list) or not isinstance(profile["partitions"], list):
            raise LoaderError("E_MANIFEST_INVALID", f"board_revisions and partitions must be arrays in {target_id}")
        battery = profile["min_battery_pct"]
        if isinstance(battery, bool) or not isinstance(battery, int) or not 0 <= battery <= 100:
            raise LoaderError("E_MANIFEST_INVALID", f"min_battery_pct must be 0..100 in {target_id}")
        if not isinstance(profile["device_install_enabled"], bool):
            raise LoaderError("E_MANIFEST_INVALID", f"device_install_enabled must be boolean in {target_id}")
    return profiles


def run_plan(manifest: dict[str, Any], root: Path, matrix_path: Path, target_id: str, mode: str) -> dict[str, Any]:
    report = base_report(manifest.get("product"), target_id, mode)
    try:
        images = validate_manifest(manifest)
        report["guard_trace"].append({"stage": "manifest", "result": "PASS", "images": len(images)})
        provenance = manifest["provenance"]
        if provenance["security_class"] == "SIGNATURE_REQUIRED":
            raise LoaderError("E_LOCKED_CHAIN", "This build has no configured release-signature trust policy; refusing SIGNATURE_REQUIRED bundle")
        report["guard_trace"].append({"stage": "provenance_policy", "result": "PASS", "security_class": provenance["security_class"]})
        verified = verify_files(manifest, root)
        report["verified_artifacts"] = verified
        report["guard_trace"].append({"stage": "sha256_and_size", "result": "PASS", "verified": len(verified)})
        profiles = load_matrix(matrix_path)
        profile = next((item for item in profiles if item["target_id"] == target_id), None)
        if profile is None:
            raise LoaderError("E_UNLISTED_TARGET", f"Target profile is not allowlisted: {target_id}")
        expected_targets = {image["target_id"] for image in images}
        if target_id not in expected_targets and "any" not in expected_targets:
            raise LoaderError("E_UNLISTED_TARGET", f"Bundle does not declare compatibility with target {target_id}")
        report["guard_trace"].append({"stage": "target_allowlist", "result": "PASS", "family": profile["family"]})
        if mode not in profile["launch_modes_allowed"]:
            raise LoaderError("E_LOCKED_CHAIN", f"Mode {mode} is not allowed for target {target_id}")
        report["guard_trace"].append({"stage": "mode_policy", "result": "PASS", "mode": mode})
        if mode == "staged_dev":
            if not profile["device_install_enabled"]:
                raise LoaderError("E_LOCKED_CHAIN", "Device installation is disabled for this target profile")
            raise LoaderError("E_LOCKED_CHAIN", "No device-write backend exists in this release; staged_dev is intentionally disabled")
        if mode == "probe_only":
            report["guard_trace"].append({"stage": "device_probe", "result": "SKIPPED", "reason": "No hardware transport backend configured"})
        elif mode == "dry_run":
            stage_order = ["host_profile", "manifest", "provenance_policy", "artifact_size", "sha256", "target_allowlist", "mode_policy", "audit_finalize"]
            report["guard_trace"].append({"stage": "dry_run_order", "result": "PASS", "ordered_stages": stage_order, "mutations": 0})
        report["status"] = "VERIFIED"
        report["error_code"] = "E_OK"
        report["recovery_action"] = ERROR_RECOVERY["E_OK"]
    except LoaderError as exc:
        report["status"] = "REJECTED"
        report["error_code"] = exc.code
        report["recovery_action"] = ERROR_RECOVERY.get(exc.code, "Stop and preserve the report.")
        report["guard_trace"].append({"stage": "abort", "result": "FAIL", "error_code": exc.code, "message": exc.message})
        report["message"] = exc.message
    return report


def do_download(args: argparse.Namespace) -> int:
    report = base_report(args.product, None, "download_verify")
    report_path: Path | None = None
    try:
        manifest = fetch_manifest(args.manifest_url)
        images = validate_manifest(manifest, args.product)
        provenance = manifest["provenance"]
        if provenance["security_class"] == "SIGNATURE_REQUIRED":
            raise LoaderError("E_LOCKED_CHAIN", "Release signature verification is not configured; refusing this bundle")
        if provenance["security_class"] == "UNSIGNED_DEV_ONLY" and not args.allow_unsigned_dev:
            raise LoaderError("E_LOCKED_CHAIN", "Bundle is UNSIGNED_DEV_ONLY; repeat with --allow-unsigned-dev only for development/test use")
        host = detect_host()
        chosen = matching_images(images, host)
        base = Path(args.output).expanduser().resolve() / manifest["product"] / manifest["bundle_version"]
        base.mkdir(parents=True, exist_ok=True)
        downloaded: list[str] = []
        for image in chosen:
            stream_download(image, base)
            downloaded.append(image["name"])
        local_manifest_data = dict(manifest)
        local_manifest_data["images"] = chosen
        local_manifest_data["provenance"] = dict(manifest["provenance"])
        local_manifest_data["provenance"]["sbom"] = dict(manifest["provenance"]["sbom"])
        selected_names = {item["name"] for item in chosen}
        local_manifest_data["provenance"]["sbom"]["artifacts"] = [
            item for item in manifest["provenance"]["sbom"]["artifacts"] if item["name"] in selected_names
        ]
        local_manifest = base / "launch_bundle.json"
        local_manifest.write_text(json.dumps(local_manifest_data, indent=2, sort_keys=True, ensure_ascii=False) + "\n", encoding="utf-8")
        verified = verify_files(local_manifest_data, base)
        report.update({
            "status": "VERIFIED",
            "product": manifest["product"],
            "target_id": "download-only",
            "verified_artifacts": verified,
            "guard_trace": [
                {"stage": "https_manifest_fetch", "result": "PASS"},
                {"stage": "host_match", "result": "PASS", "platform": host[0], "arch": host[1], "selected": len(chosen)},
                {"stage": "bounded_download", "result": "PASS", "downloaded": downloaded},
                {"stage": "size_and_sha256", "result": "PASS"},
            ],
            "error_code": "E_OK",
            "recovery_action": ERROR_RECOVERY["E_OK"],
            "bundle_version": manifest["bundle_version"],
            "manifest_file": "launch_bundle.json",
        })
        report_path = base / "launch_report.json"
        write_report(report, report_path)
        print(f"Verified {manifest['product']} {manifest['bundle_version']} -> {base}")
        print(f"Audit: {report_path}")
        return EXIT_CODES["E_OK"]
    except LoaderError as exc:
        report["error_code"] = exc.code
        report["message"] = exc.message
        report["recovery_action"] = ERROR_RECOVERY.get(exc.code, "Stop and preserve the report.")
        report["guard_trace"].append({"stage": "abort", "result": "FAIL", "error_code": exc.code})
        if args.output:
            try:
                root = Path(args.output).expanduser().resolve() / "_failed"
                root.mkdir(parents=True, exist_ok=True)
                report_path = root / f"{args.product.lower()}-download-report.json"
                write_report(report, report_path)
            except OSError:
                pass
        print(f"{exc.code}: {exc.message}", file=sys.stderr)
        if report_path:
            print(f"Audit: {report_path}", file=sys.stderr)
        return EXIT_CODES[exc.code]


def do_verify(args: argparse.Namespace) -> int:
    try:
        manifest_path = Path(args.manifest).expanduser().resolve()
        manifest = read_json(manifest_path)
        if manifest.get("provenance", {}).get("security_class") == "UNSIGNED_DEV_ONLY" and not args.allow_unsigned_dev:
            raise LoaderError("E_LOCKED_CHAIN", "Bundle is UNSIGNED_DEV_ONLY; pass --allow-unsigned-dev for local development validation")
        if manifest.get("provenance", {}).get("security_class") == "SIGNATURE_REQUIRED":
            raise LoaderError("E_LOCKED_CHAIN", "No release-signature trust policy is configured")
        verified = verify_files(manifest, Path(args.root).expanduser().resolve(), args.product)
        print(json.dumps({"status": "VERIFIED", "verified_artifacts": verified, "error_code": "E_OK"}, indent=2))
        return 0
    except LoaderError as exc:
        print(f"{exc.code}: {exc.message}", file=sys.stderr)
        return EXIT_CODES[exc.code]


def do_plan(args: argparse.Namespace) -> int:
    try:
        manifest = read_json(Path(args.manifest).expanduser().resolve())
    except LoaderError as exc:
        print(f"{exc.code}: {exc.message}", file=sys.stderr)
        return EXIT_CODES[exc.code]
    report = run_plan(manifest, Path(args.root).expanduser().resolve(), Path(args.matrix).expanduser().resolve(), args.target_id, args.mode)
    report_path = Path(args.report).expanduser().resolve()
    write_report(report, report_path)
    print(json.dumps(report, indent=2, ensure_ascii=False))
    print(f"Audit: {report_path}")
    return EXIT_CODES.get(report["error_code"], EXIT_CODES["E_STAGE_ABORTED"])


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="duck-loader", description="Cross-platform Duck / Duck Anthem downloader and bundle verifier")
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("info", help="Show non-identifying host platform and architecture")

    download = sub.add_parser("download", help="Download and verify one product bundle over HTTPS")
    download.add_argument("--product", required=True, choices=sorted(PRODUCTS))
    download.add_argument("--manifest-url", required=True)
    download.add_argument("--output", default="./duck-downloads")
    download.add_argument("--allow-unsigned-dev", action="store_true", help="Allow only UNSIGNED_DEV_ONLY development bundles")

    verify = sub.add_parser("verify", help="Offline size and SHA-256 verification")
    verify.add_argument("--manifest", required=True)
    verify.add_argument("--root", required=True)
    verify.add_argument("--product", choices=sorted(PRODUCTS))
    verify.add_argument("--allow-unsigned-dev", action="store_true")

    plan = sub.add_parser("plan", help="Run allowlist and zero-mutation dry-run planning")
    plan.add_argument("--manifest", required=True)
    plan.add_argument("--root", required=True)
    plan.add_argument("--matrix", required=True)
    plan.add_argument("--target-id", required=True)
    plan.add_argument("--mode", required=True, choices=sorted(MODES))
    plan.add_argument("--report", default="launch_report.json")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.command == "info":
        host = detect_host()
        print(json.dumps({"platform": host[0], "arch": host[1], "python": py_platform.python_version(), "tool_version": TOOL_VERSION}, indent=2))
        return 0
    if args.command == "download":
        return do_download(args)
    if args.command == "verify":
        return do_verify(args)
    if args.command == "plan":
        return do_plan(args)
    parser.error("Unknown command")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())