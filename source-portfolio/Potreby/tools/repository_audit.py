#!/usr/bin/env python3
"""Read-only hygiene and Git-history audit for the Potreby repository."""

from __future__ import annotations

import argparse
import difflib
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
from collections import Counter, defaultdict
from typing import Any

TEXT_SUFFIXES = {
    ".c", ".cc", ".cpp", ".h", ".hpp", ".py", ".rpr", ".md", ".txt",
    ".json", ".jsonc", ".toml", ".yml", ".yaml", ".ini", ".cfg", ".cmake",
    ".ps1", ".sh", ".bat", ".xml", ".html", ".css", ".js", ".ts", ".svg",
}
SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hpp", ".py", ".rpr"}
OS_DEBRIS = {"Thumbs.db", ".DS_Store", "desktop.ini"}
BUILD_DIR_NAMES = {
    "build", "build-debug", "build-release", "build-asan",
    "cmake-build-debug", "cmake-build-release", "dist", "out",
}
FORBIDDEN_BINARY_SUFFIXES = {
    ".exe", ".dll", ".so", ".dylib", ".a", ".lib", ".o", ".obj",
    ".pdb", ".zip", ".7z", ".tar", ".gz", ".pyc", ".class",
}
SECRET_PATTERNS = (
    re.compile(r"ghp_[A-Za-z0-9]{30,}"),
    re.compile(r"github_pat_[A-Za-z0-9_]{30,}"),
    re.compile(r"AKIA[0-9A-Z]{16}"),
    re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
)
CONFLICT_PATTERNS = (
    re.compile(rb"(?m)^<<<<<<<(?: |$)"),
    re.compile(rb"(?m)^=======(?: |$)"),
    re.compile(rb"(?m)^>>>>>>>(?: |$)"),
)


def git(root: Path, *args: str) -> str:
    result = subprocess.run(
        ["git", *args], cwd=root, text=True, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, check=False,
    )
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "git command failed")
    return result.stdout


def finding(report: dict[str, Any], severity: str, code: str,
            path: str | None, message: str) -> None:
    report["findings"].append({
        "severity": severity,
        "code": code,
        "path": path,
        "message": message,
    })


def is_text_file(path: str, data: bytes) -> bool:
    return Path(path).suffix.lower() in TEXT_SUFFIXES and b"\0" not in data


def inspect_blob(path: str, data: bytes, report: dict[str, Any],
                 staged: bool = False) -> None:
    name = Path(path).name
    if staged:
        path_parts = {part.lower() for part in Path(path).parts}
        if path_parts.intersection(BUILD_DIR_NAMES):
            finding(report, "error", "BUILD_OUTPUT_STAGED", path,
                    "Build output directories must not be committed.")
        if Path(path).suffix.lower() in FORBIDDEN_BINARY_SUFFIXES:
            finding(report, "error", "BINARY_ARTIFACT_STAGED", path,
                    "Compiled binaries and archive artifacts must not be committed.")
    if name in OS_DEBRIS:
        finding(report, "error", "OS_DEBRIS", path, "Tracked operating-system metadata file.")
    if len(data) > 50 * 1024 * 1024:
        finding(report, "error", "OVERSIZED_BLOB", path, "Tracked file exceeds 50 MiB.")
    elif len(data) > 5 * 1024 * 1024:
        finding(report, "warning", "LARGE_FILE", path, f"Tracked file is {len(data)} bytes; review whether it belongs in Git.")

    if not is_text_file(path, data):
        return

    if data.startswith(b"\xef\xbb\xbf"):
        finding(report, "warning", "UTF8_BOM", path, "UTF-8 BOM found; canonical text format is UTF-8 without BOM.")
    if b"\r\n" in data or b"\r" in data:
        finding(report, "warning", "LINE_ENDINGS", path, "Non-LF line endings found.")
    active_roots = (
        "src/", "include/", "tests/", "tools/", "02-Current-Source/",
        "03-DAK-Integration/", "modules/", "frameworks/", "web-surfaces/",
        ".github/",
    )
    active_file = path.startswith(active_roots) or path in {
        "CMakeLists.txt", "README.md"
    }

    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        finding(report, "error" if active_file else "warning",
                "INVALID_UTF8", path, "Text file is not valid UTF-8.")
        return

    for pattern in CONFLICT_PATTERNS:
        if pattern.search(data):
            finding(report, "error" if active_file else "warning",
                    "CONFLICT_MARKER", path, "Merge-conflict marker detected.")
            break

    for pattern in SECRET_PATTERNS:
        if pattern.search(text):
            finding(report, "error", "POTENTIAL_SECRET", path,
                    "Credential-like value detected; value intentionally withheld from report.")
            break


def tracked_paths(root: Path, staged: bool) -> list[str]:
    if staged:
        raw = git(root, "diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z")
    else:
        raw = git(root, "ls-files", "-z")
    return [item for item in raw.split("\0") if item]


def inspect_symlink(root: Path, relative: str, report: dict[str, Any]) -> None:
    candidate = root / relative
    if not candidate.is_symlink():
        return
    try:
        resolved = candidate.resolve(strict=False)
        resolved.relative_to(root.resolve())
    except (OSError, ValueError):
        finding(report, "error", "SYMLINK_ESCAPE", relative,
                "Symbolic link resolves outside the repository root.")


