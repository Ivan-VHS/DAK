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
        allowed_languages = {
            "Assembly", "C11", "Reaper", "Rust", "C", "C++", "Pytyliki", "Python"
        }
        for field in ("primary_languages", "secondary_languages"):
            values = layer.get(field)
            if not isinstance(values, list) or not values or any(
                not isinstance(value, str) or value not in allowed_languages for value in values
            ):
                errors.append(f"{label}.{field} contains a missing or unsupported language")
        if layer.get("baseline_status") not in BASELINES:
            errors.append(f"{label}.baseline_status is not recognized")
        paths = layer.get("evidence_paths")
        if not isinstance(paths, list) or not paths:
            errors.append(f"{label}.evidence_paths must not be empty")
            continue
        for relative in paths:
            if not isinstance(relative, str) or not relative:
                errors.append(f"{label} contains an invalid evidence path")
            else:
                evidence_path = Path(relative)
                resolved_root = root.resolve()
                resolved_path = (root / evidence_path).resolve()
                if evidence_path.is_absolute() or ".." in evidence_path.parts:
                    errors.append(f"{label} evidence path escapes the repository: {relative}")
                elif not resolved_path.is_relative_to(resolved_root):
                    errors.append(f"{label} evidence path escapes the repository: {relative}")
                elif not resolved_path.exists():
                    errors.append(f"{label} evidence path does not exist: {relative}")

    if len(ids) != len(set(ids)):
        errors.append("layer IDs must be unique")

    schema_definition = document.get("schema_definition")
    schema_file: Path | None = None
    if not isinstance(schema_definition, str) or not schema_definition:
        errors.append("schema_definition is missing")
    else:
        schema_relative = Path(schema_definition)
        schema_root = root.resolve()
        schema_candidate = (root / schema_relative).resolve()
        if schema_relative.is_absolute() or ".." in schema_relative.parts:
            errors.append("JSON schema definition escapes the repository")
        elif not schema_candidate.is_relative_to(schema_root):
            errors.append("JSON schema definition escapes the repository")
        elif not schema_candidate.is_file():
            errors.append(f"JSON schema definition does not exist: {schema_definition}")
        else:
            schema_file = schema_candidate
            try:
                schema_document = json.loads(schema_file.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError):
                errors.append("JSON schema definition is not valid JSON")
            else:
                schema_product = schema_document.get("properties", {}).get("product", {})
                schema_count = schema_document.get("properties", {}).get("layers", {})
                if (
                    schema_document.get("$schema") != "https://json-schema.org/draft/2020-12/schema"
                    or schema_product.get("const") != "Duck"
                    or schema_count.get("minItems") != EXPECTED
                    or schema_count.get("maxItems") != EXPECTED
                ):
                    errors.append("JSON schema definition does not describe the Duck 19-layer contract")

    if ids and len(ids) != EXPECTED:
        errors.append(f"expected {EXPECTED} unique layer IDs")

    registry = root / "foundation" / "duck_layer_matrix.c"
    if registry.exists():
        source = registry.read_text(encoding="utf-8")
        row_pattern = re.compile(
            r'\{DUCK_LAYER_[A-Z0-9_]+,\s*"([^"]+)",\s*"([^"]+)",'
            r'\s*"([^"]+)",\s*"([^"]+)"\}'
        )
        registry_rows = row_pattern.findall(source)
        expected_rows = []
        for layer in layers:
            if not isinstance(layer, dict):
                continue
            primary = layer.get("primary_languages")
            secondary = layer.get("secondary_languages")
            if (
                isinstance(layer.get("id"), str)
                and isinstance(layer.get("name"), str)
                and isinstance(primary, list)
                and isinstance(secondary, list)
                and all(isinstance(value, str) for value in primary + secondary)
            ):
                expected_rows.append((
                    layer["id"],
                    layer["name"],
                    ", ".join(primary),
                    ", ".join(secondary),
                ))
        if registry_rows != expected_rows:
            errors.append(
                "C11 registry order, names or language ownership do not match JSON manifest"
            )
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
        schema_path = root / document["schema_definition"]
        schema_path.parent.mkdir(parents=True, exist_ok=True)
        schema_path.write_text(json.dumps({
            "$schema": "https://json-schema.org/draft/2020-12/schema",
            "properties": {
                "product": {"const": "Duck"},
                "layers": {"minItems": EXPECTED, "maxItems": EXPECTED},
            },
        }), encoding="utf-8")

        registry = root / "foundation" / "duck_layer_matrix.c"
        registry.parent.mkdir(parents=True, exist_ok=True)
        registry.write_text("\n".join(
            '{{DUCK_LAYER_FIXTURE, "{}", "{}", "{}", "{}"}}'.format(
                item["id"],
                item["name"],
                ", ".join(item["primary_languages"]),
                ", ".join(item["secondary_languages"]),
            )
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
        if not any("registry order, names or language ownership" in error
                       for error in validate(reordered, root)):
            failures.append("registry/manifest order mismatch was accepted")

        language_mismatch = json.loads(json.dumps(document))
        language_mismatch["layers"][0]["primary_languages"] = ["C"]
        if not any("language ownership" in error for error in validate(language_mismatch, root)):
            failures.append("language ownership mismatch was accepted")

        missing_schema = json.loads(json.dumps(document))
        missing_schema["schema_definition"] = "schemas/absent.schema.json"
        if not any("JSON schema definition does not exist" in error
                   for error in validate(missing_schema, root)):
            failures.append("missing JSON schema definition was accepted")

        escaping_schema = json.loads(json.dumps(document))
        escaping_schema["schema_definition"] = "../outside.schema.json"
        if not any("JSON schema definition escapes" in error
                   for error in validate(escaping_schema, root)):
            failures.append("schema path traversal was accepted")

        escaping = json.loads(json.dumps(document))
        escaping["layers"][0]["evidence_paths"] = ["../outside.c"]
        if not any("escapes the repository" in error for error in validate(escaping, root)):
            failures.append("repository path traversal was accepted")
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
