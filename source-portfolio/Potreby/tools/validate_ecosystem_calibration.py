#!/usr/bin/env python3
"""Validate Potreby's cross-repository integration and product-boundary manifest."""
from __future__ import annotations

import json
from pathlib import Path
import re
import sys
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "ecosystem-calibration.v1.json"
EXPECTED = {"Reaper", "DAK", "Pytyliki", "OPlague", "VentuSample", "Kaskad", "SAM", "Kungen"}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def load_manifest() -> dict[str, Any]:
    try:
        value = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read calibration manifest: {error}") from error
    require(isinstance(value, dict), "calibration root must be a JSON object")
    return value


def validate(data: dict[str, Any]) -> None:
    require(data.get("schema") == "potreby.ecosystem-calibration.v1", "unsupported calibration schema")
    project = data.get("project", {})
    require(project.get("repository") == "Ivan-VHS/Potreby", "calibration target must be Ivan-VHS/Potreby")
    require(project.get("product_runtime") == "C++20/X11", "active Potreby runtime must remain C++20/X11")
    require(project.get("simulation_rate_hz") == 60, "Potreby simulation rate must remain 60 Hz")
    require(project.get("default_product_count") == 1, "Potreby must retain one default product build")
    require(project.get("current_release_platform") == "linux-x86_64", "release platform must remain Linux x86_64")
    policy = data.get("policy", {})
    require(policy.get("canonical_source_contract_owner") == "Reaper", "Reaper must remain canonical source-contract owner")
    require(policy.get("allow_audio_production_modules") is False, "audio-production modules must remain excluded")
    require(policy.get("include_unverified_media_in_release") is False, "unverified media must remain excluded")
    require(policy.get("online_pvp_claimed") is False, "online PvP must not be claimed without evidence")
    require(policy.get("dak_desktop_certification_claimed") is False, "Linux/X11 must not claim DAK certification")
    repositories = data.get("repositories")
    require(isinstance(repositories, list), "repositories must be an array")
    names = [item.get("name") for item in repositories if isinstance(item, dict)]
    require(set(names) == EXPECTED and len(names) == len(EXPECTED), "all eight peer repositories must appear exactly once")
    for item in repositories:
        name = item["name"]
        require(item.get("repository") == f"Ivan-VHS/{name}", f"{name}: repository identity is inconsistent")
        revision = item.get("source_revision", {})
        digest = revision.get("sha", "")
        fmt = revision.get("object_format")
        length = 64 if fmt == "sha256" else 40 if fmt == "sha1" else 0
        require(length > 0 and len(digest) == length and re.fullmatch(r"[0-9a-f]+", digest) is not None,
                f"{name}: invalid pinned Git object ID")
        require(revision.get("ref") == "refs/heads/main", f"{name}: source ref must be explicit")
        for field in ("reviewed_surfaces", "approved_potreby_use", "excluded_from_potreby"):
            require(isinstance(item.get(field), list) and item[field], f"{name}: {field} is required")
        require(bool(item.get("integration_mode")), f"{name}: integration mode is required")
    reaper = next(item for item in repositories if item["name"] == "Reaper")
    require(reaper.get("integration_mode") == "pinned-reference-contract", "Reaper must remain pinned/reference-tested")
    ventu = next(item for item in repositories if item["name"] == "VentuSample")
    require(ventu.get("integration_mode") == "explicit-domain-exclusion", "VentuSample ownership boundary must remain explicit")


def main() -> int:
    try:
        validate(load_manifest())
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"ecosystem calibration failed: {error}", file=sys.stderr)
        return 1
    print("Potreby ecosystem calibration passed: eight peer repositories, versioned boundaries, one native product target.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
