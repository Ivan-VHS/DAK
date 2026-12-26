#!/usr/bin/env python3
"""Read-only integrity audit for DAK's project graph and source federation."""
from __future__ import annotations

import argparse
import html
import json
import re
import sys
from dataclasses import asdict, dataclass
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
ATLAS_PATH = "project-atlas/atlas.json"
FEDERATION_PATH = "federation/repositories.v4.json"
SCHEMA = "dak.system-lens.v1"
MAX_JSON_BYTES = 2 * 1024 * 1024
EXPECTED_REPOSITORY = "Ivan-VHS/DAK"


@dataclass(frozen=True)
class Check:
    id: str
    status: str
    title: str
    detail: str
    evidence: tuple[str, ...] = ()

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def safe_repo_path(root: Path, raw: Any) -> Path | None:
    """Resolve a manifest path and reject traversal or symlink escapes."""
    if not isinstance(raw, str) or not raw.strip() or "\\" in raw:
        return None
    relative = PurePosixPath(raw)
    if relative.is_absolute() or not relative.parts or ".." in relative.parts:
        return None
    base = root.resolve()
    candidate = (base / Path(*relative.parts)).resolve()
    return candidate if candidate == base or base in candidate.parents else None


def read_json(root: Path, relative: str) -> tuple[dict[str, Any] | None, str | None]:
    path = safe_repo_path(root, relative)
    if path is None:
        return None, f"unsafe repository path: {relative}"
    try:
        if path.stat().st_size > MAX_JSON_BYTES:
            return None, f"{relative} exceeds the 2 MiB safety limit"
        value = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError:
        return None, f"{relative} is missing"
    except (OSError, UnicodeError) as error:
        return None, f"cannot read {relative}: {error}"
    except json.JSONDecodeError as error:
        return None, f"invalid JSON in {relative}: {error}"
    if not isinstance(value, dict):
        return None, f"{relative} must contain a JSON object"
    return value, None


def section_items(data: dict[str, Any], section: str) -> list[Any]:
    value = data.get(section, [])
    return value if isinstance(value, list) else []


def validate_atlas(data: Any, root: Path) -> list[str]:
    """Validate Atlas structure, unique module IDs and safe existing references."""
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["atlas root must be a JSON object"]
    if data.get("schema") != "project-atlas.v1" or data.get("version") != 1:
        errors.append("atlas schema/version must be project-atlas.v1 / 1")

    repository = data.get("repository")
    if not isinstance(repository, dict):
        errors.append("repository must be an object")
    else:
        if repository.get("name") != "DAK":
            errors.append("repository.name must be DAK")
        if repository.get("full_name") != EXPECTED_REPOSITORY:
            errors.append(f"repository.full_name must be {EXPECTED_REPOSITORY}")
        for field in ("kind", "subtitle"):
            if not isinstance(repository.get(field), str) or not repository[field].strip():
                errors.append(f"repository.{field} must be non-empty text")
    if not isinstance(data.get("summary"), str) or not data["summary"].strip():
        errors.append("summary must be non-empty text")

    sections = ("flow", "modules", "sources", "verification", "boundaries", "ecosystem")
    for section in sections:
        if not isinstance(data.get(section), list) or not data[section]:
            errors.append(f"{section} must be a non-empty array")

    for section in ("modules", "sources"):
        values = data.get(section)
        if not isinstance(values, list):
            continue
        seen: set[str] = set()
        for index, item in enumerate(values):
            label = f"{section}[{index}]"
            if not isinstance(item, dict):
                errors.append(f"{label} must be an object")
                continue
            if section == "modules":
                item_id = item.get("id")
                if not isinstance(item_id, str) or not item_id.strip():
                    errors.append(f"{label}.id must be non-empty text")
                elif item_id in seen:
                    errors.append(f"duplicate module id: {item_id}")
                else:
                    seen.add(item_id)
            path = safe_repo_path(root, item.get("path"))
            if path is None:
                errors.append(f"{label} has an unsafe or invalid path: {item.get('path')!r}")
            elif not path.exists():
                errors.append(f"{label} references a missing path: {item.get('path')}")

    for index, item in enumerate(section_items(data, "flow")):
        if not isinstance(item, dict) or any(
            not isinstance(item.get(key), str) or not item[key].strip()
            for key in ("label", "detail")
        ):
            errors.append(f"flow[{index}] needs non-empty label and detail")

    for section, fields in (
        ("verification", ("label", "command")),
        ("boundaries", ("title", "detail")),
    ):
        for index, item in enumerate(section_items(data, section)):
            if not isinstance(item, dict) or any(
                not isinstance(item.get(key), str) or not item[key].strip()
                for key in fields
            ):
                errors.append(f"{section}[{index}] needs non-empty {', '.join(fields)}")

    owner_repo = re.compile(r"^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$")
    for index, item in enumerate(section_items(data, "ecosystem")):
        if not isinstance(item, dict):
            errors.append(f"ecosystem[{index}] must be an object")
            continue
        for key in ("name", "role"):
            if not isinstance(item.get(key), str) or not item[key].strip():
                errors.append(f"ecosystem[{index}].{key} must be non-empty text")
        if not owner_repo.fullmatch(str(item.get("full_name", ""))):
            errors.append(f"ecosystem[{index}].full_name must use owner/repository form")
    return errors


