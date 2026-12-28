#!/usr/bin/env python3
"""Validate the single DAK System application and its 22-section ownership contract."""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_CORES = {
    "DAK_SYSTEM_CORE_PLATFORM",
    "DAK_SYSTEM_CORE_EXECUTION_TRUST",
    "DAK_SYSTEM_CORE_DEVICE_IO",
}
EXPECTED_COUNT = 22
REQUIRED_FIELDS = {
    "id", "slug", "title", "core_id", "core_slug", "core_name",
    "maturity", "required_capability", "description", "readiness",
    "evidence", "next_gate",
}


def load_json(path: Path):
    with path.open(encoding="utf-8") as stream:
        return json.load(stream)


def main() -> int:
    manifest_path = ROOT / "mora/dak-system-app.v1.json"
    manifest = load_json(manifest_path)
    if manifest.get("schema") != "dak.system-application.v1":
        raise SystemExit("Unexpected DAK System manifest schema")
    app = manifest.get("application", {})
    if app.get("id") != "dak-system" or app.get("single_instance") is not True:
        raise SystemExit("DAK System must be one single-instance application")

    sections = manifest.get("sections")
    if not isinstance(sections, list) or len(sections) != EXPECTED_COUNT:
        raise SystemExit(f"Expected exactly {EXPECTED_COUNT} sections")

    ids = [section.get("id") for section in sections]
    slugs = [section.get("slug") for section in sections]
    if len(set(ids)) != EXPECTED_COUNT or len(set(slugs)) != EXPECTED_COUNT:
        raise SystemExit("Section IDs and slugs must be unique")

    repo_paths = set()
    for section in sections:
        missing = REQUIRED_FIELDS - section.keys()
        if missing:
            raise SystemExit(f"{section.get('id')}: missing fields {sorted(missing)}")
        if section["core_id"] not in EXPECTED_CORES:
            raise SystemExit(f"{section['id']}: unknown or missing kernel core owner")
        if not isinstance(section["evidence"], list) or not section["evidence"]:
            raise SystemExit(f"{section['id']}: evidence list must be non-empty")
        for relative in section["evidence"]:
            candidate = ROOT / relative
            if not candidate.is_file():
                raise SystemExit(f"{section['id']}: evidence path does not exist: {relative}")
            repo_paths.add(relative)

    owners = {core: 0 for core in EXPECTED_CORES}
    for section in sections:
        owners[section["core_id"]] += 1
    if sum(owners.values()) != EXPECTED_COUNT:
        raise SystemExit("Every section must have exactly one owner")

    boundaries = manifest.get("boundaries", {})
    if boundaries.get("audio_dsp_owner") != "VentuSample":
        raise SystemExit("Audio/DSP ownership must remain with VentuSample")
    graphics = next(item for item in sections if item["slug"] == "graphics-media")
    if "VentuSample" not in graphics["readiness"] and "VentuSample" not in graphics["description"]:
        raise SystemExit("Graphics section must preserve the VentuSample audio boundary")

    mora_apps = load_json(ROOT / "mora/apps.json")
    system_apps = [item for item in mora_apps.get("built_in_apps", []) if item.get("category") == "system" and item.get("id") == "dak-system"]
    if len(system_apps) != 1:
        raise SystemExit("Mora must expose exactly one canonical dak-system app entry")
    if any(item.get("id") == "system-tools" for item in mora_apps.get("built_in_apps", [])):
        raise SystemExit("Legacy system-tools entry must be absorbed into dak-system")

    policy = (ROOT / "mora/system_app_policy.rpr").read_text(encoding="utf-8")
    native = (ROOT / "mora/native/main.cpp").read_text(encoding="utf-8")
    browser = (ROOT / "mora/app.js").read_text(encoding="utf-8")
    host_policy = (ROOT / "mora/native/mora_host_policy.rpr").read_text(encoding="utf-8")
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")

    for slug in slugs:
        if f'"{slug}"' not in policy:
            raise SystemExit(f"Reaper policy is missing section {slug}")
    for required in ("buildSystemCenter", "dak-system-modules", "DAK_MORA_SYSTEM_APP_PATH"):
        if required not in native:
            raise SystemExit(f"Native Qt application is missing {required}")
    for required in ("dak-system", "initializeDakSystemPanel", "dak-system-app.v1.json"):
        if required not in browser:
            raise SystemExit(f"Mora browser panel is missing {required}")
    if "system_app_action_decision" not in host_policy:
        raise SystemExit("Native Mora host does not route DAK System section access through Reaper")
    for required in ("mora/dak-system-app.v1.json", "mora/system_app_policy.rpr", "dak-system-app.v1.json"):
        if required not in cmake:
            raise SystemExit(f"Native install graph is missing {required}")

    print(
        f"Validated one DAK System app, {EXPECTED_COUNT} sections, "
        f"{len(repo_paths)} evidence paths and {len(owners)} kernel-core owners."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
