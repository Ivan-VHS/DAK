#!/usr/bin/env python3
"""Run only a validated, enabled, repository-local DAK OS target builder."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path, PurePosixPath

from validate_targets import (
    DEFAULT_MATRIX, DEFAULT_SCHEMA, ValidationFailure, load_json_compatible_yaml,
    load_schema, safe_repo_path, sha256_file, validate_matrix,
)

ROOT = Path(__file__).resolve().parents[1]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target-id", required=True)
    parser.add_argument("--matrix", type=Path, default=DEFAULT_MATRIX)
    parser.add_argument("--schema", type=Path, default=DEFAULT_SCHEMA)
    args = parser.parse_args(argv)
    try:
        matrix = load_json_compatible_yaml(args.matrix)
        schema = load_schema(args.schema)
        toolchain_lock = json.loads((ROOT / "devices" / "toolchain.lock.json").read_text(encoding="utf-8"))
        evidence_raw = os.environ.get("DAK_TOOLCHAIN_EVIDENCE")
        if not evidence_raw:
            raise ValidationFailure("DAK_TOOLCHAIN_EVIDENCE is required; run verify_toolchain.py --write-evidence first")
        toolchain_evidence_path = Path(evidence_raw).resolve()
        toolchain_evidence = json.loads(toolchain_evidence_path.read_text(encoding="utf-8"))
    except (ValidationFailure, OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: cannot load build contract/toolchain evidence: {exc}", file=sys.stderr)
        return 2
    errors, warnings = validate_matrix(matrix, schema, ROOT)
    for warning in warnings:
        print(f"WARNING: {warning}", file=sys.stderr)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    matches = [item for item in matrix["targets"] if item["id"] == args.target_id]
    if len(matches) != 1:
        print(f"ERROR: target {args.target_id!r} is not present exactly once", file=sys.stderr)
        return 2
    target = matches[0]
    if target.get("enabled") is not True or target.get("support_status") != "supported":
        print(f"ERROR: target {args.target_id} is disabled or not qualified; refusing to build", file=sys.stderr)
        return 2

    build = target["build"]
    output_dir = safe_repo_path(ROOT, build["output_directory"])
    entrypoint = safe_repo_path(ROOT, build["entrypoint"])
    if output_dir == ROOT:
        print("ERROR: target output directory cannot be the repository root", file=sys.stderr)
        return 1
    if output_dir.exists():
        if output_dir.is_dir():
            shutil.rmtree(output_dir)
        else:
            output_dir.unlink()
    output_dir.mkdir(parents=True, exist_ok=False)

    command = [sys.executable, str(entrypoint)] if build["entrypoint_type"] == "python" else ["bash", str(entrypoint)]
    command.extend(["--target-id", target["id"], "--output-dir", str(output_dir)])
    profile_digest = hashlib.sha256(
        json.dumps(target, sort_keys=True, separators=(",", ":")).encode("utf-8")
    ).hexdigest()
    environment = os.environ.copy()
    environment.update({
        "DAK_TARGET_ID": target["id"],
        "DAK_TARGET_OUTPUT_DIR": str(output_dir),
        "DAK_TARGET_PROFILE_SHA256": profile_digest,
        "DAK_SOURCE_COMMIT": os.environ.get("GITHUB_SHA", "local-uncommitted"),
    })
    result = subprocess.run(command, cwd=ROOT, env=environment, check=False)
    if result.returncode:
        print(f"ERROR: target builder exited with status {result.returncode}", file=sys.stderr)
        return result.returncode

    artifacts: list[dict[str, object]] = []
    for raw in build["expected_outputs"]:
        relative = PurePosixPath(raw)
        if relative.is_absolute() or ".." in relative.parts:
            print(f"ERROR: unsafe expected output path {raw!r}", file=sys.stderr)
            return 1
        unresolved = output_dir / Path(*relative.parts)
        if unresolved.is_symlink():
            print(f"ERROR: expected output cannot be a symlink: {unresolved}", file=sys.stderr)
            return 1
        output = unresolved.resolve()
        try:
            output.relative_to(output_dir.resolve())
        except ValueError:
            print(f"ERROR: output path escapes target output directory: {raw!r}", file=sys.stderr)
            return 1
        if not output.is_file():
            print(f"ERROR: expected output missing or not a regular file: {output}", file=sys.stderr)
            return 1
        artifacts.append({
            "path": relative.as_posix(),
            "size_bytes": output.stat().st_size,
            "sha256": sha256_file(output),
        })

    flashable = target["flash_prerequisites"]["installable"] is True
    provenance = {
        "schema": "dak.os-build-provenance.v1",
        "product": "DAK ANTHEM",
        "target": {
            "id": target["id"],
            "device": target["device"],
            "support_status": target["support_status"],
            "flashable": flashable,
            "signing_policy": target["boot"]["signing_policy"],
        },
        "source": {
            "repository": os.environ.get("GITHUB_REPOSITORY", "local"),
            "commit": environment["DAK_SOURCE_COMMIT"],
            "ref": os.environ.get("GITHUB_REF", "local"),
            "workflow": os.environ.get("GITHUB_WORKFLOW", "local"),
            "run_id": os.environ.get("GITHUB_RUN_ID", "local"),
            "target_profile_sha256": profile_digest,
            "toolchain_lock_sha256": sha256_file(ROOT / "devices" / "toolchain.lock.json"),
        },
        "toolchain": {
            "evidence_file_sha256": sha256_file(toolchain_evidence_path),
            "evidence": toolchain_evidence,
            "locked_versions": toolchain_lock["tools"],
            "pinned_actions": {
                name: {"version": item["version"], "commit": item["commit"]}
                for name, item in toolchain_lock["actions"].items()
            },
            "runner": toolchain_lock["runner"],
            "builder": build["entrypoint"],
            "builder_sha256": sha256_file(entrypoint),
        },
        "inputs": {
            "required_blobs": target["required_blobs"],
            "manifest_files": target["manifest_files"],
        },
        "artifacts": artifacts,
        "release_channel": "device-release" if flashable else "development-only",
    }
    provenance_path = output_dir / "BUILD_PROVENANCE.json"
    provenance_path.write_text(json.dumps(provenance, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    marker_path = None
    if not flashable:
        marker_path = output_dir / "FLASHING_DISABLED.txt"
        marker_path.write_text(
            "DEVELOPMENT-ONLY. NOT FLASHABLE. Device-specific boot, partition, signing and recovery gates are not satisfied.\n",
            encoding="utf-8",
        )
    checksum_paths = [output_dir / item["path"] for item in artifacts] + [provenance_path]
    if marker_path is not None:
        checksum_paths.append(marker_path)
    lines = [f"{sha256_file(path)}  {path.relative_to(output_dir).as_posix()}" for path in checksum_paths]
    (output_dir / "SHA256SUMS").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Built and audited {len(artifacts)} output(s) for {target['id']}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
