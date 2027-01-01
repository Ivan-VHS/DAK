#!/usr/bin/env python3
"""Validate the canonical Duck 51-app registry and every maintained catalogue view."""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]
CORE_ALIASES = {
    "settings": "dak.settings",
    "files": "dak.files",
    "calendar": "dak.calendar",
    "clock": "dak.clock",
    "notes": "dak.notes",
    "tasks": "dak.tasks",
    "calculator": "dak.calculator",
    "browser": "dak.browser",
    "news": "dak.news",
    "mail": "dak.mail",
    "contacts": "dak.contacts",
    "gallery": "dak.gallery",
    "media": "dak.media",
    "editor": "dak.editor",
    "system-tools": "dak.system-tools",
    "software-center": "dak.software-center",
    "ka-bon": "kabon",
}


def read_json(relative: str) -> dict[str, Any]:
    try:
        return json.loads((ROOT / relative).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read {relative}: {error}") from error


def canonical_id(value: str) -> str:
    value = value.strip()
    if value.startswith("dak."):
        suffix = value[4:]
        return CORE_ALIASES.get(suffix, suffix if suffix not in CORE_ALIASES else CORE_ALIASES[suffix])
    return CORE_ALIASES.get(value, value)


def source_ids(relative: str, pattern: str, *, normalize: bool = True) -> set[str]:
    content = (ROOT / relative).read_text(encoding="utf-8")
    found = re.findall(pattern, content, flags=re.MULTILINE)
    return {canonical_id(item) if normalize else item for item in found}


def require_equal(label: str, actual: set[str], expected: set[str]) -> None:
    missing = sorted(expected - actual)
    extra = sorted(actual - expected)
    if missing or extra:
        raise ValueError(
            f"{label} differs from canonical inventory; missing={missing}, extra={extra}"
        )


def validate() -> dict[str, Any]:
    catalog = read_json("catalogs/duck-applications.v1.json")
    schema = read_json("schemas/duck-application-catalog.v1.schema.json")
    Draft202012Validator.check_schema(schema)
    Draft202012Validator(schema, format_checker=FormatChecker()).validate(catalog)

    applications = catalog["applications"]
    ids = [item["id"] for item in applications]
    if len(ids) != 51 or len(set(ids)) != 51:
        raise ValueError(f"expected 51 unique application IDs, received {len(ids)}")

    id_set = set(ids)
    alias_names = [item["alias"] for item in catalog["aliases"]]
    if len(alias_names) != len(set(alias_names)):
        raise ValueError("legacy alias IDs are not unique")
    for alias in catalog["aliases"]:
        if alias["target"] not in id_set or alias["alias"] in id_set:
            raise ValueError(f"invalid legacy alias: {alias}")

    # The Reaper runtime is the canonical policy identity registry.
    runtime_content = (ROOT / "applications/runtime.rpr").read_text(encoding="utf-8")
    runtime_ids = {
        canonical_id(value)
        for value in re.findall(r'^\s*\["([^"]+)",', runtime_content, re.MULTILINE)
    }
    require_equal("applications/runtime.rpr", runtime_ids, id_set)

    # Mora, base-suite YAML, and preinstalled JSON are intentionally smaller views.
    mora = read_json("mora/apps.json")
    mora_ids = {canonical_id(item["id"]) for item in mora["built_in_apps"]}
    require_equal("Mora launcher catalogue", mora_ids, set(catalog["views"]["mora"]["ids"]))
    if len(mora_ids) != len(mora["built_in_apps"]):
        raise ValueError("Mora launcher catalogue contains duplicate canonical identities")

    for item in mora["built_in_apps"]:
        surface = item.get("execution_surface")
        if surface not in {"mora-panel", "ecosystem-panel", "launcher-only", "native-workbench"}:
            raise ValueError(f"{item['id']}: missing or unsupported execution_surface")
        if surface == "mora-panel" and not item.get("panel", "").startswith("mora/app.js#"):
            raise ValueError(f"{item['id']}: Mora panel entry must reference mora/app.js")
        if surface == "native-workbench" and (
            item["id"] != "mora-office" or item.get("panel") != "native:office-suite"
        ):
            raise ValueError(f"{item['id']}: native-workbench must resolve through an explicit native service")

    yaml_content = (ROOT / "catalogs/dak-base-applications.v1.yaml").read_text(encoding="utf-8")
    yaml_ids = {
        canonical_id(value.removeprefix("dak."))
        for value in re.findall(r'^\s+- id:\s*([^\s#]+)', yaml_content, re.MULTILINE)
    }
    require_equal("DAK base-suite YAML", yaml_ids, set(catalog["views"]["dak_base"]["ids"]))
    if len(re.findall(r'^\s+- id:\s*([^\s#]+)', yaml_content, re.MULTILINE)) != len(yaml_ids):
        raise ValueError("DAK base-suite YAML contains duplicate canonical IDs")

    preinstalled = read_json("catalogs/preinstalled-applications.v1.json")
    pre_ids_raw = [item["id"] for item in preinstalled["applications"]]
    pre_ids = {canonical_id(value) for value in pre_ids_raw}
    if len(pre_ids_raw) != 22 or len(pre_ids) != 22:
        raise ValueError("preinstalled catalogue must contain exactly 22 unique product IDs")
    require_equal("preinstalled catalogue", pre_ids, set(catalog["views"]["preinstalled"]["ids"]))
    Draft202012Validator.check_schema(read_json("schemas/preinstalled-applications.v1.schema.json"))
    pre_schema = read_json("schemas/preinstalled-applications.v1.schema.json")
    Draft202012Validator(pre_schema, format_checker=FormatChecker()).validate(preinstalled)

    system_catalog = read_json("catalogs/system-applications.v1.json")
    utility_aliases = catalog["system_utility_aliases"]
    system_ids = {item["id"] for item in system_catalog["applications"]}
    alias_ids = {item["alias"] for item in utility_aliases}
    alias_targets = {item["target"] for item in utility_aliases}
    if len(system_ids) != 15 or len(alias_ids) != 15:
        raise ValueError("legacy system utility view must contain exactly 15 aliases")
    require_equal("system utility aliases", system_ids, alias_ids)
    require_equal("system utility targets", alias_targets, set(catalog["views"]["system_utility_targets"]))
    if not alias_targets.issubset(id_set):
        raise ValueError("a system utility alias points outside the canonical registry")

    if len(catalog["workflows"]) != 10:
        raise ValueError("expected ten versioned cross-app workflows")
    workflow_ids: set[str] = set()
    for workflow in catalog["workflows"]:
        if workflow["id"] in workflow_ids:
            raise ValueError(f"duplicate workflow ID: {workflow['id']}")
        workflow_ids.add(workflow["id"])
        if workflow["source"] not in id_set or workflow["target"] not in id_set:
            raise ValueError(f"workflow has an unknown endpoint: {workflow['id']}")
        if workflow["user_consent_required"] is not True:
            raise ValueError(f"workflow does not require user consent: {workflow['id']}")
        if not 1 <= workflow["max_payload_bytes"] <= 65536:
            raise ValueError(f"workflow payload bound is invalid: {workflow['id']}")

    # Reaper has a bounded payload router for every canonical application identity.
    domain_source = (ROOT / "applications/domain_contracts.rpr").read_text(encoding="utf-8")
    missing_routes = sorted(app_id for app_id in id_set if f'when app == "{app_id}"' not in domain_source)
    if missing_routes:
        raise ValueError(f"Reaper payload router misses applications: {missing_routes}")

    # Evidence references are real source files, not free-form claims.
    for app in applications:
        if not app["evidence"]:
            raise ValueError(f"{app['id']}: at least one evidence source is required")
        for relative in app["evidence"]:
            path = (ROOT / relative).resolve()
            if ROOT not in path.parents or not path.is_file():
                raise ValueError(f"{app['id']}: evidence file does not exist or escapes repository: {relative}")
        if app["network_policy"]["no_ambient_network"] is not True:
            raise ValueError(f"{app['id']}: ambient network access must remain disabled")
        if not app["release_blockers"]:
            raise ValueError(f"{app['id']}: release blockers must be explicit until verified")

    return {
        "canonical_applications": len(ids),
        "mora_entries": len(mora_ids),
        "base_suite_entries": len(yaml_ids),
        "preinstalled_products": len(pre_ids),
        "legacy_system_utility_aliases": len(alias_ids),
        "cross_app_workflows": len(workflow_ids),
        "application_payload_routes": len(id_set),
        "release_state_counts": {
            state: sum(1 for app in applications if app["release_state"] == state)
            for state in sorted({app["release_state"] for app in applications})
        },
    }


def main() -> int:
    try:
        report = validate()
    except Exception as error:
        print(f"Duck application catalogue: FAIL: {error}", file=sys.stderr)
        return 1
    print(json.dumps(report, ensure_ascii=False, indent=2))
    print("DUCK_APPLICATION_CATALOG_V1:PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
