#!/usr/bin/env python3
"""Validate the DAK application catalog and its versioned transfer contract."""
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
        "jora", "beelzebub-av", "seamvault",
    }
    actual = {app["id"] for app in catalog["applications"]}
    if actual != expected or len(actual) != 23:
        raise SystemExit(f"Unexpected app catalog IDs: {sorted(actual)}")

    native_shell = catalog["native_shell"]
    if native_shell["maturity_status"] != "implemented":
        raise SystemExit("Mora native user-space shell must be marked implemented")
    if native_shell["runtime"] != "tkinter":
        raise SystemExit("Mora host shell must match its implemented Tk runtime")

    if native_shell.get("path") != "tools/compat/duckos/desktop/native_ui.py":
        raise SystemExit("Mora native shell path must point to the maintained host adapter")
    native_shell_path = ROOT / native_shell["path"]
    if not native_shell_path.is_file():
        raise SystemExit("Mora native shell source file is missing")
    native_shell_source = native_shell_path.read_text(encoding="utf-8")
    if "import tkinter" not in native_shell_source or "class DesktopWindow" not in native_shell_source:
        raise SystemExit("Mora host shell must expose its Tk desktop window")
    if "not the DAK compositor" not in native_shell["scope"]:
        raise SystemExit("Mora host shell scope must not claim compositor ownership")

    partial_apps = {"jora", "beelzebub-av", "seamvault"}
    for app in catalog["applications"]:
        expected_maturity = "partial" if app["id"] in partial_apps else "specified"
        if app["maturity_status"] != expected_maturity:
            raise SystemExit(
                f"{app['id']}: native app maturity must remain specified"
            )
        if app.get("prototype_status") != "partial":
            raise SystemExit(
                f"{app['id']}: the browser prototype must remain explicitly marked partial"
            )

    seamvault = next(app for app in catalog["applications"] if app["id"] == "seamvault")
    if not {"create_and_seal_pacts", "record_evidence_backed_pact_results",
            "maintain_deterministic_causal_ledger"}.issubset(seamvault["capabilities"]):
        raise SystemExit("Seamvault application capabilities are incomplete")
    if not any("SHA-256" in boundary and "author" in boundary
               for boundary in seamvault["boundaries"]):
        raise SystemExit("Seamvault capsule integrity/authorship boundary is missing")

    if len(catalog["workflows"]) != 10:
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
