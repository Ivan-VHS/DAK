#!/usr/bin/env python3
"""Validate Duck's 19-layer language matrix and source-evidence references."""
from __future__ import annotations

import argparse
import json
import re
import sys
import tempfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / ".architecture" / "duck-polyglot-layer-matrix.v1.json"
EXPECTED = 19
BASELINES = {
    "experimental-stage1", "native-primitives-not-stage1-scheduler",
    "partial-platform-abstractions", "experimental-freestanding-stage1",
    "policy-and-ipc-primitives", "policy-plus-detached-native-prototype",
    "native-partial", "abi-policy-and-entry-primitives",
    "pci-discovery-partial-usb-nvme-pending", "gpu-core-and-recovery-primitives",
    "vfs-policy-and-host-prototype", "partial-stack-and-policy",
    "policy-plus-process-prototype", "host-and-framebuffer-components",
    "host-native-shell-not-kernel-session", "host-tools-and-policy",
    "host-build-and-ci", "host-runtime-and-catalogue-prototypes",
    "userland-policy-and-host-inference-prototypes",
}


def validate(document: Any, root: Path = ROOT) -> list[str]:
    errors: list[str] = []
    if not isinstance(document, dict):
        return ["manifest root must be an object"]
    if document.get("schema") != "ivan-vhs.duck-polyglot-layer-matrix.v1":
        errors.append("unexpected schema")
    if document.get("version") != 1 or document.get("product") != "Duck":
        errors.append("invalid product identity or version")
    maturity = document.get("maturity_contract", {})
    if not isinstance(maturity, dict) or maturity.get("values") != [
        "specified", "implemented", "tested", "integrated", "release-verified"
    ]:
        errors.append("maturity levels must remain ordered and complete")

    layers = document.get("layers")
    if not isinstance(layers, list) or len(layers) != EXPECTED:
        return errors + [f"expected exactly {EXPECTED} layer records"]

    ids: list[str] = []
    for index, layer in enumerate(layers):
        label = f"layers[{index}]"
        if not isinstance(layer, dict):
            errors.append(f"{label} must be an object")
            continue
        layer_id = layer.get("id")
        if not isinstance(layer_id, str) or not layer_id:
            errors.append(f"{label}.id is missing")
        else:
            ids.append(layer_id)
        for field in ("name", "boundary"):
            if not isinstance(layer.get(field), str) or not layer[field].strip():
                errors.append(f"{label}.{field} is missing")
        for field in ("primary_languages", "secondary_languages"):
            values = layer.get(field)
            if not isinstance(values, list) or not values or any(
                not isinstance(value, str) or not value.strip() for value in values
            ):
                errors.append(f"{label}.{field} must be a non-empty string list")
        if layer.get("baseline_status") not in BASELINES:
            errors.append(f"{label}.baseline_status is not recognized")
        paths = layer.get("evidence_paths")
        if not isinstance(paths, list) or not paths:
            errors.append(f"{label}.evidence_paths must not be empty")
            continue
        for relative in paths:
            if not isinstance(relative, str) or not relative:
                errors.append(f"{label} contains an invalid evidence path")
            elif not (root / relative).exists():
                errors.append(f"{label} evidence path does not exist: {relative}")

    if len(ids) != len(set(ids)):
        errors.append("layer IDs must be unique")

    registry = root / "foundation" / "duck_layer_matrix.c"
    if registry.exists():
        text = registry.read_text(encoding="utf-8")
        registry_ids = re.findall(
            r'\{DUCK_LAYER_[A-Z0-9_]+,\s*"([a-z0-9-]+)"', text
        )
        if registry_ids != ids:
            errors.append("C11 registry order/IDs do not match JSON manifest")
    else:
        errors.append("C11 registry source is missing")
    return errors


def self_test(document: dict[str, Any]) -> list[str]:
    failures: list[str] = []
    with tempfile.TemporaryDirectory(prefix="duck-layer-matrix-") as temporary:
        root = Path(temporary)
        for layer in document["layers"]:
            for item in layer["evidence_paths"]:
                path = root / item
                path.parent.mkdir(parents=True, exist_ok=True)
                if not path.exists():
                    path.write_text("fixture\n", encoding="utf-8")
        registry = root / "foundation" / "duck_layer_matrix.c"
        registry.parent.mkdir(parents=True, exist_ok=True)
        registry.write_text("\n".join(
            f'{{DUCK_LAYER_FIXTURE, "{item["id"]}"}}'
            for item in document["layers"]
        ), encoding="utf-8")

        if validate(document, root):
            failures.append("valid fixture rejected")
        duplicate = json.loads(json.dumps(document))
        duplicate["layers"][1]["id"] = duplicate["layers"][0]["id"]
        if not any("unique" in error for error in validate(duplicate, root)):
            failures.append("duplicate IDs were accepted")
        missing = json.loads(json.dumps(document))
        missing["layers"][0]["evidence_paths"] = ["absent/file.c"]
        if not any("does not exist" in error for error in validate(missing, root)):
            failures.append("missing evidence path was accepted")
        short = json.loads(json.dumps(document))
        short["layers"].pop()
        if not any("exactly 19" in error for error in validate(short, root)):
            failures.append("incomplete matrix was accepted")
        reordered = json.loads(json.dumps(document))
        reordered["layers"][0], reordered["layers"][1] = (
            reordered["layers"][1], reordered["layers"][0]
        )
        if not any("registry order/IDs" in error for error in validate(reordered, root)):
            failures.append("registry/manifest order mismatch was accepted")
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true")
    group.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    try:
        document = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"FAIL: cannot read manifest: {error}", file=sys.stderr)
        return 1

    if args.self_test:
        errors = self_test(document)
    else:
        errors = validate(document)
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1
    action = "self-tests passed" if args.self_test else "19 layers and evidence paths validated"
    print(f"duck-polyglot-layer-matrix: {action}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
