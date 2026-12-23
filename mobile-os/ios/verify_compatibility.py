#!/usr/bin/env python3
"""Read-only structural verifier and SoC classifier for DAK ANTHEM iPhone targets."""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

REGISTRY_PATH = Path(__file__).with_name("compatibility.v1.json")
ALLOWED_RESEARCH_STATES = {
    "bootrom-research-only",
    "limited-third-party-reference",
    "tethered-research-only",
    "no-publicly-validated-dak-boot-path",
}


class RegistryError(ValueError):
    """Raised when the compatibility registry violates safety invariants."""


def load_registry(path: Path = REGISTRY_PATH) -> dict[str, Any]:
    try:
        with path.open("r", encoding="utf-8") as source:
            value = json.load(source)
    except (OSError, json.JSONDecodeError) as exc:
        raise RegistryError(f"cannot read compatibility registry: {exc}") from exc
    if not isinstance(value, dict):
        raise RegistryError("registry root must be a JSON object")
    return value


def validate_registry(registry: dict[str, Any]) -> None:
    required_top = {"schema", "version", "reviewed_on", "policy", "evidence", "boot_methods", "profiles", "installer_contract"}
    missing = required_top - registry.keys()
    if missing:
        raise RegistryError(f"missing top-level fields: {', '.join(sorted(missing))}")

    if registry["schema"] != "dak.ios-device-compatibility.v1" or registry["version"] != 1:
        raise RegistryError("unsupported compatibility registry schema")

    policy = registry["policy"]
    must_be_false = (
        "native_dual_boot_enabled",
        "persistent_boot_selector_verified",
        "dak_iphone_image_verified",
        "partition_mutation_enabled",
        "secure_boot_bypass_in_installer",
    )
    if policy.get("unknown_soc") != "deny":
        raise RegistryError("unknown SoC policy must deny")
    for name in must_be_false:
        if policy.get(name) is not False:
            raise RegistryError(f"safety invariant must remain false: {name}")

    methods = registry["boot_methods"]
    profiles = registry["profiles"]
    if not isinstance(methods, list) or not isinstance(profiles, list) or not profiles:
        raise RegistryError("boot_methods and profiles must be non-empty arrays")

    method_ids = [item.get("id") for item in methods if isinstance(item, dict)]
    if len(method_ids) != len(methods) or len(set(method_ids)) != len(method_ids):
        raise RegistryError("boot method IDs must be present and unique")
    method_by_id = {item["id"]: item for item in methods}

    profile_ids: set[str] = set()
    socs: set[str] = set()
    model_names: set[str] = set()

    for profile in profiles:
        if not isinstance(profile, dict):
            raise RegistryError("each profile must be an object")
        profile_id = profile.get("id")
        if not isinstance(profile_id, str) or not profile_id or profile_id in profile_ids:
            raise RegistryError("profile IDs must be present and unique")
        profile_ids.add(profile_id)

        soc_families = profile.get("soc_families")
        models = profile.get("model_families")
        if not isinstance(soc_families, list) or not soc_families:
            raise RegistryError(f"{profile_id}: soc_families must be a non-empty array")
        if not isinstance(models, list) or not models:
            raise RegistryError(f"{profile_id}: model_families must be a non-empty array")

        for soc in soc_families:
            if not isinstance(soc, str) or not soc or soc in socs:
                raise RegistryError(f"duplicate or invalid SoC family: {soc!r}")
            socs.add(soc)
        for model in models:
            if not isinstance(model, str) or not model or model in model_names:
                raise RegistryError(f"duplicate or invalid model family: {model!r}")
            model_names.add(model)

        method_id = profile.get("boot_method")
        if method_id not in method_by_id:
            raise RegistryError(f"{profile_id}: unknown boot method {method_id!r}")
        if profile.get("research_status") not in ALLOWED_RESEARCH_STATES:
            raise RegistryError(f"{profile_id}: unknown research status")

    for method in methods:
        for soc in method.get("soc_scope", []):
            if soc not in socs:
                raise RegistryError(f"boot method {method['id']}: SoC {soc!r} has no profile")
        if method.get("persistent_alternate_os_selection") is not False:
            raise RegistryError(f"boot method {method['id']}: persistent selection must not be claimed")
        if method.get("dak_boot_verified") is not False:
            raise RegistryError(f"boot method {method['id']}: DAK image must remain unverified")

    if registry["installer_contract"].get("probe_mode") != "read-only":
        raise RegistryError("the v1 target probe must remain read-only")
    if registry["installer_contract"].get("prohibited_persisted_fields") != [
        "ECID", "serial_number", "account_identifier"
    ]:
        raise RegistryError("private device identifiers must be excluded from persistent reports")


def classify_soc(registry: dict[str, Any], soc: str) -> dict[str, str | bool]:
    normalized = re.sub(r"\\s+", " ", soc.strip()).upper()
    for profile in registry["profiles"]:
        matches = {str(item).upper() for item in profile["soc_families"]}
        if normalized in matches:
            research = profile["research_status"] != "no-publicly-validated-dak-boot-path"
            return {
                "soc": soc.strip(),
                "profile": profile["id"],
                "research_status": profile["research_status"],
                "boot_method": profile["boot_method"],
                "dual_boot_eligible": False,
                "installer_decision": "research-information-only" if research else "companion-only",
            }
    return {
        "soc": soc.strip(),
        "profile": "unknown",
        "research_status": "unknown-target-denied",
        "boot_method": "none",
        "dual_boot_eligible": False,
        "installer_decision": "unsupported",
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--soc", help="Classify an SoC family, for example A10 or A19 Pro.")
    parser.add_argument("--json", action="store_true", help="Print JSON output.")
    args = parser.parse_args(argv)

    try:
        registry = load_registry()
        validate_registry(registry)
    except RegistryError as exc:
        print(f"registry error: {exc}", file=sys.stderr)
        return 2

    if args.soc:
        result: Any = classify_soc(registry, args.soc)
    else:
        result = {
            "schema": registry["schema"],
            "reviewed_on": registry["reviewed_on"],
            "profiles": [
                {
                    "id": profile["id"],
                    "soc_families": profile["soc_families"],
                    "research_status": profile["research_status"],
                    "dual_boot_eligible": False,
                }
                for profile in registry["profiles"]
            ],
            "default_unknown_target_policy": registry["policy"]["unknown_soc"],
        }

    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print(f"DAK ANTHEM iPhone compatibility / reviewed {registry['reviewed_on']}")
        if args.soc:
            print(json.dumps(result, ensure_ascii=False, indent=2))
        else:
            for item in result["profiles"]:
                soc_label = ", ".join(item["soc_families"])
                print(f"- {soc_label}: {item['research_status']} (dual boot: not qualified)")
            print("Unknown SoC: DENY")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
