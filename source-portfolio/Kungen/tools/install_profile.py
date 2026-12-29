#!/usr/bin/env python3
"""Named Kungen installation profiles built on the existing IVHS package engine.

This is a thin profile resolver, not a second package manager. It reuses the
repository's canonical catalog, dependency checks, installer, and verification.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANAGER_DIR = ROOT / ".ivhs-package-manager"
PROFILE_FILE = MANAGER_DIR / "profiles.v1.json"
if str(MANAGER_DIR) not in sys.path:
    sys.path.insert(0, str(MANAGER_DIR))

try:
    from installer import InstallerError, install, load_catalog, package_map, resolve_selection
except ImportError as error:
    raise RuntimeError(f"cannot load the canonical IVHS package installer: {error}") from error


class ProfileError(ValueError):
    """Invalid named installation profile."""


def load_profiles() -> dict[str, dict[str, Any]]:
    try:
        data = json.loads(PROFILE_FILE.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ProfileError(f"cannot read profile catalog: {error}") from error
    if not isinstance(data, dict) or data.get("schema_version") != 1:
        raise ProfileError("unsupported installation profile schema")
    if data.get("repository") != "Ivan-VHS/Kungen" or not isinstance(data.get("profiles"), list):
        raise ProfileError("profile catalog belongs to a different repository")
    profiles: dict[str, dict[str, Any]] = {}
    for item in data["profiles"]:
        if not isinstance(item, dict) or set(item) != {"id", "name", "description", "packages"}:
            raise ProfileError("malformed profile record")
        profile_id = item["id"]
        packages = item["packages"]
        if (not isinstance(profile_id, str) or not profile_id
                or not isinstance(packages, list) or not packages
                or any(not isinstance(value, str) or not value for value in packages)):
            raise ProfileError("profile id and package list must be non-empty")
        if profile_id in profiles or len(set(packages)) != len(packages):
            raise ProfileError("duplicate profile id or package")
        profiles[profile_id] = item
    return profiles


def plan_profile(profile_id: str) -> dict[str, Any]:
    profiles = load_profiles()
    if profile_id not in profiles:
        raise ProfileError(f"unknown profile: {profile_id}")
    catalog = load_catalog()
    ordered = resolve_selection(profiles[profile_id]["packages"], package_map(catalog))
    return {"profile": profile_id, "name": profiles[profile_id]["name"],
            "install_order": ordered, "builds_or_copies_only": True,
            "applications_launched": False}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("list", "plan", "install"))
    parser.add_argument("profile", nargs="?")
    parser.add_argument("--target", type=Path, default=Path.home() / "Applications")
    args = parser.parse_args(argv)
    try:
        profiles = load_profiles()
        if args.action == "list":
            for item in profiles.values():
                print(f"{item['id']:18} {item['name']} — {item['description']}")
            return 0
        if not args.profile:
            parser.error("plan and install require a profile id")
        plan = plan_profile(args.profile)
        if args.action == "plan":
            print(json.dumps(plan, ensure_ascii=False, indent=2))
            return 0
        catalog = load_catalog()
        install(plan["install_order"], args.target, catalog)
        print(f"Installed profile {args.profile} to {args.target}")
        print("Installed applications were not launched.")
        return 0
    except (ProfileError, InstallerError, OSError) as error:
        print(f"kungen-profile-installer: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
