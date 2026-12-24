#!/usr/bin/env python3
"""Validate the DAK phone registry's version and anti-guessing invariants."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "mobile-os/device-profiles/registry.v1.json"
SCHEMA_PATH = ROOT / "schemas/dak-phone-profile.v1.schema.json"


def main() -> int:
    registry = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))

    if registry.get("schema") != "dak.phone-profile-registry.v1":
        raise SystemExit("unsupported phone registry schema")
    if schema.get("$id") != "https://github.com/Ivan-VHS/DAK/blob/main/schemas/dak-phone-profile.v1.schema.json":
        raise SystemExit("phone profile schema identity mismatch")

    policy = registry.get("policy", {})
    required_policy = {
        "neverGuessHardwareIdentity": True,
        "readOnlyDetectionByDefault": True,
        "firmwareInstallRequiresQualifiedProfile": True,
        "preserveCompanionFallback": True,
    }
    for key, expected in required_policy.items():
        if policy.get(key) is not expected:
            raise SystemExit(f"unsafe phone policy value: {key}")

    levels = policy.get("supportLevels")
    if levels != ["P0", "P1", "P2", "P3"]:
        raise SystemExit("phone support levels must be P0 through P3")

    app_gradle = (ROOT / "mobile-dak/android/app/build.gradle.kts").read_text(encoding="utf-8")
    expected_abis = ("armeabi-v7a", "arm64-v8a", "x86", "x86_64")
    abi_match = re.search(r'abiFilters\s*\\+=\s*listOf\\(([^)]*)\\)', app_gradle)
    if abi_match is None:
        raise SystemExit("Android ABI filter declaration missing")
    declared_abis = set(re.findall(r'"([^"]+)"', abi_match.group(1)))
    missing_abis = sorted(set(expected_abis) - declared_abis)
    if missing_abis:
        raise SystemExit(f"Android companion ABI coverage missing: {', '.join(missing_abis)}")
    if not re.search(r"minSdk\s*=\s*26", app_gradle):
        raise SystemExit("Android companion API baseline changed; update the compatibility contract")

    profiles = registry.get("profiles")
    if not isinstance(profiles, list):
        raise SystemExit("profiles must be an array")

    profile_ids: set[str] = set()
    device_keys: set[tuple[str, str, str, str, str]] = set()
    for profile in profiles:
        if not isinstance(profile, dict):
            raise SystemExit("profile entry must be an object")
        profile_id = profile.get("profileId")
        if not isinstance(profile_id, str) or not re.fullmatch(r"[a-z0-9][a-z0-9._-]{2,95}", profile_id):
            raise SystemExit("invalid profileId")
        if profile_id in profile_ids:
            raise SystemExit(f"duplicate profileId: {profile_id}")
        profile_ids.add(profile_id)

        identity = profile.get("identity", {})
        hardware = profile.get("hardware", {})
        key_values = (
            identity.get("manufacturer"),
            identity.get("model"),
            identity.get("codename"),
            hardware.get("socModel"),
            hardware.get("boardRevision"),
        )
        if any(not isinstance(value, str) or not value.strip() for value in key_values[:4]):
            raise SystemExit(f"{profile_id}: exact manufacturer/model/codename/SoC required")
        device_key = tuple(value.strip().lower() if isinstance(value, str) else "" for value in key_values)
        if device_key in device_keys:
            raise SystemExit(f"duplicate hardware profile: {profile_id}")
        device_keys.add(device_key)

        level = profile.get("supportLevel")
        if level not in levels:
            raise SystemExit(f"{profile_id}: unknown support tier")
        if level in ("P1", "P2", "P3"):
            platform = profile.get("platform", {})
            boot = profile.get("boot", {})
            if platform.get("family") != "android":
                raise SystemExit(f"{profile_id}: firmware tiers are Android-only")
            if boot.get("unlockable") is not True or not boot.get("recoveryPath"):
                raise SystemExit(f"{profile_id}: firmware profile needs a verified unlock and recovery path")

        evidence = {
            item.get("kind"): item.get("result")
            for item in profile.get("validation", {}).get("evidence", [])
            if isinstance(item, dict)
        }
        if level == "P1":
            launch_api = profile.get("platform", {}).get("androidLaunchApi")
            if not isinstance(launch_api, int) or launch_api < 28:
                raise SystemExit(f"{profile_id}: P1 GSI requires launch API 28 or newer")
            if profile.get("platform", {}).get("trebleCompliant") is not True:
                raise SystemExit(f"{profile_id}: P1 GSI requires verified Treble compliance")
            for kind in ("boot", "recovery", "cts", "vts"):
                if evidence.get(kind) != "pass":
                    raise SystemExit(f"{profile_id}: P1 requires passing {kind} evidence")

        if level in ("P2", "P3"):
            required = ("display", "touch", "wifi", "bluetooth", "cellular", "camera", "audio", "power")
            drivers = profile.get("drivers", {})
            accepted_statuses = ("verified",) if level == "P3" else ("working", "verified")
            for name in required:
                feature = drivers.get(name, {})
                if feature.get("status") not in accepted_statuses or not feature.get("evidence"):
                    raise SystemExit(f"{profile_id}: {level} requires tested {name} evidence")

        if level == "P3":
            for kind in ("boot", "recovery", "security", "ota"):
                if evidence.get(kind) != "pass":
                    raise SystemExit(f"{profile_id}: P3 requires passing {kind} evidence")

    print(f"Phone registry valid: {len(profiles)} qualified device profiles.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