def inspect_similarity(paths: list[str], blobs: dict[str, bytes],
                        report: dict[str, Any]) -> None:
    source_paths = [
        path for path in paths
        if Path(path).suffix.lower() in SOURCE_SUFFIXES
        and path in blobs and len(blobs[path]) <= 512 * 1024
        and b"\0" not in blobs[path]
    ][:70]

    digests: dict[str, list[str]] = defaultdict(list)
    decoded: dict[str, list[str]] = {}
    for path in source_paths:
        data = blobs[path]
        digest = hashlib.sha256(data).hexdigest()
        digests[digest].append(path)
        try:
            decoded[path] = data.decode("utf-8").splitlines()
        except UnicodeDecodeError:
            continue

    for copies in digests.values():
        if len(copies) > 1:
            finding(report, "warning", "EXACT_DUPLICATE", copies[0],
                    "Identical source content also exists at: " + ", ".join(copies[1:]))

    paths_with_lines = [path for path in source_paths if path in decoded]
    comparisons = 0
    for index, left in enumerate(paths_with_lines):
        left_lines = decoded[left]
        if not left_lines:
            continue
        for right in paths_with_lines[index + 1:]:
            if Path(left).suffix.lower() != Path(right).suffix.lower():
                continue
            right_lines = decoded[right]
            if not right_lines:
                continue
            if abs(len(left_lines) - len(right_lines)) > max(len(left_lines), len(right_lines)) * 0.1:
                continue
            comparisons += 1
            if comparisons > 4000:
                return
            ratio = difflib.SequenceMatcher(
                None, left_lines, right_lines, autojunk=False
            ).ratio()
            if ratio > 0.90:
                finding(report, "warning", "SIMILAR_SOURCE", left,
                        f"{ratio:.1%} line similarity with {right}; inspect before deduplicating.")


def history_summary(root: Path, report: dict[str, Any]) -> None:
    try:
        log = git(root, "log", "--all", "--max-count=500",
                   "--format=@@%H", "--numstat")
        authors = Counter(git(root, "log", "--all", "--max-count=500",
                              "--format=%an").splitlines())
        file_counts: Counter[str] = Counter()
        mass_commits: list[dict[str, Any]] = []
        current_sha: str | None = None
        current_count = 0

        def finish_commit() -> None:
            if current_sha is not None and current_count > 50:
                mass_commits.append({
                    "sha": current_sha,
                    "changed_files": current_count,
                })

        for line in log.splitlines():
            if line.startswith("@@"):
                finish_commit()
                current_sha = line[2:]
                current_count = 0
                continue
            parts = line.split("\t", 2)
            if len(parts) == 3 and parts[2]:
                current_count += 1
                file_counts[parts[2]] += 1
        finish_commit()

        stash_lines = git(root, "stash", "list").splitlines()
        reflog_lines = git(root, "reflog", "--all", "--format=%H").splitlines()
        report["history"] = {
            "commits_scanned": min(
                sum(1 for line in log.splitlines() if line.startswith("@@")), 500
            ),
            "authors": dict(authors.most_common(20)),
            "hotspots": dict(file_counts.most_common(25)),
            "mass_change_commits_over_50_files": mass_commits,
            "local_stash_entries": len(stash_lines),
            "local_reflog_entries": len(reflog_lines),
            "note": "Stash, reflog and unpushed objects are local-checkout evidence only.",
        }
    except RuntimeError as error:
        report["history"] = {"available": False, "reason": str(error)}


def run_audit(root: Path, staged: bool = False) -> dict[str, Any]:
    report: dict[str, Any] = {
        "schema_version": 1,
        "repository": str(root),
        "scope": "staged files" if staged else "tracked files and visible local Git history",
        "findings": [],
        "history": {},
    }
    paths = tracked_paths(root, staged)
    blobs: dict[str, bytes] = {}
    for relative in paths:
        candidate = root / relative
        inspect_symlink(root, relative, report)
        try:
            if candidate.is_file() and not candidate.is_symlink():
                data = candidate.read_bytes()
                blobs[relative] = data
                inspect_blob(relative, data, report, staged=staged)
        except OSError as error:
            finding(report, "error", "FILE_READ", relative, f"Could not inspect tracked file: {error}")

    if not staged:
        inspect_similarity(paths, blobs, report)
        history_summary(root, report)

    report["summary"] = {
        "files_scanned": len(paths),
        "errors": sum(item["severity"] == "error" for item in report["findings"]),
        "warnings": sum(item["severity"] == "warning" for item in report["findings"]),
    }
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="Return non-zero when blocking findings exist.")
    parser.add_argument("--staged", action="store_true",
                        help="Inspect staged paths only; intended for pre-commit.")
    parser.add_argument("--json-out", type=Path,
                        help="Write the complete report as JSON.")
    args = parser.parse_args(argv)

    root = Path(git(Path.cwd(), "rev-parse", "--show-toplevel").strip()).resolve()
    report = run_audit(root, staged=args.staged)
    print(json.dumps(report["summary"], ensure_ascii=False, indent=2))
    for item in report["findings"]:
        location = f" [{item['path']}]" if item["path"] else ""
        print(f"{item['severity'].upper():7} {item['code']}{location}: {item['message']}")

    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
    return 1 if args.check and report["summary"]["errors"] else 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except RuntimeError as error:
        print(f"repository audit failed: {error}", file=sys.stderr)
        raise SystemExit(2)
