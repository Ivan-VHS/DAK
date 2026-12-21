#!/usr/bin/env python3
"""Static, repository-wide inventory for the Ivan-VHS modular-monolith programme.

Uses only the Python standard library. Symbol extraction is heuristic (not an AST
parser); all findings retain paths and line numbers for human verification.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

LANGUAGES = {
    ".c": "c", ".h": "c", ".cc": "cpp", ".cpp": "cpp", ".cxx": "cpp",
    ".hpp": "cpp", ".hh": "cpp", ".s": "assembly", ".asm": "assembly",
    ".py": "python", ".pyi": "python", ".rs": "rust", ".go": "go",
    ".cs": "csharp", ".js": "javascript", ".mjs": "javascript",
    ".cjs": "javascript", ".ts": "typescript", ".tsx": "typescript",
    ".jsx": "javascript", ".swift": "swift", ".kt": "kotlin",
    ".php": "php", ".rb": "ruby", ".rpr": "reaper", ".ka": "reaper",
    ".sh": "shell", ".bash": "shell",
}
SOURCE_EXTS = set(LANGUAGES)
IGNORE_DIRS = {".git", "build", "dist", "node_modules", ".venv", "venv", "target"}
COMMON_SYMBOLS = {
    "main", "init", "run", "test", "new", "drop", "clone", "default",
    "build", "create", "open", "close", "start", "stop", "get", "set",
    "handle", "update", "load", "save", "parse", "print", "apply",
}
PATTERNS = {
    "python": re.compile(r"(?m)^[ \t]*(?:async[ \t]+)?def[ \t]+([A-Za-z_]\w*)[ \t]*\("),
    "rust": re.compile(r"(?m)^[ \t]*(?:(?:pub(?:\([^)]*\))?|async|unsafe|extern)\s+)*fn\s+([A-Za-z_]\w*)[ \t]*[<(]"),
    "go": re.compile(r"(?m)^[ \t]*func[ \t]+(?:\([^)]*\)[ \t]*)?([A-Za-z_]\w*)[ \t]*\("),
    "javascript": re.compile(r"(?m)^[ \t]*(?:(?:export|default|async)\s+)*(?:function\*?\s+([A-Za-z_$][\w$]*)|(?:const|let|var)\s+([A-Za-z_$][\w$]*)\s*=\s*(?:async\s*)?(?:function\b|\([^;\n]*\)\s*=>|[A-Za-z_$][\w$]*\s*=>))"),
    "csharp": re.compile(r"(?m)^[ \t]*(?:(?:public|private|protected|internal|static|virtual|override|async|sealed|unsafe|extern|new|partial)\s+)*(?:[\w:<>,?.\[\]]+[ \t*&]+)+([A-Za-z_]\w*)[ \t]*\([^;{}]*\)[ \t]*(?:where[^{]+)?\{"),
    "c": re.compile(r"(?m)^[ \t]*(?:(?:static|inline|extern|const|volatile|unsigned|signed|struct|enum|union)\s+)*(?:[\w:]+[ \t*&]+)+([A-Za-z_]\w*)[ \t]*\([^;{}]*\)[ \t]*(?:const[ \t]*)?(?:noexcept[ \t]*)?\{"),
    "cpp": re.compile(r"(?m)^[ \t]*(?:(?:static|inline|extern|const|volatile|unsigned|signed|virtual|constexpr|friend|explicit|override|final)\s+)*(?:[\w:<>,]+[ \t*&]+)+([A-Za-z_]\w*)[ \t]*\([^;{}]*\)[ \t]*(?:const[ \t]*)?(?:noexcept[ \t]*)?\{"),
    "swift": re.compile(r"(?m)^[ \t]*(?:(?:public|private|internal|static|class|override|mutating|nonmutating|final)\s+)*func\s+([A-Za-z_]\w*)[ \t]*[<(]"),
    "kotlin": re.compile(r"(?m)^[ \t]*(?:(?:public|private|internal|protected|inline|suspend|tailrec|operator|override)\s+)*fun\s+(?:<[^>]+>\s*)?([A-Za-z_]\w*)[ \t]*[<(]"),
    "php": re.compile(r"(?m)^[ \t]*(?:(?:public|private|protected|static|final|abstract)\s+)*function\s+&?[A-Za-z_]\w*[ \t]*\("),
    "ruby": re.compile(r"(?m)^[ \t]*def[ \t]+([A-Za-z_]\w*[!?=]?)"),
    "shell": re.compile(r"(?m)^[ \t]*(?:function[ \t]+)?([A-Za-z_]\w*)[ \t]*\(\)[ \t]*\{"),
    "reaper": re.compile(r"(?m)^[ \t]*(?:fn|function|def)[ \t]+([A-Za-z_]\w*)[ \t]*\("),
}
IMPORT_PATTERNS = [
    ("python-import", re.compile(r"(?m)^[ \t]*(?:from[ \t]+([.\w]+)[ \t]+import|import[ \t]+([.\w]+))")),
    ("js-import", re.compile(r"""(?m)^[ \t]*import(?:[^;\n]*?\sfrom\s*)?["']([^"']+)["']|(?:require|import)\(["']([^"']+)["']\)""")),
    ("c-include", re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*"([^"]+)"')),
    ("rust-use", re.compile(r"(?m)^[ \t]*(?:pub[ \t]+)?(?:use|mod)[ \t]+([A-Za-z_][\w:]*)")),
    ("go-import", re.compile(r'(?m)^[ \t]*import[ \t]*(?:\([^)]*\)|"([^"]+)")')),
    ("reaper-import", re.compile(r"(?m)^[ \t]*(?:import|use|include)[ \t]+([A-Za-z0-9_./:-]+)")),
]
MANIFESTS = {
    "package.json", "Cargo.toml", "go.mod", "pyproject.toml", "requirements.txt",
    "Pipfile", "pom.xml", "build.gradle", "build.gradle.kts", "Directory.Build.props",
    "packages.config", "Gemfile", "Package.swift",
}

def category(path: str) -> str:
    p = path.lower()
    if p.startswith((".github/", ".forgejo/")):
        return "ci-and-governance"
    if re.search(r"(^|/)(tests?|testdata|fixtures|conformance)(/|$)", p):
        return "tests-and-conformance"
    if re.search(r"(^|/)(docs?|documentation|research|book|site)(/|$)", p) or p.endswith(".md"):
        return "documentation"
    if re.search(r"(^|/)(schemas?|contracts?|manifests?|\.architecture|\.ecosystem)(/|$)", p) or p.endswith(".schema.json"):
        return "contracts-and-schemas"
    if re.search(r"(^|/)(third_party|vendor|vendored|external|upstream)(/|$)"):
        return "vendored"
    if re.search(r"(^|/)(assets?|images?|fonts?|icons?)(/|$)"):
        return "assets"
    if re.search(r"(^|/)(scripts?|tools?|cmake|build|packaging|distribution)(/|$)"):
        return "tooling"
    suffix = Path(path).suffix.lower()
    if suffix in SOURCE_EXTS:
        return "source"
    if suffix in {".json", ".yml", ".yaml", ".toml", ".ini", ".xml", ".sql"}:
        return "configuration-and-data"
    return "other"

def component(path: str) -> str:
    parts = path.split("/")
    if parts[0].startswith("."):
        return "/".join(parts[:2]) if len(parts) > 1 else parts[0]
    return parts[0]

def tracked_files(repo: Path) -> list[str]:
    try:
        result = subprocess.run(
            ["git", "-C", str(repo), "ls-files", "-z"],
            check=True, capture_output=True,
        )
        return sorted(x.decode("utf-8", "replace") for x in result.stdout.split(b"\0") if x)
    except (OSError, subprocess.CalledProcessError):
        values = []
        for current, dirs, files in os.walk(repo):
            dirs[:] = [d for d in dirs if d not in IGNORE_DIRS]
            for name in files:
                values.append((Path(current) / name).relative_to(repo).as_posix())
        return sorted(values)

def extract_symbols(text: str, language: str, path: str) -> list[dict[str, Any]]:
    pattern = PATTERNS.get(language)
    if not pattern:
        return []
    symbols = []
    for match in pattern.finditer(text):
        name = next((g for g in match.groups() if g), None)
        if not name or name in {"if", "for", "while", "switch", "catch", "return", "sizeof"}:
            continue
        line = text.count("\n", 0, match.start()) + 1
        signature = text[match.start():text.find("\n", match.start())].strip()[:240]
        symbols.append({"name": name, "path": path, "line": line, "language": language, "signature_hint": signature})
    if language == "php":
        for match in PATTERNS["php"].finditer(text):
            name_match = re.search(r"function\s+&?([A-Za-z_]\w*)", match.group(0))
            if name_match:
                line = text.count("\n", 0, match.start()) + 1
                symbols.append({"name": name_match.group(1), "path": path, "line": line, "language": language, "signature_hint": match.group(0).strip()[:240]})
    return symbols

def dependencies_for(text: str, path: str) -> list[dict[str, Any]]:
    result = []
    for kind, pattern in IMPORT_PATTERNS:
        if kind == "go-import":
            for match in pattern.finditer(text):
                target = match.group(1)
                if target:
                    result.append({"kind": kind, "target": target, "line": text.count("\n", 0, match.start()) + 1})
            continue
        for match in pattern.finditer(text):
            target = next((g for g in match.groups() if g), None)
            if target:
                result.append({"kind": kind, "target": target, "line": text.count("\n", 0, match.start()) + 1})
    if Path(path).name == "CMakeLists.txt":
        for pattern, kind in [
            (r"add_subdirectory\s*\(\s*([^) \t]+)", "cmake-subdirectory"),
            (r"target_link_libraries\s*\(\s*([A-Za-z0-9_.+-]+)\s+([^)\n]+)", "cmake-target-link"),
            (r"find_package\s*\(\s*([A-Za-z0-9_.+-]+)", "cmake-find-package"),
        ]:
            for match in re.finditer(pattern, text, re.I):
                target = " ".join(match.groups())
                result.append({"kind": kind, "target": target[:300], "line": text.count("\n", 0, match.start()) + 1})
    return result

def external_dependencies(path: str, text: str) -> list[dict[str, Any]]:
    name = Path(path).name
    found = []
    if name == "package.json":
        try:
            data = json.loads(text)
            for field in ("dependencies", "devDependencies", "optionalDependencies", "peerDependencies"):
                for package, version in (data.get(field) or {}).items():
                    found.append({"manifest": path, "ecosystem": "npm", "name": package, "constraint": str(version), "scope": field})
        except (json.JSONDecodeError, AttributeError):
            pass
    elif name == "Cargo.toml":
        section = ""
        for line in text.splitlines():
            m = re.match(r"\s*\[([^\]]+)\]", line)
            if m:
                section = m.group(1)
                continue
            m = re.match(r'\s*([A-Za-z0-9_-]+)\s*=\s*(.+)', line)
            if m and ("dependencies" in section or section.startswith("workspace")):
                found.append({"manifest": path, "ecosystem": "cargo", "name": m.group(1), "constraint": m.group(2).strip()[:160], "scope": section})
    elif name == "go.mod":
        for line in text.splitlines():
            m = re.match(r"\s*([A-Za-z0-9_.~/-]+)\s+(v[0-9][^\s]+)", line)
            if m:
                found.append({"manifest": path, "ecosystem": "go", "name": m.group(1), "constraint": m.group(2), "scope": "module"})
    elif name == "requirements.txt":
        for line in text.splitlines():
            value = line.split("#", 1)[0].strip()
            m = re.match(r"([A-Za-z0-9_.-]+)\s*(.*)", value)
            if m:
                found.append({"manifest": path, "ecosystem": "python", "name": m.group(1), "constraint": m.group(2).strip()[:120], "scope": "requirements"})
    elif name == "pyproject.toml":
        in_deps = False
        for line in text.splitlines():
            if re.match(r"\s*\[.*dependencies.*\]", line):
                in_deps = True
            elif re.match(r"\s*\[", line):
                in_deps = False
            m = re.match(r'\s*"?([A-Za-z0-9_.-]+)"?\s*=\s*["\[]([^"\]]*)', line)
            if in_deps and m:
                found.append({"manifest": path, "ecosystem": "python", "name": m.group(1), "constraint": m.group(2)[:120], "scope": "dependencies"})
    elif name.endswith(".csproj") or name.endswith(".props"):
        for match in re.finditer(r'<(PackageReference|ProjectReference)\b[^>]*(?:Include|Update)="([^"]+)"[^>]*(?:Version="([^"]+)")?', text):
            found.append({"manifest": path, "ecosystem": "nuget-or-project", "name": match.group(2), "constraint": match.group(3) or "", "scope": match.group(1)})
    return found

def resolve_module(target: str, known: set[str]) -> str | None:
    clean = target.strip().strip(".").replace("::", ".").replace("/", ".")
    head = clean.split(".")[0] if clean else ""
    return head if head in known else None

def find_cycles(graph: dict[str, set[str]]) -> list[list[str]]:
    state: dict[str, int] = {}
    stack: list[str] = []
    cycles: list[list[str]] = []
    seen: set[tuple[str, ...]] = set()
    def visit(node: str) -> None:
        state[node] = 1
        stack.append(node)
        for nxt in sorted(graph.get(node, set())):
            if nxt not in graph:
                continue
            if state.get(nxt, 0) == 0:
                visit(nxt)
            elif state.get(nxt) == 1:
                cycle = stack[stack.index(nxt):] + [nxt]
                key = tuple(cycle)
                if key not in seen:
                    seen.add(key)
                    cycles.append(cycle)
        stack.pop()
        state[node] = 2
    for node in sorted(graph):
        if state.get(node, 0) == 0:
            visit(node)
    return cycles

def scan_repo(repo: Path) -> dict[str, Any]:
    name = repo.name
    paths = tracked_files(repo)
    files: list[dict[str, Any]] = []
    symbols: list[dict[str, Any]] = []
    dep_refs: list[dict[str, Any]] = []
    packages: list[dict[str, Any]] = []
    by_hash: dict[str, list[str]] = collections.defaultdict(list)
    modules = {component(p) for p in paths}
    graph: dict[str, set[str]] = {m: set() for m in modules}
    source_count = 0
    for relative in paths:
        full = repo / relative
        if not full.is_file() or full.is_symlink():
            continue
        raw = full.read_bytes()
        sha = hashlib.sha256(raw).hexdigest()
        suffix = full.suffix.lower()
        language = LANGUAGES.get(suffix, "unknown")
        item = {
            "path": relative, "sha256": sha, "size_bytes": len(raw),
            "language": language, "category": category(relative),
            "component": component(relative),
        }
        files.append(item)
        by_hash[sha].append(relative)
        if suffix in SOURCE_EXTS:
            source_count += 1
            try:
                source_text = raw.decode("utf-8")
            except UnicodeDecodeError:
                continue
            found = extract_symbols(source_text, language, relative)
            symbols.extend(found)
            for dep in dependencies_for(source_text, relative):
                source_module = component(relative)
                target_module = resolve_module(dep["target"], modules)
                record = {"source_file": relative, "source_component": source_module, **dep, "resolved_component": target_module}
                dep_refs.append(record)
                if target_module and target_module != source_module:
                    graph[source_module].add(target_module)
        if full.name in MANIFESTS or full.name.endswith(".csproj") or full.name.endswith(".props"):
            try:
                packages.extend(external_dependencies(relative, raw.decode("utf-8")))
            except UnicodeDecodeError:
                pass
    exact_duplicates = [
        {"sha256": sha, "paths": sorted(items)}
        for sha, items in by_hash.items() if len(items) > 1
    ]
    symbol_groups: dict[tuple[str, str], list[dict[str, Any]]] = collections.defaultdict(list)
    for symbol in symbols:
        symbol_groups[(symbol["language"], symbol["name"])].append(symbol)
    duplicate_symbols = []
    for (language, symbol), occurrences in sorted(symbol_groups.items()):
        unique_files = sorted({x["path"] for x in occurrences})
        if len(unique_files) > 1 and symbol not in COMMON_SYMBOLS:
            duplicate_symbols.append({"language": language, "symbol": symbol, "occurrences": occurrences})
    return {
        "repository": f"Ivan-VHS/{name}",
        "directory_name": name,
        "tracked_file_count": len(files),
        "total_bytes": sum(x["size_bytes"] for x in files),
        "source_file_count": source_count,
        "function_symbol_count": len(symbols),
        "dependency_reference_count": len(dep_refs),
        "declared_external_dependency_count": len(packages),
        "files": files,
        "function_symbols": symbols,
        "dependency_references": dep_refs,
        "declared_external_dependencies": packages,
        "exact_duplicate_files": exact_duplicates,
        "duplicate_function_name_candidates": duplicate_symbols,
        "module_graph": {k: sorted(v) for k, v in sorted(graph.items())},
        "module_cycles": find_cycles(graph),
        "symbol_extraction_method": "language-aware regular-expression heuristics; not a compiler AST; verify before refactoring",
    }

def validate_bindings(results: list[dict[str, Any]]) -> list[str]:
    issues: list[str] = []
    repo_names = {r["repository"] for r in results}
    owners: dict[str, str] = {}
    for result in results:
        base = Path(result["root"])
        binding_path = base / ".architecture/monolith-binding.v1.json"
        if not binding_path.is_file():
            issues.append(f"{result['repository']}: missing .architecture/monolith-binding.v1.json")
            continue
        try:
            data = json.loads(binding_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            issues.append(f"{result['repository']}: invalid binding JSON: {exc}")
            continue
        required = {
            "schema", "version", "repository", "standard", "architecture_style",
            "portfolio_role", "canonical_capabilities", "forbidden_duplicate_capabilities",
            "module_model", "runtime_boundaries", "integration_contracts", "migration_gates", "status",
        }
        missing = sorted(required - set(data)) if isinstance(data, dict) else sorted(required)
        if missing:
            issues.append(f"{result['repository']}: binding missing fields {', '.join(missing)}")
            continue
        if data.get("schema") != "ivhs.monolith-binding.v1" or data.get("version") != "1.0.0":
            issues.append(f"{result['repository']}: unsupported binding schema/version")
        if data.get("architecture_style") != "modular-monolith":
            issues.append(f"{result['repository']}: architecture_style must be modular-monolith")
        for capability in data.get("canonical_capabilities", []):
            prior = owners.get(capability)
            if prior and prior != result["repository"]:
                issues.append(f"capability {capability!r} has multiple canonical owners: {prior}, {result['repository']}")
            owners[capability] = result["repository"]
        for integration in data.get("integration_contracts", []):
            peer = integration.get("peer")
            if peer and peer not in repo_names:
                issues.append(f"{result['repository']}: integration peer {peer} is not checked out")
    return issues

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, help="Directory containing one child checkout per repository")
    parser.add_argument("--output", required=True, help="Directory for JSON and Markdown reports")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    repos = sorted(p for p in root.iterdir() if p.is_dir() and not p.name.startswith("."))
    results = []
    for repo in repos:
        scanned = scan_repo(repo)
        scanned["root"] = str(repo)
        results.append(scanned)
        (output / f"{repo.name}.inventory.v1.json").write_text(
            json.dumps(scanned, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
    by_hash: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    by_symbol: dict[tuple[str, str], list[dict[str, Any]]] = collections.defaultdict(list)
    for result in results:
        for item in result["files"]:
            by_hash[item["sha256"]].append({"repository": result["repository"], "path": item["path"], "size_bytes": item["size_bytes"], "category": item["category"]})
        for symbol in result["function_symbols"]:
            by_symbol[(symbol["language"], symbol["name"])].append({"repository": result["repository"], **symbol})
    cross_file_duplicates = [
        {"sha256": sha, "occurrences": occurrences}
        for sha, occurrences in by_hash.items()
        if len({x["repository"] for x in occurrences}) > 1
    ]
    cross_symbol_candidates = [
        {"language": key[0], "symbol": key[1], "occurrences": occurrences}
        for key, occurrences in by_symbol.items()
        if len({x["repository"] for x in occurrences}) > 1 and key[1] not in COMMON_SYMBOLS
    ]
    binding_issues = validate_bindings(results)
    summary = {
        "schema": "ivhs.portfolio-static-audit.v1",
        "version": "1.0.0",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "repository_count": len(results),
        "tracked_file_count": sum(r["tracked_file_count"] for r in results),
        "total_bytes": sum(r["total_bytes"] for r in results),
        "source_file_count": sum(r["source_file_count"] for r in results),
        "function_symbol_count": sum(r["function_symbol_count"] for r in results),
        "dependency_reference_count": sum(r["dependency_reference_count"] for r in results),
        "declared_external_dependency_count": sum(r["declared_external_dependency_count"] for r in results),
        "cross_repository_exact_duplicate_groups": len(cross_file_duplicates),
        "cross_repository_function_name_candidates": len(cross_symbol_candidates),
        "binding_issues": binding_issues,
        "repositories": [{k: v for k, v in r.items() if k not in {"files", "function_symbols", "dependency_references", "declared_external_dependencies", "exact_duplicate_files", "duplicate_function_name_candidates", "module_graph", "module_cycles", "root"}} for r in results],
        "cross_repository_exact_duplicates": cross_file_duplicates,
        "cross_repository_function_name_candidates_detail": cross_symbol_candidates,
        "repository_reports": [f"{r['directory_name']}.inventory.v1.json" for r in results],
        "disclaimer": "Static inventory only. Name collisions and identical files are candidates, not proof of equivalent behavior or safe deletion. Function extraction is heuristic and must be corroborated with language-native parsers and tests.",
    }
    (output / "portfolio-audit.v1.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    lines = [
        "# Ivan-VHS portfolio static audit",
        "",
        f"- Generated: {summary['generated_at']}",
        f"- Repositories: {summary['repository_count']}",
        f"- Tracked files: {summary['tracked_file_count']}",
        f"- Source files: {summary['source_file_count']}",
        f"- Function-symbol candidates extracted: {summary['function_symbol_count']}",
        f"- Dependency references: {summary['dependency_reference_count']}",
        f"- Declared package dependencies: {summary['declared_external_dependency_count']}",
        f"- Cross-repository exact duplicate groups: {summary['cross_repository_exact_duplicate_groups']}",
        f"- Cross-repository duplicate function-name candidates: {summary['cross_repository_function_name_candidates']}",
        f"- Binding/ownership issues: {len(binding_issues)}",
        "",
        "| Repository | Files | Source | Symbols | Dependency refs | Package deps | Exact duplicates | Symbol candidates | Module cycles |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---:|",
    ]
    for r in results:
        lines.append(
            f"| {r['repository']} | {r['tracked_file_count']} | {r['source_file_count']} | {r['function_symbol_count']} | {r['dependency_reference_count']} | {r['declared_external_dependency_count']} | {len(r['exact_duplicate_files'])} | {len(r['duplicate_function_name_candidates'])} | {len(r['module_cycles'])} |"
        )
    lines += ["", "## Binding issues", ""]
    lines += [f"- {issue}" for issue in binding_issues] or ["- None detected."]
    lines += [
        "",
        "## Safety notes",
        "",
        "Exact file hashes prove byte identity, not interchangeable ownership. Duplicate function names are review candidates, not proven duplicate implementations. Module dependency cycles are heuristic because component resolution is path-based.",
        "",
        "No files are deleted or rewritten by this scanner. Use the inventories and test evidence to plan reviewed migrations.",
    ]
    (output / "portfolio-audit.v1.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Scanned {len(results)} repositories, {summary['tracked_file_count']} files, {summary['function_symbol_count']} function-like symbols.")
    print(f"Cross-repository exact duplicates: {len(cross_file_duplicates)}; binding issues: {len(binding_issues)}.")
    return 1 if binding_issues else 0

if __name__ == "__main__":
    raise SystemExit(main())
