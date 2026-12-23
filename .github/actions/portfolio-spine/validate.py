#!/usr/bin/env python3
"""Portfolio architecture spine validator. Python standard library only.

The validator is intentionally read-only: it audits ownership and duplicate
surfaces but never deletes files or rewrites product contracts.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any

SKIP_DIRS = {
    ".git", ".venv", "venv", "node_modules", "build", "dist", "target",
    "__pycache__", ".pytest_cache", ".mypy_cache", ".ruff_cache", "vendor",
}
SOURCE_SUFFIXES = {
    ".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".rs", ".py", ".go",
    ".ts", ".tsx", ".js", ".jsx", ".cs", ".rpr",
}
ROOT_MANIFESTS = (
    "CMakeLists.txt", "Cargo.toml", "pyproject.toml", "package.json",
    "Makefile", "meson.build", "go.mod", "Directory.Build.props",
    "build.gradle", "pom.xml",
)


class Audit:
    def __init__(self) -> None:
        self.errors: list[str] = []
        self.warnings: list[str] = []
        self.notes: list[str] = []

    def error(self, message: str) -> None:
        self.errors.append(message)

    def warn(self, message: str) -> None:
        self.warnings.append(message)

    def note(self, message: str) -> None:
        self.notes.append(message)


def read_json(root: Path, relative: str, audit: Audit) -> dict[str, Any] | None:
    path = safe_path(root, relative, audit)
    if path is None:
        return None
    if not path.is_file():
        audit.error(f"Required JSON file is missing: {relative}")
        return None
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        audit.error(f"Cannot parse {relative}: {exc}")
        return None
    if not isinstance(value, dict):
        audit.error(f"Top-level JSON value must be an object: {relative}")
        return None
    return value


def safe_path(root: Path, relative: str, audit: Audit) -> Path | None:
    if not isinstance(relative, str) or not relative.strip():
        audit.error("A required repository path is empty or not a string")
        return None
    candidate = (root / relative).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError:
        audit.error(f"Path escapes repository root: {relative}")
        return None
    return candidate


def unique_strings(values: Any, label: str, audit: Audit) -> list[str]:
    if not isinstance(values, list):
        audit.error(f"{label} must be an array")
        return []
    out: list[str] = []
    seen: set[str] = set()
    for item in values:
        if not isinstance(item, str) or not item.strip():
            audit.error(f"{label} contains an empty or non-string item")
            continue
        if item in seen:
            audit.error(f"{label} contains duplicate entry: {item}")
            continue
        seen.add(item)
        out.append(item)
    return out


def module_file_candidates(module: dict[str, Any]) -> list[str]:
    found: list[str] = []
    for key in ("path", "source", "sources", "current_paths", "tests", "test"):
        value = module.get(key)
        values = value if isinstance(value, list) else [value]
        for item in values:
            if not isinstance(item, str):
                continue
            # Some legacy manifests annotate a path with an explanatory suffix.
            candidate = item.split(" is aggregate-linked", 1)[0].strip()
            if not candidate or any(ch.isspace() for ch in candidate):
                continue
            if "/" not in candidate and "." not in candidate:
                continue
            found.append(candidate)
    return found


def has_cycle(graph: dict[str, set[str]]) -> list[str] | None:
    state: dict[str, int] = {}
    stack: list[str] = []

    def visit(node: str) -> list[str] | None:
        state[node] = 1
        stack.append(node)
        for dep in sorted(graph.get(node, set())):
            if state.get(dep, 0) == 0:
                cycle = visit(dep)
                if cycle:
                    return cycle
            elif state.get(dep) == 1:
                start = stack.index(dep)
                return stack[start:] + [dep]
        stack.pop()
        state[node] = 2
        return None

    for node in sorted(graph):
        if state.get(node, 0) == 0:
            cycle = visit(node)
            if cycle:
                return cycle
    return None


def validate_module_graph(root: Path, relative: str | None, audit: Audit) -> None:
    if not relative:
        audit.warn("No source-mapped module graph is registered; monolith layers remain the current boundary evidence")
        return
    path = safe_path(root, relative, audit)
    if path is None or not path.is_file():
        audit.warn(f"Registered module graph is not present: {relative}")
        return
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        audit.error(f"Cannot parse module graph {relative}: {exc}")
        return
    modules = data.get("modules") if isinstance(data, dict) else None
    if not isinstance(modules, list):
        audit.error(f"Module graph must contain a modules array: {relative}")
        return

    ids: list[str] = []
    owners_by_source: dict[str, set[str]] = defaultdict(set)
    for index, module in enumerate(modules):
        if not isinstance(module, dict):
            audit.error(f"{relative}: module at index {index} is not an object")
            continue
        module_id = module.get("id")
        if not isinstance(module_id, str) or not module_id:
            audit.error(f"{relative}: module at index {index} has no stable id")
            continue
        ids.append(module_id)
        for source in module_file_candidates(module):
            owners_by_source[source].add(module_id)

    duplicates = sorted(item for item in set(ids) if ids.count(item) > 1)
    for module_id in duplicates:
        audit.error(f"{relative}: duplicate module id: {module_id}")

    known = set(ids)
    graph: dict[str, set[str]] = {module_id: set() for module_id in known}
    external: set[str] = set()
    for module in modules:
        if not isinstance(module, dict) or not isinstance(module.get("id"), str):
            continue
        module_id = module["id"]
        dependencies = module.get("depends_on", [])
        if not isinstance(dependencies, list):
            audit.error(f"{relative}: depends_on must be an array for module {module_id}")
            continue
        for dep in dependencies:
            if not isinstance(dep, str) or not dep:
                audit.error(f"{relative}: invalid dependency in module {module_id}")
            elif dep == module_id:
                audit.error(f"{relative}: module {module_id} depends on itself")
            elif dep in known:
                graph[module_id].add(dep)
            else:
                external.add(dep)

    cycle = has_cycle(graph)
    if cycle:
        audit.error(f"{relative}: dependency cycle: {' -> '.join(cycle)}")
    if external:
        audit.note(f"{relative}: {len(external)} dependency reference(s) are outside this module graph and remain explicit integration boundaries")

    for source, owners in sorted(owners_by_source.items()):
        if len(owners) > 1:
            audit.warn(f"Source ownership overlap (review before consolidation): {source} -> {', '.join(sorted(owners))}")

    audit.note(f"Module graph: {len(known)} unique modules; {sum(len(v) for v in graph.values())} internal dependency edge(s)")


def audit_exact_duplicates(root: Path, audit: Audit, limit: int = 3000) -> None:
    hashes: dict[str, list[str]] = defaultdict(list)
    scanned = 0
    for path in root.rglob("*"):
        if not path.is_file() or any(part in SKIP_DIRS for part in path.parts):
            continue
        if path.suffix.lower() not in SOURCE_SUFFIXES:
            continue
        try:
            if path.stat().st_size > 2_000_000:
                continue
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
        except OSError:
            continue
        hashes[digest].append(path.relative_to(root).as_posix())
        scanned += 1
        if scanned >= limit:
            audit.warn(f"Exact duplicate scan reached the {limit}-file safety limit")
            break
    duplicates = [paths for paths in hashes.values() if len(paths) > 1]
    if duplicates:
        for paths in duplicates[:25]:
            audit.warn("Byte-identical source candidates (no automatic deletion): " + " | ".join(paths))
        if len(duplicates) > 25:
            audit.warn(f"{len(duplicates) - 25} additional duplicate groups omitted from the summary")
    audit.note(f"Exact-content audit scanned {scanned} source file(s); {len(duplicates)} duplicate group(s) found")


def validate(root: Path, manifest_path: str, expected_repo: str) -> int:
    audit = Audit()
    manifest = read_json(root, manifest_path, audit)
    if manifest is None:
        return 1

    if manifest.get("schema") != "ivhs.portfolio-spine.v1":
        audit.error("Unexpected portfolio-spine schema")
    if manifest.get("version") != "1.0.0":
        audit.error("Unsupported portfolio-spine version")
    repo = manifest.get("repository")
    if repo != expected_repo:
        audit.error(f"Repository identity mismatch: manifest={repo!r}, checkout={expected_repo!r}")

    sources = manifest.get("sources", {})
    if not isinstance(sources, dict):
        audit.error("sources must be an object")
        sources = {}
    domain_path = sources.get("domain_catalog")
    ownership_path = sources.get("ownership")
    module_path = sources.get("module_graph")
    if not isinstance(domain_path, str) or not isinstance(ownership_path, str):
        audit.error("sources.domain_catalog and sources.ownership are required paths")
        return 1

    domain_catalog = read_json(root, domain_path, audit)
    ownership = read_json(root, ownership_path, audit)

    if domain_catalog is not None:
        systems = domain_catalog.get("systems")
        if not isinstance(systems, list):
            audit.error(f"{domain_path}: systems must be an array")
        else:
            ids: list[str] = []
            for item in systems:
                if not isinstance(item, dict) or not isinstance(item.get("id"), str):
                    audit.error(f"{domain_path}: every domain needs a stable string id")
                    continue
                ids.append(item["id"])
                if not isinstance(item.get("responsibility"), str) or not item["responsibility"].strip():
                    audit.error(f"{domain_path}: domain {item['id']} has no responsibility statement")
                if not isinstance(item.get("acceptance_gate"), str) or not item["acceptance_gate"].strip():
                    audit.error(f"{domain_path}: domain {item['id']} has no acceptance gate")
            if len(ids) != len(set(ids)):
                audit.error(f"{domain_path}: duplicate domain ids")
            count = domain_catalog.get("system_count")
            if isinstance(count, int) and count != len(systems):
                audit.error(f"{domain_path}: system_count={count} but systems contains {len(systems)} entries")
            audit.note(f"Canonical domain catalog: {len(ids)} bounded domain(s)")

    if ownership is not None:
        if ownership.get("architecture_style") != "modular-monolith":
            audit.error(f"{ownership_path}: architecture_style must be modular-monolith")
        canonical = unique_strings(ownership.get("canonical_capabilities"), f"{ownership_path}: canonical_capabilities", audit)
        forbidden = unique_strings(ownership.get("forbidden_duplicate_capabilities"), f"{ownership_path}: forbidden_duplicate_capabilities", audit)
        overlap = sorted(set(canonical) & set(forbidden))
        if overlap:
            audit.error(f"{ownership_path}: capabilities are both canonical and forbidden duplicates: {', '.join(overlap)}")
        module_model = ownership.get("module_model", {})
        if not isinstance(module_model, dict) or not isinstance(module_model.get("composition_root"), str):
            audit.error(f"{ownership_path}: module_model.composition_root is required")
        audit.note(f"Canonical ownership: {len(canonical)} capability owner(s); {len(forbidden)} forbidden duplicate capability label(s)")

    if isinstance(module_path, str) and module_path:
        validate_module_graph(root, module_path, audit)
    else:
        validate_module_graph(root, None, audit)

    error_ref = manifest.get("error_contract_reference")
    if not isinstance(error_ref, dict):
        audit.error("error_contract_reference must point to the portfolio-owned error contract")
    else:
        if error_ref.get("repository") != "Ivan-VHS/DAK":
            audit.error("The canonical error contract must remain owned by Ivan-VHS/DAK")
        if error_ref.get("path") != ".architecture/error-envelope.v1.schema.json":
            audit.error("Unexpected canonical error-envelope schema path")
        if not isinstance(error_ref.get("ref"), str) or not re.fullmatch(r"[0-9a-f]{40}", error_ref.get("ref", "")):
            audit.error("The canonical error contract reference must be pinned to a full commit SHA")

    api_path = manifest.get("api_registry")
    if isinstance(api_path, str):
        api = read_json(root, api_path, audit)
        if api is not None:
            if api.get("schema") != "ivhs.api-registry.v1" or api.get("repository") != expected_repo:
                audit.error(f"{api_path}: API registry schema or repository identity mismatch")
            roots = api.get("contract_roots", [])
            if not isinstance(roots, list):
                audit.error(f"{api_path}: contract_roots must be an array")
            else:
                count = 0
                for rel in roots:
                    folder = safe_path(root, rel, audit)
                    if folder and folder.is_dir():
                        count += sum(1 for p in folder.rglob("*") if p.is_file() and ".git" not in p.parts)
                    else:
                        audit.warn(f"API contract root is not present yet: {rel}")
                audit.note(f"API inventory: {count} file(s) under registered contract roots")

    error_path = manifest.get("error_catalog")
    if isinstance(error_path, str):
        errors = read_json(root, error_path, audit)
        if errors is not None:
            entries = errors.get("entries")
            if not isinstance(entries, list):
                audit.error(f"{error_path}: entries must be an array")
            else:
                codes = [entry.get("code") for entry in entries if isinstance(entry, dict)]
                if len(codes) != len(set(codes)):
                    audit.error(f"{error_path}: duplicate error codes")
                for code in codes:
                    if not isinstance(code, str) or not re.fullmatch(r"[A-Z]{2,8}-E[0-9]{4}", code):
                        audit.error(f"{error_path}: invalid stable error code {code!r}")
                audit.note(f"Stable diagnostic catalog: {len(codes)} code(s)")

    build_path = manifest.get("build_test_registry")
    if isinstance(build_path, str):
        build = read_json(root, build_path, audit)
        if build is not None:
            if build.get("schema") != "ivhs.build-test.v1" or build.get("repository") != expected_repo:
                audit.error(f"{build_path}: build/test registry schema or repository identity mismatch")
            workflow_dir = build.get("workflow_dir", ".github/workflows")
            folder = safe_path(root, workflow_dir, audit)
            if not folder or not folder.is_dir():
                audit.error(f"{build_path}: workflow directory is missing: {workflow_dir}")
            else:
                workflows = sum(1 for p in folder.glob("*.yml")) + sum(1 for p in folder.glob("*.yaml"))
                audit.note(f"CI workflow inventory: {workflows} workflow file(s)")
            detected = [name for name in ROOT_MANIFESTS if (root / name).is_file()]
            audit.note("Detected build manifests: " + (", ".join(detected) if detected else "none at repository root"))

    audit_exact_duplicates(root, audit)

    print(f"Portfolio architecture audit: {expected_repo}")
    for line in audit.notes:
        print(f"INFO: {line}")
    for line in audit.warnings:
        print(f"WARNING: {line}")
    for line in audit.errors:
        print(f"ERROR: {line}")
    print(f"Result: {len(audit.errors)} error(s), {len(audit.warnings)} warning(s)")
    return 1 if audit.errors else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", default=".architecture/portfolio-spine.v1.json")
    parser.add_argument("--repo", default="", help="Expected owner/repository identity")
    args = parser.parse_args()
    root = Path.cwd().resolve()
    expected_repo = args.repo or ""
    if not expected_repo:
        audit = Audit()
        manifest = read_json(root, args.manifest, audit)
        if manifest is None or not isinstance(manifest.get("repository"), str):
            print("ERROR: pass --repo or declare repository in the manifest", file=sys.stderr)
            return 2
        expected_repo = manifest["repository"]
    return validate(root, args.manifest, expected_repo)


if __name__ == "__main__":
    raise SystemExit(main())
