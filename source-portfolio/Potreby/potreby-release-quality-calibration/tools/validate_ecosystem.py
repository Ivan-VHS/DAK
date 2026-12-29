#!/usr/bin/env python3
"""Validate pinned Potreby ecosystem contracts and capability boundaries."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MANIFEST = ROOT / "Manifests" / "ecosystem-calibration.v1.json"
EXPECTED = {"Reaper", "Pytyliki", "OPlague", "VentuSample", "DAK", "Kaskad", "SAM", "Kungen"}


class CalibrationError(ValueError):
    """A repository pin or integration contract is inconsistent."""


def require(condition: bool, message: str) -> None:
    if not condition:
        raise CalibrationError(message)


def load_json(path: Path) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise CalibrationError(f"cannot read {path}: {exc}") from exc
    require(isinstance(data, dict), f"{path}: expected an object")
    return data


def safe_relative_path(value: str) -> PurePosixPath:
    require(isinstance(value, str) and bool(value.strip()), "empty repository path")
    require("\\" not in value, f"Windows path separator is not allowed: {value}")
    path = PurePosixPath(value)
    require(not path.is_absolute() and ".." not in path.parts, f"unsafe repository path: {value}")
    require(bool(path.parts), f"empty normalized repository path: {value}")
    return path


def validate_manifest(data: dict[str, Any]) -> None:
    require(data.get("schema") == "potreby.ecosystem-calibration.v1", "unexpected calibration schema")
    require(data.get("schema_version") == 1, "unsupported calibration version")
    target = data.get("target")
    require(isinstance(target, dict), "calibration target metadata is missing")
    require(target.get("repository") == "Ivan-VHS/Potreby", "wrong calibration target")
    require(target.get("canonical_runtime") == "Reaper", "Reaper must remain canonical")
    require(target.get("release_platform") == "Linux x86_64", "unsupported release platform")

    policy = data.get("calibration_policy")
    require(isinstance(policy, dict), "calibration policy is missing")
    require(policy.get("copy_external_runtime_modules") is False, "peer runtime modules must not be vendored")
    require(policy.get("audio_runtime_owner") == "VentuSample", "audio ownership must remain with VentuSample")
    require(policy.get("potreby_audio_runtime") == "prohibited", "Potreby audio runtime must remain prohibited")
    require(policy.get("privileged_host_access") is False, "privileged host access is not allowed")
    require(policy.get("native_dak_process_launch") == "not-implemented", "DAK launch must remain unimplemented")

    repositories = data.get("repositories")
    require(isinstance(repositories, list) and repositories, "repository matrix is empty")
    names = [item.get("name") for item in repositories if isinstance(item, dict)]
    require(len(names) == len(repositories) and len(names) == len(set(names)), "invalid or duplicate repository entry")
    require(set(names) == EXPECTED, "matrix must cover exactly the eight peer repositories")

    for item in repositories:
        name = item["name"]
        require(item.get("repository") == f"Ivan-VHS/{name}", f"{name}: repository name mismatch")
        require(item.get("runtime_import") is False, f"{name}: external runtime import must remain disabled")
        revision = item.get("revision", "")
        object_format = item.get("object_format")
        expected_length = 40 if object_format == "sha1" else 64 if object_format == "sha256" else 0
        require(expected_length > 0, f"{name}: unsupported Git object format")
        require(isinstance(revision, str) and
                re.fullmatch(rf"[0-9a-f]{{{expected_length}}}", revision) is not None,
                f"{name}: revision does not match {object_format}")
        for field in ("domains", "module_surfaces", "required_paths", "adoption"):
            require(isinstance(item.get(field), list) and item[field], f"{name}: {field} is required")
        for path in item["module_surfaces"] + item["required_paths"]:
            safe_relative_path(path)

    ventu = next(item for item in repositories if item["name"] == "VentuSample")
    adoption = " ".join(ventu["adoption"]).lower()
    require("ventusample" in adoption and "do not add audio" in adoption,
            "VentuSample audio modules must remain outside Potreby")


def validate_local_contracts(project_root: Path, manifest: dict[str, Any]) -> None:
    project = load_json(project_root / "02-Current-Source/v0.4.0/project.json")
    dak = load_json(project_root / "03-DAK-Integration/manifest.v1.json")
    require(project.get("schema") == "potreby.project.v1", "Potreby project schema changed")
    require(project.get("version") == manifest["target"].get("product_version"), "project version mismatch")
    runtime = project.get("canonical_runtime", {})
    require(runtime.get("language") == "Reaper" and runtime.get("simulation_rate_hz") == 60,
            "canonical Reaper 60 Hz contract changed")
    policy = project.get("content_policy", {})
    require(policy.get("allow_audio_production_modules") is False, "audio production modules are prohibited")
    require(policy.get("runtime_audio_claimed") is False, "runtime audio must not be claimed")
    require(policy.get("online_pvp_claimed") is False, "online PvP must not be claimed")

    execution = dak.get("execution", {})
    maturity = dak.get("maturity", {})
    require(execution.get("requires_user_consent") is True, "DAK launch must require user consent")
    require(execution.get("privileged_access") is False, "DAK privileged access must remain disabled")
    require(execution.get("native_process_launch") == "not-implemented", "DAK process launch is not implemented")
    for key in ("native_session_service", "renderer", "online_services"):
        require(maturity.get(key) == "not-implemented", f"DAK {key} must not be reported as shipped")


MODULE_SUFFIXES = {
    ".c", ".h", ".hpp", ".hh", ".hxx", ".cpp", ".cc", ".cxx",
    ".rs", ".rpr", ".py", ".pyi", ".js", ".jsx", ".ts", ".tsx",
    ".go", ".cs", ".java", ".swift", ".m", ".mm", ".sh", ".ps1",
    ".bat", ".cmake", ".toml", ".yml", ".yaml", ".json", ".txt",
    ".md", ".html", ".css", ".xml",
}
IGNORED_DIRECTORIES = {
    ".git", ".venv", "venv", "node_modules", "build", "dist",
    "__pycache__", ".pytest_cache", ".mypy_cache", "target",
}


def inventory_source_modules(checkout: Path) -> dict[str, Any]:
    all_files: list[str] = []
    module_files: list[str] = []
    for current, directories, filenames in os.walk(checkout):
        directories[:] = sorted(name for name in directories if name not in IGNORED_DIRECTORIES)
        for filename in filenames:
            path = Path(current) / filename
            if not path.is_file() or path.is_symlink():
                continue
            relative = path.relative_to(checkout).as_posix()
            all_files.append(relative)
            if path.suffix.lower() in MODULE_SUFFIXES:
                module_files.append(relative)

    all_files.sort()
    module_files.sort()
    module_index = "\n".join(module_files).encode("utf-8")
    tree_index = "\n".join(all_files).encode("utf-8")
    return {
        "source_tree_file_count": len(all_files),
        "module_path_count": len(module_files),
        "source_tree_path_sha256": hashlib.sha256(tree_index).hexdigest(),
        "module_path_sha256": hashlib.sha256(module_index).hexdigest(),
        "module_paths": module_files,
    }


def verify_sources(sources_root: Path, manifest: dict[str, Any]) -> list[dict[str, Any]]:
    root = sources_root.resolve()
    results: list[dict[str, Any]] = []
    for item in manifest["repositories"]:
        name = item["name"]
        checkout = (root / name).resolve()
        require(checkout.is_relative_to(root) and checkout.is_dir(), f"{name}: peer checkout missing")
        for relative in item["required_paths"]:
            candidate = (checkout / Path(*safe_relative_path(relative).parts)).resolve()
            require(candidate.is_relative_to(checkout) and candidate.exists(),
                    f"{name}: required module missing or unsafe: {relative}")

        object_format = subprocess.run(
            ["git", "-C", str(checkout), "rev-parse", "--show-object-format"],
            capture_output=True, text=True, check=False,
        )
        require(object_format.returncode == 0, f"{name}: cannot read Git object format")
        actual_format = object_format.stdout.strip().lower()
        require(actual_format == item["object_format"],
                f"{name}: expected {item['object_format']} Git objects, got {actual_format}")
        result = subprocess.run(
            ["git", "-C", str(checkout), "rev-parse", "HEAD"],
            capture_output=True, text=True, check=False,
        )
        require(result.returncode == 0, f"{name}: cannot read checkout revision")
        actual = result.stdout.strip().lower()
        require(actual == item["revision"], f"{name}: expected {item['revision']}, got {actual}")
        results.append({
            "repository": name,
            "revision": actual,
            "object_format": actual_format,
            "status": "verified",
            "capability_domains": item["domains"],
            "module_surfaces": item["module_surfaces"],
            "integration_rules": item["adoption"],
            **inventory_source_modules(checkout),
        })
    return results


def self_test() -> None:
    sample = {
        "schema": "potreby.ecosystem-calibration.v1",
        "schema_version": 1,
        "target": {
            "repository": "Ivan-VHS/Potreby", "product_version": "0.4.0",
            "canonical_runtime": "Reaper", "release_platform": "Linux x86_64",
        },
        "calibration_policy": {
            "copy_external_runtime_modules": False, "audio_runtime_owner": "VentuSample",
            "potreby_audio_runtime": "prohibited", "privileged_host_access": False,
            "native_dak_process_launch": "not-implemented",
        },
        "repositories": [],
    }
    for name in sorted(EXPECTED):
        adoption = ["verify source contracts"]
        if name == "VentuSample":
            adoption = ["Keep audio modules in VentuSample.", "Do not add audio runtime to Potreby."]
        object_format = "sha256" if name in {"SAM", "Kungen"} else "sha1"
        sample["repositories"].append({
            "name": name, "repository": f"Ivan-VHS/{name}",
            "revision": "a" * (64 if object_format == "sha256" else 40),
            "object_format": object_format,
            "domains": ["contract"], "module_surfaces": ["src/"],
            "required_paths": ["src/"], "adoption": adoption, "runtime_import": False,
        })
    validate_manifest(sample)
    require(safe_relative_path("src/module.cpp").as_posix() == "src/module.cpp", "path test failed")
    for invalid in ("../escape", "/absolute", "folder\\file"):
        try:
            safe_relative_path(invalid)
        except CalibrationError:
            continue
        raise CalibrationError(f"unsafe path accepted: {invalid}")
    print("POTREBY_ECOSYSTEM_VALIDATOR_SELF_TEST:PASS")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument("--project-root", type=Path, default=ROOT)
    parser.add_argument("--sources-root", type=Path)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.self_test:
            self_test()
            return 0
        manifest = load_json(args.manifest)
        validate_manifest(manifest)
        validate_local_contracts(args.project_root.resolve(), manifest)
        verified = verify_sources(args.sources_root, manifest) if args.sources_root else []
        report = {
            "schema": "potreby.ecosystem-calibration-report.v1",
            "target": manifest["target"],
            "repositories": verified,
            "source_checkout_verification": "complete" if args.sources_root else "not-requested",
            "status": "pass",
        }
        if args.report:
            args.report.parent.mkdir(parents=True, exist_ok=True)
            args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(f"POTREBY_ECOSYSTEM_CALIBRATION:PASS ({len(manifest['repositories'])} peer repositories)")
        for item in verified:
            print(f"  {item['repository']} {item['revision']}: {item['status']}")
        return 0
    except (CalibrationError, OSError, ValueError) as exc:
        print(f"POTREBY_ECOSYSTEM_CALIBRATION:FAIL {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
