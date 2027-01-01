#!/usr/bin/env python3
"""Validate that DAK's kernel, DABI64/Reaper backend and native domains stay integrated."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path
from typing import Any

MANIFEST = "integration/dak-reaper-machine-stack.v1.json"
EXPECTED_DOMAINS = {"ai_ml", "cloud", "fintech", "data_engineering", "devtools"}


class StackValidationError(RuntimeError):
    pass


def _repo_file(root: Path, relative: str) -> Path:
    if not isinstance(relative, str) or not relative:
        raise StackValidationError(f"invalid repository path: {relative!r}")
    relative_path = Path(relative)
    if relative_path.is_absolute() or ".." in relative_path.parts:
        raise StackValidationError(f"path must stay inside repository: {relative}")
    candidate = (root / relative_path).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError as exc:
        raise StackValidationError(f"path escapes repository root: {relative}") from exc
    if not candidate.is_file():
        raise StackValidationError(f"required file is missing: {relative}")
    return candidate


def _read(root: Path, relative: str) -> str:
    return _repo_file(root, relative).read_text(encoding="utf-8")


def _assert_target(cmake_text: str, target: str, where: str) -> None:
    pattern = rf"\badd_(?:library|executable)\s*\(\s*{re.escape(target)}\b"
    if re.search(pattern, cmake_text, re.IGNORECASE) is None:
        raise StackValidationError(f"CMake target {target!r} is not declared in {where}")


def _assert_test(cmake_text: str, test_name: str, where: str) -> None:
    pattern = rf"\bNAME\s+{re.escape(test_name)}\b"
    if re.search(pattern, cmake_text) is None:
        raise StackValidationError(f"CTest {test_name!r} is not registered in {where}")


def validate(root_dir: Path) -> dict[str, Any]:
    root = root_dir.resolve()
    manifest = json.loads(_read(root, MANIFEST))
    if manifest.get("schema") != "dak.native-machine-stack.v1":
        raise StackValidationError("unsupported machine-stack manifest schema")
    if manifest.get("product") != "DAK":
        raise StackValidationError("machine-stack owner must be DAK")
    target = manifest.get("target", {})
    if target.get("architecture") != "x86_64" or target.get("object_format") != "ELF64":
        raise StackValidationError("the initial native target must be x86_64/ELF64")
    if target.get("boot_protocol") != "Limine":
        raise StackValidationError("DAK's existing Limine boot contract must remain canonical")

    root_cmake = _read(root, "CMakeLists.txt")
    for relative in manifest.get("required_subdirectories", []):
        _repo_file(root, f"{relative}/CMakeLists.txt")
        if re.search(rf"\badd_subdirectory\s*\(\s*{re.escape(relative)}\s*\)", root_cmake) is None:
            raise StackValidationError(f"{relative} is present but not connected to the root CMake graph")

    checked_sources = 0
    checked_tests = 0
    boot = manifest["boot"]
    for source in boot.get("sources", []):
        _repo_file(root, source)
        checked_sources += 1
    for item in boot.get("tests", []):
        _assert_test(_read(root, item["cmake"]), item["name"], item["cmake"])
        checked_tests += 1

    for group in manifest.get("kernel", {}).values():
        for source in group.get("sources", []):
            _repo_file(root, source)
            checked_sources += 1
        for item in group.get("tests", []):
            _assert_test(_read(root, item["cmake"]), item["name"], item["cmake"])
            checked_tests += 1

    abi = manifest.get("abi", {})
    abi_header = _read(root, abi.get("header", ""))
    required_abi_fragments = (
        f"#define DUCK_DABI64_MAJOR {abi.get('major')}u",
        f"#define DUCK_DABI64_MINOR {abi.get('minor')}u",
        f"#define DUCK_DABI64_ELF_OSABI {abi.get('elf_osabi')}u",
        f"#define DUCK_DABI64_REQUIRED_ALIGNMENT {abi.get('pointer_alignment_bytes')}u",
        "R10 = call frame",
        "R11 = result",
        "RAX = status",
        "32 bytes before CALL",
    )
    for fragment in required_abi_fragments:
        if fragment not in abi_header:
            raise StackValidationError(f"DABI64 contract drift: missing {fragment!r}")

    reaper = manifest.get("reaper", {})
    gitmodules = _read(root, ".gitmodules")
    if f"path = {reaper.get('submodule')}" not in gitmodules:
        raise StackValidationError("the canonical Reaper compiler submodule is not declared")
    if reaper.get("compiler_owner") != "Reaper":
        raise StackValidationError("Reaper must remain the owner of compiler semantics")
    if "add_subdirectory(ecosystem/Reaper reaper-toolchain-build EXCLUDE_FROM_ALL)" not in root_cmake:
        raise StackValidationError("the pinned Reaper compiler is not part of the DAK build graph")
    if "target_link_libraries(dak_reaper_dabi64_codegen PUBLIC dak_reaper_system_abi PRIVATE reaper_core)" not in root_cmake:
        raise StackValidationError("the DAK DABI64 backend is not linked to the Reaper core")
    _assert_target(root_cmake, reaper.get("dak_backend_target", ""), "CMakeLists.txt")
    for source in reaper.get("dak_owned_sources", []):
        _repo_file(root, source)
        checked_sources += 1
    for item in reaper.get("tests", []):
        _assert_test(_read(root, item["cmake"]), item["name"], item["cmake"])
        checked_tests += 1

    domains = manifest.get("domains", [])
    domain_ids = [item.get("id") for item in domains]
    if set(domain_ids) != EXPECTED_DOMAINS or len(domain_ids) != len(EXPECTED_DOMAINS):
        raise StackValidationError("all five isolated native domains must be declared exactly once")

    for domain in domains:
        for source in domain.get("source_files", []):
            _repo_file(root, source)
            checked_sources += 1
        cmake_files = {item["cmake"] for item in domain.get("tests", [])}
        cmake_texts = {path: _read(root, path) for path in cmake_files}
        for build_target in domain.get("build_targets", []):
            if not any(
                re.search(rf"\badd_(?:library|executable)\s*\(\s*{re.escape(build_target)}\b", text)
                for text in cmake_texts.values()
            ):
                if domain.get("id") != "devtools" or build_target != "dak_reaper_dabi64_codegen":
                    raise StackValidationError(
                        f"domain {domain.get('id')}: target {build_target!r} missing from its CMake component"
                    )
        for item in domain.get("tests", []):
            _assert_test(cmake_texts[item["cmake"]], item["name"], item["cmake"])
            checked_tests += 1

    cloud = next(item for item in domains if item["id"] == "cloud")
    if cloud.get("availability") != "conditional-on-sqlite3-3.35-or-newer":
        raise StackValidationError("Cloud dependency condition must be explicit")
    if "find_package(SQLite3 3.35 QUIET)" not in root_cmake or "if(SQLite3_FOUND)" not in root_cmake:
        raise StackValidationError("Cloud root integration must be conditional on SQLite 3.35+")

    return {
        "sources": checked_sources,
        "tests": checked_tests,
        "domains": len(domains),
        "abi": f"DABI64 v{abi['major']}.{abi['minor']}",
        "target": f"{target['architecture']}/{target['object_format']}",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    try:
        summary = validate(args.root)
    except (OSError, json.JSONDecodeError, KeyError, TypeError, StackValidationError) as error:
        print(f"DAK native machine-stack validation failed: {error}")
        return 1
    print(
        "DAK native machine-stack OK: "
        f"{summary['sources']} source references, {summary['tests']} CTest contracts, "
        f"{summary['domains']} domains, {summary['abi']}, {summary['target']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
