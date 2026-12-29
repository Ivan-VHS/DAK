#!/usr/bin/env python3
"""Release-readiness audit for Pytyliki.

The audit is read-only: it never edits project files, invokes a shell, downloads
dependencies, or guesses that a configured tool is installed. It emits stable
findings so local development and CI can apply the same release gate.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import sys
try:
    import tomllib
except ModuleNotFoundError:  # Python 3.10 may not provide tomllib.
    tomllib = None  # type: ignore[assignment]
from collections import Counter
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Sequence

SCHEMA = "pytyliki.release-readiness.v1"
DEFAULT_IGNORES = {
    ".git", ".venv", "venv", "__pycache__", "build", "dist", "vendor",
    "node_modules", ".pytest_cache", ".mypy_cache", ".ruff_cache",
}
REQUIRED_FILES = ("README.md", "LICENSE", "CMakeLists.txt", "pyproject.toml")
EXPECTED_LOCALES = ("README.ru.md", "README.uk.md", "README.zh-CN.md")
SOURCE_SUFFIXES = {".c", ".h", ".cpp", ".hpp", ".cc", ".py", ".mjs", ".js", ".rpr"}
MAX_TEXT_BYTES = 2 * 1024 * 1024


@dataclass(frozen=True, slots=True)
class Finding:
    code: str
    severity: str
    path: str
    message: str
    remediation: str

    def as_dict(self) -> dict[str, str]:
        return asdict(self)


@dataclass(frozen=True, slots=True)
class AuditOptions:
    root: Path
    strict: bool = False
    max_files: int = 25_000
    max_text_bytes: int = MAX_TEXT_BYTES
    include_hidden: bool = True


class ReleaseAuditor:
    """Collect deterministic repository findings without mutating the tree."""

    def __init__(self, options: AuditOptions) -> None:
        self.options = options
        self.root = options.root.resolve()
        self.findings: list[Finding] = []
        self.files: list[Path] = []
        self.directories: set[Path] = set()

    def add(
        self,
        code: str,
        severity: str,
        path: Path | str,
        message: str,
        remediation: str,
    ) -> None:
        try:
            relative = Path(path).resolve().relative_to(self.root).as_posix()
        except (ValueError, OSError):
            relative = str(path)
        self.findings.append(Finding(code, severity, relative, message, remediation))

    def inventory(self) -> None:
        if not self.root.exists() or not self.root.is_dir():
            self.add("PYT-REL-0001", "error", ".", "Repository root is not a directory.",
                     "Pass --root with the checked-out repository directory.")
            return
        count = 0
        for current, dirs, names in os.walk(self.root, topdown=True, followlinks=False):
            base = Path(current)
            kept: list[str] = []
            for name in sorted(dirs):
                if name in DEFAULT_IGNORES:
                    continue
                if name.startswith(".") and not self.options.include_hidden:
                    continue
                candidate = base / name
                if candidate.is_symlink():
                    self.add("PYT-REL-0002", "warning", candidate,
                             "Directory symlink is not traversed.",
                             "Keep repository-owned source trees as ordinary directories.")
                    continue
                kept.append(name)
                self.directories.add(candidate)
            dirs[:] = kept
            for name in sorted(names):
                candidate = base / name
                if candidate.is_symlink():
                    try:
                        target = candidate.resolve(strict=True)
                        target.relative_to(self.root)
                    except (OSError, ValueError):
                        self.add("PYT-REL-0003", "error", candidate,
                                 "File symlink is broken or escapes the repository.",
                                 "Remove the link or point it to a repository-owned target.")
                    continue
                if candidate.is_file():
                    self.files.append(candidate)
                    count += 1
                    if count > self.options.max_files:
                        self.add("PYT-REL-0004", "error", ".",
                                 f"Inventory exceeded the {self.options.max_files} file safety limit.",
                                 "Raise --max-files deliberately after reviewing repository size.")
                        return
        self.files.sort(key=lambda item: item.relative_to(self.root).as_posix())

    def read_text(self, path: Path) -> str | None:
        try:
            if path.stat().st_size > self.options.max_text_bytes:
                self.add("PYT-REL-0010", "warning", path,
                         "Text check skipped because the file exceeds the configured size limit.",
                         "Inspect this large file separately or raise --max-text-bytes.")
                return None
            return path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            self.add("PYT-REL-0011", "warning", path, "File is not valid UTF-8 text.",
                     "Declare a binary format or normalize source and documentation to UTF-8.")
        except OSError as exc:
            self.add("PYT-REL-0012", "error", path, f"File could not be read: {exc}.",
                     "Check permissions and ensure the working tree is complete.")
        return None

    def check_required_files(self) -> None:
        for name in REQUIRED_FILES:
            if not (self.root / name).is_file():
                self.add("PYT-REL-0100", "error", name, "Required project file is missing.",
                         "Restore the canonical project file or update the release contract.")
        for name in EXPECTED_LOCALES:
            if not (self.root / name).is_file():
                self.add("PYT-REL-0101", "warning", name,
                         "Expected localized README is missing.",
                         "Add a localized overview or document why this locale is not shipped.")

    def check_json_files(self) -> None:
        for path in self.files:
            if path.suffix.lower() != ".json":
                continue
            text = self.read_text(path)
            if text is None:
                continue
            try:
                json.loads(text)
            except json.JSONDecodeError as exc:
                self.add("PYT-REL-0200", "error", path,
                         f"Invalid JSON at line {exc.lineno}, column {exc.colno}: {exc.msg}.",
                         "Fix the JSON syntax and preserve the schema version.")

    def check_toml_manifests(self) -> None:
        for name in ("pyproject.toml", "Cargo.toml", "package.json"):
            path = self.root / name
            if not path.exists():
                continue
            text = self.read_text(path)
            if text is None:
                continue
            try:
                if name.endswith(".toml"):
                    parser = tomllib
                    if parser is None:
                        try:
                            import tomli as parser
                        except ModuleNotFoundError:
                            self.add("PYT-REL-0211", "info", path,
                                     "TOML syntax check skipped because tomllib/tomli is unavailable.",
                                     "Run the audit with Python 3.11+ or install tomli on Python 3.10.")
                            continue
                    parser.loads(text)
                else:
                    json.loads(text)
            except Exception as exc:
                self.add("PYT-REL-0210", "error", path, f"Manifest cannot be parsed: {exc}.",
                         "Correct the manifest before publishing an artifact.")

    @staticmethod
    def _strip_cmake_comments(text: str) -> str:
        output: list[str] = []
        in_quote = False
        escaped = False
        for line in text.splitlines():
            buffer: list[str] = []
            for char in line:
                if escaped:
                    buffer.append(char)
                    escaped = False
                    continue
                if char == "\\" and in_quote:
                    buffer.append(char)
                    escaped = True
                    continue
                if char == '"':
                    in_quote = not in_quote
                    buffer.append(char)
                    continue
                if char == "#" and not in_quote:
                    break
                buffer.append(char)
            output.append("".join(buffer))
        return "\n".join(output)

    def check_cmake(self) -> None:
        for path in (p for p in self.files if p.name == "CMakeLists.txt"):
            text = self.read_text(path)
            if text is None:
                continue
            cleaned = self._strip_cmake_comments(text)
            depth = 0
            in_quote = False
            escaped = False
            for char in cleaned:
                if escaped:
                    escaped = False
                elif char == "\\" and in_quote:
                    escaped = True
                elif char == '"':
                    in_quote = not in_quote
                elif not in_quote and char == "(":
                    depth += 1
                elif not in_quote and char == ")":
                    depth -= 1
                    if depth < 0:
                        break
            if depth != 0 or in_quote:
                self.add("PYT-REL-0220", "error", path,
                         "CMake parentheses or quoted strings are unbalanced.",
                         "Repair the CMake command structure and run cmake -S . -B build.")

    def check_workflows(self) -> None:
        workflow_dir = self.root / ".github" / "workflows"
        if not workflow_dir.is_dir():
            self.add("PYT-REL-0300", "error", ".github/workflows",
                     "No GitHub Actions workflow directory exists.",
                     "Add CI that builds the native targets and runs repository tests.")
            return
        workflows = sorted(workflow_dir.glob("*.yml")) + sorted(workflow_dir.glob("*.yaml"))
        if not workflows:
            self.add("PYT-REL-0301", "error", workflow_dir,
                     "Workflow directory contains no YAML workflows.",
                     "Add at least one pull-request and push validation workflow.")
        for path in workflows:
            text = self.read_text(path)
            if text is None:
                continue
            if not re.search(r"(?m)^\s*on\s*:", text):
                self.add("PYT-REL-0302", "warning", path,
                         "Workflow has no recognizable event declaration.",
                         "Declare push and pull_request triggers explicitly.")
            if not re.search(r"(?m)^\s*jobs\s*:", text):
                self.add("PYT-REL-0303", "error", path,
                         "Workflow has no jobs block.",
                         "Define jobs with pinned or deliberately maintained actions.")
            if re.search(r"uses:\s*[^\s@]+@main\b", text):
                self.add("PYT-REL-0304", "warning", path,
                         "An action is referenced through a moving main branch.",
                         "Pin actions to a reviewed release tag or immutable commit SHA.")

    def check_source_hygiene(self) -> None:
        for path in self.files:
            relative = path.relative_to(self.root).as_posix()
            if path.suffix.lower() not in SOURCE_SUFFIXES:
                continue
            text = self.read_text(path)
            if text is None:
                continue
            if "\x00" in text:
                self.add("PYT-REL-0400", "error", path,
                         "Source-like file contains a NUL byte.",
                         "Restore the intended text source or declare a binary asset.")
            if text and not text.endswith("\n"):
                self.add("PYT-REL-0401", "warning", path,
                         "Text source has no final newline.",
                         "Add a final LF newline to keep diffs and formatters predictable.")
            if re.search(r"\b(TODO|FIXME|XXX)\b", text, flags=re.IGNORECASE):
                self.add("PYT-REL-0402", "info", path,
                         "Unresolved work marker is present.",
                         "Convert the marker into an issue or record its acceptance criteria.")
            if relative.startswith("src/") and path.suffix.lower() in {".c", ".h"}:
                if "strcpy(" in text or "sprintf(" in text:
                    self.add("PYT-REL-0403", "warning", path,
                             "Unbounded string-copy/format routine appears in C source.",
                             "Use bounded operations and validate the destination capacity.")

    def check_test_inventory(self) -> None:
        test_files = [
            p for p in self.files
            if p.suffix.lower() in {".py", ".c", ".cpp", ".mjs", ".js", ".rpr"}
            and any(part in {"tests", "test", "conformance"}
                    for part in p.relative_to(self.root).parts)
        ]
        if not test_files:
            self.add("PYT-REL-0500", "error", "tests",
                     "No recognizable test or conformance source was found.",
                     "Add executable regression tests for the critical public contracts.")
        source_count = sum(
            1 for p in self.files
            if p.suffix.lower() in SOURCE_SUFFIXES
            and p.relative_to(self.root).parts[0] in {"src", "modules"}
        )
        if source_count and not test_files:
            self.add("PYT-REL-0501", "error", "tests",
                     "Runtime sources exist without a test inventory.",
                     "Pair each critical subsystem with direct and failure-path tests.")

    def check_readme_and_security(self) -> None:
        readme = self.root / "README.md"
        if readme.is_file():
            text = self.read_text(readme) or ""
            if len(text.strip()) < 300:
                self.add("PYT-REL-0600", "warning", readme,
                         "README is too short to establish installation and verification steps.",
                         "Document supported targets, build commands, tests, and known limitations.")
            for marker, explanation in (
                ("cmake -S", "native configuration"),
                ("ctest", "native test execution"),
            ):
                if marker not in text.lower():
                    self.add("PYT-REL-0601", "info", readme,
                             f"README does not mention {explanation}.",
                             f"Add a reproducible example containing {marker!r}.")
        if not (self.root / "SECURITY.md").is_file():
            self.add("PYT-REL-0602", "warning", "SECURITY.md",
                     "Security reporting guidance is missing.",
                     "Publish a private vulnerability reporting route and supported-version policy.")

    def check_toolchain(self) -> None:
        if not shutil.which("cmake"):
            self.add("PYT-REL-0700", "warning", "environment",
                     "CMake is not installed in the current audit environment.",
                     "Run the build gate in a runner that provides CMake.")
        if not (shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")):
            self.add("PYT-REL-0701", "warning", "environment",
                     "No C compiler is installed in the current audit environment.",
                     "Run native build checks on a supported C toolchain.")
        if (self.root / "pyproject.toml").exists() and sys.version_info < (3, 10):
            self.add("PYT-REL-0702", "error", "environment",
                     "Python is older than the project's configured minimum.",
                     "Use Python 3.10 or newer for Python-side tooling.")

    def run(self) -> dict[str, object]:
        self.inventory()
        self.check_required_files()
        self.check_json_files()
        self.check_toml_manifests()
        self.check_cmake()
        self.check_workflows()
        self.check_source_hygiene()
        self.check_test_inventory()
        self.check_readme_and_security()
        self.check_toolchain()
        self.findings.sort(key=lambda item: (item.severity, item.code, item.path, item.message))
        counts = Counter(item.severity for item in self.findings)
        blocking = counts["error"] + (counts["warning"] if self.options.strict else 0)
        return {
            "schema": SCHEMA,
            "root": str(self.root),
            "inventory": {
                "files": len(self.files),
                "directories": len(self.directories),
                "source_files": sum(1 for p in self.files if p.suffix.lower() in SOURCE_SUFFIXES),
            },
            "summary": {
                "errors": counts["error"],
                "warnings": counts["warning"],
                "info": counts["info"],
                "exit_code": 1 if blocking else 0,
            },
            "findings": [item.as_dict() for item in self.findings],
        }


def render_text(report: dict[str, object]) -> str:
    summary = report["summary"]
    inventory = report["inventory"]
    lines = [
        "Pytyliki release-readiness audit",
        f"Files: {inventory['files']} | Sources: {inventory['source_files']} | "
        f"Directories: {inventory['directories']}",
        f"Errors: {summary['errors']} | Warnings: {summary['warnings']} | "
        f"Info: {summary['info']}",
    ]
    for finding in report["findings"]:
        lines.extend([
            f"[{finding['severity'].upper()}] {finding['code']} {finding['path']}",
            f"  {finding['message']}",
            f"  Fix: {finding['remediation']}",
        ])
    lines.append(f"Exit code: {summary['exit_code']}")
    return "\n".join(lines)


def parse_args(argv: Sequence[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path.cwd(),
                        help="repository root (default: current directory)")
    parser.add_argument("--format", choices=("text", "json"), default="text")
    parser.add_argument("--strict", action="store_true",
                        help="treat warnings as release-blocking")
    parser.add_argument("--max-files", type=int, default=25_000)
    parser.add_argument("--max-text-bytes", type=int, default=MAX_TEXT_BYTES)
    parser.add_argument("--exclude-hidden", action="store_true")
    args = parser.parse_args(argv)
    if args.max_files < 1 or args.max_text_bytes < 1:
        parser.error("size limits must be positive")
    return args


def main(argv: Sequence[str] | None = None) -> int:
    args = parse_args(argv)
    options = AuditOptions(
        root=args.root,
        strict=args.strict,
        max_files=args.max_files,
        max_text_bytes=args.max_text_bytes,
        include_hidden=not args.exclude_hidden,
    )
    report = ReleaseAuditor(options).run()
    if args.format == "json":
        print(json.dumps(report, ensure_ascii=False, indent=2, sort_keys=True))
    else:
        print(render_text(report))
    return int(report["summary"]["exit_code"])


if __name__ == "__main__":
    raise SystemExit(main())