def validate_cmake_contract(contents: str) -> list[str]:
    """Check the declared native C11 baseline without compiling anything."""
    requirements = {
        "CMAKE_C_STANDARD 11": r"\bCMAKE_C_STANDARD\s+11\b",
        "CMAKE_C_STANDARD_REQUIRED ON": r"\bCMAKE_C_STANDARD_REQUIRED\s+ON\b",
        "CMAKE_C_EXTENSIONS OFF": r"\bCMAKE_C_EXTENSIONS\s+OFF\b",
    }
    errors = [f"CMake is missing {name}" for name, pattern in requirements.items()
              if not re.search(pattern, contents, flags=re.IGNORECASE)]
    targets = re.findall(
        r"add_library\s*\(\s*[A-Za-z0-9_.+-]+\s+"
        r"(?:STATIC|SHARED|MODULE|OBJECT|INTERFACE)\b",
        contents,
        flags=re.IGNORECASE,
    )
    if not targets:
        errors.append("CMake declares no explicit library targets")
    return errors


def federation_errors(data: dict[str, Any]) -> list[str]:
    """Use the source-federation tool's canonical registry policy."""
    root_text = str(ROOT)
    if root_text not in sys.path:
        sys.path.insert(0, root_text)
    try:
        from tools.federate_repositories import validate_manifest
    except ImportError as error:
        return [f"cannot load federation validator: {error}"]
    return list(validate_manifest(data))


def atlas_html_missing(data: dict[str, Any], html_path: Path) -> list[str]:
    if not html_path.is_file():
        return ["PROJECT_ATLAS.html is missing"]
    try:
        rendered = html_path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        return [f"cannot read PROJECT_ATLAS.html: {error}"]

    required: list[str] = []
    repository = data.get("repository", {})
    required.extend(str(repository.get(key, "")) for key in ("name", "full_name", "subtitle"))
    required.append(str(data.get("summary", "")))
    fields = {
        "flow": ("label", "detail"),
        "modules": ("title", "layer", "description", "path"),
        "sources": ("label", "path", "kind", "note"),
        "verification": ("label", "command", "scope"),
        "boundaries": ("title", "detail"),
        "ecosystem": ("name", "full_name", "role"),
    }
    for section, keys in fields.items():
        for item in section_items(data, section):
            for key in keys:
                if key in item:
                    required.append(str(item[key]))
    return [value for value in required
            if value and html.escape(value, quote=True) not in rendered]


