#!/usr/bin/env python3
"""Run RCC's deterministic manifest generator and isolated C11 compiler."""

from __future__ import annotations

import argparse
import json
import pathlib
import sys
from typing import Sequence

TOOLS_DIRECTORY = pathlib.Path(__file__).resolve().parent
if str(TOOLS_DIRECTORY) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIRECTORY))

from rcc_contract_codegen import CodegenError, generate_to_workspace, load_manifest, validate_manifest
from rcc_sandbox_compile import SandboxError, compile_module


def build_module(
    *,
    workspace: str,
    manifest_relative: str,
    compiler: str,
    toolchain_root: str,
    sdk_root: str,
    cpu_seconds: int = 8,
    memory_mib: int = 384,
    wall_seconds: int = 30,
    max_output_mib: int = 64,
) -> dict[str, object]:
    workspace_path = pathlib.Path(workspace)
    if workspace_path.is_symlink() or not workspace_path.is_dir():
        raise CodegenError("workspace-must-be-real-directory")
    resolved_workspace = workspace_path.resolve(strict=True)
    relative_manifest = pathlib.PurePosixPath(manifest_relative.replace("\\", "/"))
    if relative_manifest.is_absolute() or any(part in ("", ".", "..") for part in relative_manifest.parts):
        raise CodegenError("manifest-path-traversal-denied")
    manifest_path = resolved_workspace.joinpath(*relative_manifest.parts)
    resolved_manifest = manifest_path.resolve(strict=True)
    try:
        resolved_manifest.relative_to(resolved_workspace)
    except ValueError as exc:
        raise CodegenError("manifest-outside-workspace") from exc

    data = validate_manifest(load_manifest(resolved_manifest))
    module_id = str(data["module_id"])
    source_relative = f"generated/{module_id}.c"
    output_relative = f"artifacts/{module_id}.so"
    generated = generate_to_workspace(
        str(resolved_workspace),
        relative_manifest.as_posix(),
        source_relative,
    )
    compiled = compile_module(
        workspace_path=str(resolved_workspace),
        source_relative=source_relative,
        output_relative=output_relative,
        compiler_path=compiler,
        toolchain_root_path=toolchain_root,
        sdk_root_path=sdk_root,
        cpu_seconds=cpu_seconds,
        memory_bytes=memory_mib * 1024 * 1024,
        wall_seconds=wall_seconds,
        max_output_bytes=max_output_mib * 1024 * 1024,
    )
    return {
        "schema": "duck.rcc.module-build-receipt.v1",
        "status": "compiled",
        "module_id": module_id,
        "feature_id": data["feature_id"],
        "device_id": data["device_id"],
        "device_generation": data["device_generation"],
        "codegen": generated,
        "compilation": compiled,
        "activation": "not-requested",
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--manifest", required=True, help="Workspace-relative capability manifest")
    parser.add_argument("--compiler", default="/usr/bin/cc")
    parser.add_argument("--toolchain-root", default="/usr")
    parser.add_argument("--sdk-root", required=True, help="Directory containing duck/rcc_module_api.h")
    parser.add_argument("--cpu-seconds", type=int, default=8)
    parser.add_argument("--memory-mib", type=int, default=384)
    parser.add_argument("--wall-seconds", type=int, default=30)
    parser.add_argument("--max-output-mib", type=int, default=64)
    args = parser.parse_args(argv)
    try:
        result = build_module(
            workspace=args.workspace,
            manifest_relative=args.manifest,
            compiler=args.compiler,
            toolchain_root=args.toolchain_root,
            sdk_root=args.sdk_root,
            cpu_seconds=args.cpu_seconds,
            memory_mib=args.memory_mib,
            wall_seconds=args.wall_seconds,
            max_output_mib=args.max_output_mib,
        )
        print(json.dumps(result, sort_keys=True))
        return 0
    except (CodegenError, SandboxError, OSError, ValueError) as exc:
        print(json.dumps({
            "schema": "duck.rcc.module-build-receipt.v1",
            "status": "blocked",
            "reason": str(exc),
        }, sort_keys=True), file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
