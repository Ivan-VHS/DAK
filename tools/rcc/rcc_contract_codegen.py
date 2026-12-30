#!/usr/bin/env python3
"""Generate a descriptor-only C11 RCC module from a verified capability manifest.

This deterministic generator never invents device behavior. It emits a module
that reports the exact operation list supplied by a trusted inventory source
and refuses all request types other than health and capability inspection.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import pathlib
import re
import sys
import tempfile


class CodegenError(RuntimeError):
    pass


MODULE_SCHEMA = "duck.rcc.capability-module.v1"
MODULE_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{2,95}$")
IDENTIFIER = re.compile(r"^[a-z][a-z0-9]*(?:[._-][a-z0-9]+)+$")
OPERATION = re.compile(r"^[a-z][a-z0-9]*(?:[._-][a-z0-9]+)+$")


def _unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise CodegenError("duplicate-json-key")
        result[key] = value
    return result


def load_manifest(path: pathlib.Path) -> dict[str, object]:
    if path.is_symlink() or not path.is_file():
        raise CodegenError("manifest-must-be-regular-file")
    if path.stat().st_size > 65536:
        raise CodegenError("manifest-size-limit")
    try:
        with path.open("r", encoding="utf-8") as stream:
            data = json.load(stream, object_pairs_hook=_unique_object)
    except (json.JSONDecodeError, UnicodeError) as exc:
        raise CodegenError("manifest-json-invalid") from exc
    if not isinstance(data, dict):
        raise CodegenError("manifest-must-be-object")
    return data


def validate_manifest(data: dict[str, object]) -> dict[str, object]:
    expected = {
        "schema", "module_id", "feature_id", "device_id",
        "device_generation", "abi_version", "target_layer", "operations",
    }
    if set(data) != expected:
        raise CodegenError("manifest-fields-invalid")
    if data.get("schema") != MODULE_SCHEMA:
        raise CodegenError("manifest-schema-unsupported")

    module_id = data.get("module_id")
    feature_id = data.get("feature_id")
    device_id = data.get("device_id")
    abi_version = data.get("abi_version")
    generation = data.get("device_generation")
    operations = data.get("operations")

    if not isinstance(module_id, str) or not MODULE_ID.fullmatch(module_id):
        raise CodegenError("module-id-invalid")
    if not isinstance(feature_id, str) or not IDENTIFIER.fullmatch(feature_id):
        raise CodegenError("feature-id-invalid")
    if not isinstance(device_id, str) or not IDENTIFIER.fullmatch(device_id):
        raise CodegenError("device-id-invalid")
    if not isinstance(abi_version, str) or abi_version != "DABI64/v1":
        raise CodegenError("abi-version-unsupported")
    if data.get("target_layer") != "userland":
        raise CodegenError("privileged-target-layer-denied")
    if isinstance(generation, bool) or not isinstance(generation, int) or generation <= 0:
        raise CodegenError("device-generation-invalid")
    if not isinstance(operations, list) or not 1 <= len(operations) <= 32:
        raise CodegenError("operation-list-invalid")

    seen = set()
    normalized = []
    for operation in operations:
        if not isinstance(operation, str) or not OPERATION.fullmatch(operation):
            raise CodegenError("operation-id-invalid")
        if operation == "*" or operation in seen:
            raise CodegenError("duplicate-or-wildcard-operation")
        if operation.startswith((
            "kernel.", "driver.", "firmware.", "abi.", "boot.",
            "memory.", "scheduler.", "process.", "security.", "capability.",
        )):
            raise CodegenError("privileged-operation-denied")
        seen.add(operation)
        normalized.append(operation)

    if "audio.endpoint.inspect" not in seen and feature_id.startswith("settings.audio."):
        raise CodegenError("audio-inventory-evidence-required")

    return {
        "schema": MODULE_SCHEMA,
        "module_id": module_id,
        "feature_id": feature_id,
        "device_id": device_id,
        "device_generation": generation,
        "abi_version": abi_version,
        "target_layer": "userland",
        "operations": normalized,
    }


def _c_bytes(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def generate_source(manifest: dict[str, object]) -> str:
    data = validate_manifest(manifest)
    module_id = str(data["module_id"])
    feature_id = str(data["feature_id"])
    device_id = str(data["device_id"])
    generation = int(data["device_generation"])
    operations = [str(value) for value in data["operations"]]
    health = json.dumps({
        "status": "ok",
        "module_id": module_id,
        "feature_id": feature_id,
        "device_generation": generation,
    }, separators=(",", ":"), sort_keys=True)
    capability_reply = json.dumps({
        "status": "ok",
        "module_id": module_id,
        "feature_id": feature_id,
        "device_id": device_id,
        "device_generation": generation,
        "operations": operations,
        "mode": "descriptor-only",
    }, separators=(",", ":"), sort_keys=True)
    blocked = json.dumps({
        "status": "blocked",
        "reason": "descriptor-only-module-has-no-device-side-effects",
    }, separators=(",", ":"), sort_keys=True)

    return f'''/* Generated by Duck RCC capability descriptor codegen v1.
 * Deterministic output. No device operation is implemented by this descriptor.
 * Do not edit generated artifacts; change the verified manifest instead.
 */
#include "duck/rcc_module_api.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static const char rcc_health_reply[] = {_c_bytes(health)};
static const char rcc_capabilities_reply[] = {_c_bytes(capability_reply)};
static const char rcc_blocked_reply[] = {_c_bytes(blocked)};
static const char rcc_expected_feature[] = {_c_bytes(feature_id)};

static int rcc_copy_reply(
    const char *reply,
    size_t reply_bytes,
    uint8_t *response,
    size_t response_capacity,
    size_t *response_bytes
)
{{
    if (response == NULL || response_bytes == NULL || reply_bytes > response_capacity) {{
        return 1;
    }}
    memcpy(response, reply, reply_bytes);
    *response_bytes = reply_bytes;
    return 0;
}}

DUCK_RCC_MODULE_EXPORT int duck_rcc_module_v1_entry(
    const duck_rcc_module_context_v1 *context,
    const uint8_t *request,
    size_t request_bytes,
    uint8_t *response,
    size_t response_capacity,
    size_t *response_bytes
)
{{
    static const char health_request[] = "{{\\"type\\":\\"health\\"}}";
    static const char capabilities_request[] = "{{\\"type\\":\\"capabilities\\"}}";
    if (response_bytes != NULL) *response_bytes = 0u;
    if (context == NULL || request == NULL || response == NULL || response_bytes == NULL ||
        context->struct_size < (uint32_t)sizeof(*context) ||
        context->api_version != DUCK_RCC_MODULE_API_VERSION ||
        context->generation != {generation}u ||
        context->feature_id == NULL ||
        strcmp(context->feature_id, rcc_expected_feature) != 0) {{
        return 2;
    }}
    if (request_bytes == sizeof(health_request) - 1u &&
        memcmp(request, health_request, request_bytes) == 0) {{
        return rcc_copy_reply(rcc_health_reply, sizeof(rcc_health_reply) - 1u,
                              response, response_capacity, response_bytes);
    }}
    if (request_bytes == sizeof(capabilities_request) - 1u &&
        memcmp(request, capabilities_request, request_bytes) == 0) {{
        return rcc_copy_reply(rcc_capabilities_reply, sizeof(rcc_capabilities_reply) - 1u,
                              response, response_capacity, response_bytes);
    }}
    return rcc_copy_reply(rcc_blocked_reply, sizeof(rcc_blocked_reply) - 1u,
                          response, response_capacity, response_bytes);
}}
'''


def generate_to_workspace(
    workspace_path: str,
    manifest_relative: str,
    output_relative: str,
) -> dict[str, object]:
    raw_workspace = pathlib.Path(workspace_path)
    if raw_workspace.is_symlink() or not raw_workspace.is_dir():
        raise CodegenError("workspace-must-be-real-directory")
    workspace = raw_workspace.resolve(strict=True)

    manifest_part = pathlib.PurePosixPath(manifest_relative.replace("\\", "/"))
    output_part = pathlib.PurePosixPath(output_relative.replace("\\", "/"))
    for part in (manifest_part, output_part):
        if part.is_absolute() or any(value in ("", ".", "..") for value in part.parts):
            raise CodegenError("path-traversal-denied")

    manifest_path = workspace.joinpath(*manifest_part.parts)
    resolved_manifest = manifest_path.resolve(strict=True)
    if manifest_path.is_symlink() or not resolved_manifest.is_file():
        raise CodegenError("manifest-must-be-regular-file")
    try:
        resolved_manifest.relative_to(workspace)
    except ValueError as exc:
        raise CodegenError("manifest-outside-workspace") from exc

    output_path = workspace.joinpath(*output_part.parts)
    current = workspace
    for component in output_part.parts[:-1]:
        current = current / component
        if current.exists() and (current.is_symlink() or not current.is_dir()):
            raise CodegenError("unsafe-output-parent")
    current.mkdir(parents=True, exist_ok=True)
    if output_path.exists() and (output_path.is_symlink() or not output_path.is_file()):
        raise CodegenError("unsafe-output-target")

    data = validate_manifest(load_manifest(resolved_manifest))
    source = generate_source(data).encode("utf-8")
    if len(source) > 32768:
        raise CodegenError("generated-source-size-limit")

    descriptor, temporary_name = tempfile.mkstemp(
        prefix=output_path.name + ".tmp.", dir=output_path.parent
    )
    try:
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(source)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary_name, output_path)
    except Exception:
        try:
            os.unlink(temporary_name)
        except OSError:
            pass
        raise

    return {
        "schema": "duck.rcc.codegen-receipt.v1",
        "status": "generated",
        "module_id": data["module_id"],
        "feature_id": data["feature_id"],
        "source": output_path.relative_to(workspace).as_posix(),
        "sha256": hashlib.sha256(source).hexdigest(),
        "size_bytes": len(source),
        "generation": data["device_generation"],
        "mode": "descriptor-only",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--manifest", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()
    try:
        result = generate_to_workspace(args.workspace, args.manifest, args.output)
        print(json.dumps(result, sort_keys=True))
        return 0
    except (CodegenError, OSError, ValueError) as exc:
        print(json.dumps({
            "schema": "duck.rcc.codegen-receipt.v1",
            "status": "blocked",
            "reason": str(exc),
        }, sort_keys=True), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