def build_report(root: Path = ROOT) -> dict[str, Any]:
    """Build a deterministic report; this function never writes or executes code."""
    root = root.resolve()
    checks: list[Check] = []

    core = ("README.md", "ARCHITECTURE.md", "CMakeLists.txt")
    missing = [path for path in core if not (root / path).is_file()]
    checks.append(Check(
        "core-files", "FAIL" if missing else "PASS", "Core project files",
        "Required overview, architecture and native build files are present."
        if not missing else "Required project files are missing.",
        tuple(missing or core),
    ))

    atlas, error = read_json(root, ATLAS_PATH)
    if error:
        checks.append(Check("project-atlas", "FAIL", "Project Atlas", error))
    else:
        problems = validate_atlas(atlas, root)
        if problems:
            checks.append(Check("project-atlas", "FAIL", "Project Atlas",
                                f"{len(problems)} contract violation(s) found.", tuple(problems[:12])))
        else:
            checks.append(Check(
                "project-atlas", "PASS", "Project Atlas",
                f"Schema valid; {len(atlas['modules'])} modules and {len(atlas['sources'])} source references resolve.",
            ))
        missing_html = atlas_html_missing(atlas, root / "PROJECT_ATLAS.html")
        if missing_html:
            checks.append(Check(
                "atlas-render", "WARN", "Generated Atlas",
                "Committed HTML may be stale; rebuild it from project-atlas/atlas.json.",
                tuple(f"missing rendered content: {item[:100]}" for item in missing_html[:8]),
            ))
        else:
            checks.append(Check("atlas-render", "PASS", "Generated Atlas",
                                "Committed HTML contains the current manifest content."))

    registry, error = read_json(root, FEDERATION_PATH)
    if error:
        checks.append(Check("source-federation", "FAIL", "Source federation", error))
    else:
        problems = federation_errors(registry)
        entries = registry.get("repositories", [])
        if isinstance(entries, list):
            for item in entries:
                if not isinstance(item, dict):
                    continue
                path = safe_repo_path(root, item.get("path"))
                if path is None or not path.is_dir():
                    problems.append(f"materialized source tree is missing: {item.get('path')}")
        if problems:
            checks.append(Check("source-federation", "FAIL", "Source federation",
                                f"{len(problems)} registry/materialization issue(s) found.",
                                tuple(problems[:12])))
        else:
            checks.append(Check(
                "source-federation", "PASS", "Source federation",
                f"All {len(entries)} pinned source trees are registered and materialized.",
            ))

    try:
        cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        cmake = ""
        problems = [f"cannot read CMakeLists.txt: {error}"]
    else:
        problems = validate_cmake_contract(cmake)
    if problems:
        checks.append(Check("native-build", "FAIL", "Native build contract",
                            f"{len(problems)} CMake contract issue(s) found.", tuple(problems)))
    else:
        count = len(re.findall(
            r"add_library\s*\(\s*[A-Za-z0-9_.+-]+\s+(?:STATIC|SHARED|MODULE|OBJECT|INTERFACE)\b",
            cmake,
            flags=re.IGNORECASE,
        ))
        checks.append(Check("native-build", "PASS", "Native build contract",
                            f"C11 baseline is explicit; {count} library targets are declared."))

    required_lens = ("tools/dak_system_lens.py", "docs/DAK_SYSTEM_LENS.md", "docs/REPO_MAP.md")
    missing_lens = [path for path in required_lens if not (root / path).is_file()]
    if missing_lens:
        checks.append(Check("system-lens", "FAIL", "System Lens integration",
                            "The tool or companion documentation is missing.", tuple(missing_lens)))
    else:
        try:
            readme = (root / "README.md").read_text(encoding="utf-8")
        except (OSError, UnicodeError):
            readme = ""
        if "DAK System Lens" not in readme or "tools/dak_system_lens.py" not in readme:
            checks.append(Check("system-lens", "WARN", "System Lens integration",
                                "The tool exists but is not discoverable from README.md."))
        else:
            checks.append(Check("system-lens", "PASS", "System Lens integration",
                                "CLI and repository map are present and discoverable."))

    summary = {key: sum(item.status == key.upper() for item in checks)
               for key in ("pass", "warn", "fail")}
    return {
        "schema": SCHEMA,
        "repository": EXPECTED_REPOSITORY,
        "summary": summary,
        "checks": [item.to_dict() for item in checks],
    }


def format_text(report: dict[str, Any]) -> str:
    summary = report["summary"]
    lines = ["DAK SYSTEM LENS", f"{report['repository']} · {report['schema']}", ""]
    for item in report["checks"]:
        lines.append(f"[{item['status']:<4}] {item['title']}: {item['detail']}")
        lines.extend(f"       - {entry}" for entry in item.get("evidence", []))
    lines.extend(("", f"RESULT  {summary['pass']} passed · {summary['warn']} warnings · {summary['fail']} failed"))
    return "\n".join(lines)


def format_markdown(report: dict[str, Any]) -> str:
    summary = report["summary"]
    lines = [
        "# DAK System Lens", "",
        f"Repository: `{report['repository']}`", "",
        f"**{summary['pass']} passed · {summary['warn']} warnings · {summary['fail']} failed**", "",
        "| Status | Check | Result |", "|---|---|---|",
    ]
    for item in report["checks"]:
        lines.append(f"| {item['status']} | {item['title']} | {item['detail']} |")
        lines.extend(f"|  | Evidence | {entry} |" for entry in item.get("evidence", []))
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Read-only DAK audit across Project Atlas, source federation and CMake contracts."
    )
    parser.add_argument("--format", choices=("text", "json", "markdown"), default="text")
    parser.add_argument("--strict", action="store_true",
                        help="return non-zero for warnings as well as failures")
    args = parser.parse_args(argv)

    report = build_report()
    if args.format == "json":
        print(json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True))
    elif args.format == "markdown":
        print(format_markdown(report))
    else:
        print(format_text(report))

    if report["summary"]["fail"]:
        return 1
    if args.strict and report["summary"]["warn"]:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
