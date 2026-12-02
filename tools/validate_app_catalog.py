#!/usr/bin/env python3
"""Validate the DuckOS application catalog and its versioned transfer contract."""
from __future__ import annotations

import json
from pathlib import Path

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]


def read_json(path: str) -> dict:
    with (ROOT / path).open(encoding="utf-8") as stream:
        return json.load(stream)


def main() -> int:
    catalog = read_json("catalogs/preinstalled-applications.v1.json")
    catalog_schema = read_json("schemas/preinstalled-applications.v1.schema.json")
    transfer_schema = read_json("schemas/unify.transfer.v1.schema.json")

    Draft202012Validator.check_schema(catalog_schema)
    Draft202012Validator.check_schema(transfer_schema)
    Draft202012Validator(
        catalog_schema, format_checker=FormatChecker()
    ).validate(catalog)

    expected = {
        "cockos", "kavun", "ka-bon", "gloverty", "po", "illidia", "unify",
        "sestem", "setupup", "orriganize", "abriganza", "olaab", "concrete-thump",
        "seu-beu", "love-il", "poi", "poi-2", "po-2", "gamecharager", "exedotexe",
        "foundry",
    }
    actual = {app["id"] for app in catalog["applications"]}
    if actual != expected or len(actual) != 21:
        raise SystemExit(f"Unexpected app catalog IDs: {sorted(actual)}")

    native_shell = catalog["native_shell"]
    if native_shell["maturity_status"] != "implemented":
        raise SystemExit("Mora native user-space shell must be marked implemented")
    if native_shell["runtime"] != "pyside6":
        raise SystemExit("Mora must use the native PySide6 runtime")

    if native_shell.get("path") != "duckos/mora/qt_ui.py":
        raise SystemExit("Mora desktop path must target the PySide6 Qt Widgets shell")

    toolkit_path = ROOT / "duckos" / "mora" / "data" / "gui-toolkits.json"
    toolkits = json.loads(toolkit_path.read_text(encoding="utf-8"))
    entries = toolkits.get("entries", [])
    if len(entries) != 66 or sorted(item.get("number") for item in entries) != list(range(1, 67)):
        raise SystemExit("Mora toolkit registry must contain exactly 66 uniquely numbered entries")
    if toolkits.get("primary_runtime") != "PySide6" or toolkits.get("html_runtime") or toolkits.get("webview"):
        raise SystemExit("Mora toolkit policy must keep PySide6 primary and browser runtimes disabled")

    for app in catalog["applications"]:
        if app["id"] == "foundry":
            if app["maturity_status"] != "partial":
                raise SystemExit("foundry: native user-space maturity must remain partial")
            if app["prototype_status"] != "partial":
                raise SystemExit("foundry: Mora browser panel maturity must remain partial")
            evidence = set(app["prototype_evidence"])
            if not {"duckos/foundry.py", "duckos/foundry_ui.py", "duckos/cli.py", "mora/index.html"} <= evidence:
                raise SystemExit("foundry: missing native implementation or Mora launcher evidence")
            if not any("physical actuators" in item for item in app["boundaries"]):
                raise SystemExit("foundry: physical equipment boundary must be explicit")
            continue
        if app["maturity_status"] != "specified":
            raise SystemExit(
                f"{app['id']}: native application maturity must remain specified"
            )
        if "prototype_status" in app or "prototype_evidence" in app:
            raise SystemExit(
                f"{app['id']}: retired browser-prototype metadata must be removed"
            )

    if len(catalog["workflows"]) != 9:
        raise SystemExit("Expected four core and five extended app workflows")

    for workflow in catalog["workflows"]:
        if workflow["source"] not in actual or workflow["target"] not in actual:
            raise SystemExit(f"Unknown application in workflow {workflow['id']}")
        if not workflow["user_consent_required"]:
            raise SystemExit(f"Workflow {workflow['id']} must require consent")

    transfer = next(
        (item for item in catalog["interfaces"]
         if item["id"] == "unify.transfer.v1"),
        None,
    )
    if not transfer:
        raise SystemExit("unify.transfer.v1 is missing from the app catalog")
    if transfer["max_package_bytes"] != 20 * 1024 * 1024:
        raise SystemExit("Unexpected Unify package size limit")
    if transfer["max_clip_bytes"] != 12 * 1024 * 1024:
        raise SystemExit("Unexpected Unify clip size limit")

    print(
        f"Validated {len(actual)} applications, "
        f"{len(catalog['workflows'])} workflows and "
        f"{len(catalog['interfaces'])} interfaces."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
