#!/usr/bin/env python3
"""Polyglot Nexus v1: bounded host-side runner for mixed-language source cells.

This is a developer/user-space orchestrator. It is not a sandbox and must not
execute untrusted source. Kernel, driver, firmware and boot targets are excluded.
"""
from __future__ import annotations

import argparse
import asyncio
import json
import os
import re
import shlex
import shutil
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Sequence

SCHEMA = "polyglot-nexus.source.v1"
MAX_DOCUMENT_BYTES = 4 * 1024 * 1024
MAX_CELL_BYTES = 1024 * 1024
MAX_CELLS = 64
MAX_OUTPUT_BYTES = 1024 * 1024
MAX_INPUTS_BYTES = 512 * 1024
ID_PATTERN = re.compile(r"^[A-Za-z][A-Za-z0-9_.-]{0,63}$")

ALIASES = {
    "python": "python3", "py": "python3",
    "js": "javascript", "node": "javascript",
    "c": "c11", "cpp": "cpp20", "c++": "cpp20",
    "rust": "rust2021",
}
SUPPORTED_LANGUAGES = {
    "python3", "javascript", "c11", "c17", "cpp20", "rust2021", "reaper"
}
SOURCE_SUFFIXES = {
    "python3": ".py", "javascript": ".js", "c11": ".c", "c17": ".c",
    "cpp20": ".cpp", "rust2021": ".rs", "reaper": ".rpr",
}


class NexusError(ValueError):
    """Stable, user-facing Nexus diagnostic."""

    def __init__(self, code: str, message: str) -> None:
        super().__init__(message)
        self.code = code


@dataclass(frozen=True)
class Cell:
    cell_id: str
    language: str
    dependencies: tuple[str, ...]
    source: str
    line: int


def _normalise_language(value: str) -> str:
    language = ALIASES.get(value.strip().lower(), value.strip().lower())
    if language not in SUPPORTED_LANGUAGES:
        raise NexusError(
            "PNX-E0104",
            f"unsupported language adapter {value!r}; built-ins: "
            + ", ".join(sorted(SUPPORTED_LANGUAGES)),
        )
    return language


def parse_text(source: str, source_name: str = "<memory>") -> list[Cell]:
    """Parse a .pnx container with explicit, independently compiled language cells."""
    if len(source.encode("utf-8")) > MAX_DOCUMENT_BYTES:
        raise NexusError("PNX-E0101", f"{source_name}: document exceeds 4 MiB")

    lines = source.splitlines()
    first = next((index for index, line in enumerate(lines) if line.strip()), None)
    if first is None or lines[first].strip() != "%% nexus 1":
        raise NexusError("PNX-E0102", f"{source_name}: expected '%% nexus 1' header")

    cells: list[Cell] = []
    current: dict[str, Any] | None = None
    body: list[str] = []

    for index in range(first + 1, len(lines)):
        raw = lines[index]
        line_number = index + 1
        stripped = raw.strip()

        if current is None:
            if not stripped:
                continue
            if not stripped.startswith("%% cell "):
                raise NexusError(
                    "PNX-E0102",
                    f"{source_name}:{line_number}: expected a cell header",
                )
            try:
                tokens = shlex.split(stripped[len("%% cell "):])
            except ValueError as error:
                raise NexusError(
                    "PNX-E0102",
                    f"{source_name}:{line_number}: invalid cell header: {error}",
                ) from error

            attributes: dict[str, str] = {}
            for token in tokens:
                if "=" not in token:
                    raise NexusError(
                        "PNX-E0102",
                        f"{source_name}:{line_number}: expected key=value, got {token!r}",
                    )
                key, value = token.split("=", 1)
                if key not in {"id", "lang", "deps"} or key in attributes or not value:
                    raise NexusError(
                        "PNX-E0102",
                        f"{source_name}:{line_number}: invalid or duplicate attribute {key!r}",
                    )
                attributes[key] = value

            cell_id = attributes.get("id", "")
            if not ID_PATTERN.fullmatch(cell_id):
                raise NexusError(
                    "PNX-E0102",
                    f"{source_name}:{line_number}: invalid or missing cell id",
                )
            language = _normalise_language(attributes.get("lang", ""))
            raw_deps = attributes.get("deps", "-")
            dependencies = () if raw_deps == "-" else tuple(
                part for part in raw_deps.split(",") if part
            )
            if len(set(dependencies)) != len(dependencies):
                raise NexusError(
                    "PNX-E0102",
                    f"{source_name}:{line_number}: duplicate dependency",
                )
            current = {
                "id": cell_id,
                "language": language,
                "dependencies": dependencies,
                "line": line_number,
            }
            body = []
            continue

        if stripped == "%% end":
            cell_source = "\n".join(body) + ("\n" if body else "")
            if len(cell_source.encode("utf-8")) > MAX_CELL_BYTES:
                raise NexusError(
                    "PNX-E0101",
                    f"{source_name}:{current['line']}: cell exceeds 1 MiB",
                )
            if not cell_source.strip():
                raise NexusError(
                    "PNX-E0102",
                    f"{source_name}:{current['line']}: empty source cell",
                )
            cells.append(Cell(
                cell_id=current["id"],
                language=current["language"],
                dependencies=current["dependencies"],
                source=cell_source,
                line=current["line"],
            ))
            current = None
            body = []
        else:
            body.append(raw)

    if current is not None:
        raise NexusError(
            "PNX-E0102",
            f"{source_name}:{current['line']}: unterminated cell; expected '%% end'",
        )
    if not cells:
        raise NexusError("PNX-E0102", f"{source_name}: no source cells found")
    if len(cells) > MAX_CELLS:
        raise NexusError("PNX-E0101", f"{source_name}: more than 64 cells")

    validate_graph(cells, source_name)
    return cells


def parse_file(path: Path) -> list[Cell]:
    try:
        if path.stat().st_size > MAX_DOCUMENT_BYTES:
            raise NexusError("PNX-E0101", f"{path}: document exceeds 4 MiB")
        return parse_text(path.read_text(encoding="utf-8"), str(path))
    except OSError as error:
        raise NexusError("PNX-E0101", f"cannot read {path}: {error}") from error
    except UnicodeError as error:
        raise NexusError("PNX-E0101", f"{path}: source must be UTF-8") from error


def validate_graph(cells: Sequence[Cell], source_name: str = "<memory>") -> None:
    by_id: dict[str, Cell] = {}
    for cell in cells:
        if cell.cell_id in by_id:
            raise NexusError(
                "PNX-E0103",
                f"{source_name}:{cell.line}: duplicate cell id {cell.cell_id!r}",
            )
        by_id[cell.cell_id] = cell

    for cell in cells:
        for dependency in cell.dependencies:
            if dependency not in by_id:
                raise NexusError(
                    "PNX-E0105",
                    f"{source_name}:{cell.line}: {cell.cell_id!r} depends on "
                    f"unknown cell {dependency!r}",
                )
            if dependency == cell.cell_id:
                raise NexusError(
                    "PNX-E0106",
                    f"{source_name}:{cell.line}: a cell cannot depend on itself",
                )

    visiting: set[str] = set()
    visited: set[str] = set()

    def visit(cell_id: str) -> None:
        if cell_id in visiting:
            raise NexusError("PNX-E0106", f"{source_name}: dependency cycle at {cell_id!r}")
        if cell_id in visited:
            return
        visiting.add(cell_id)
        for dependency in by_id[cell_id].dependencies:
            visit(dependency)
        visiting.remove(cell_id)
        visited.add(cell_id)

    for cell in cells:
        visit(cell.cell_id)


def topological_order(cells: Sequence[Cell]) -> list[str]:
    validate_graph(cells)
    remaining = {cell.cell_id: set(cell.dependencies) for cell in cells}
    ordered: list[str] = []
    while remaining:
        ready = [cell_id for cell_id, deps in remaining.items() if not deps]
        if not ready:
            raise NexusError("PNX-E0106", "dependency graph contains a cycle")
        for cell_id in ready:
            ordered.append(cell_id)
            remaining.pop(cell_id)
        for deps in remaining.values():
            deps.difference_update(ready)
    return ordered


def _find_tool(candidates: Sequence[str]) -> str:
    for candidate in candidates:
        resolved = shutil.which(candidate)
        if resolved:
            return resolved
    raise NexusError(
        "PNX-E0201",
        "required toolchain executable not found: " + " or ".join(candidates),
    )


def _commands(language: str, source: Path, artifact: Path) -> tuple[list[str] | None, list[str]]:
    if language == "python3":
        return None, [sys.executable, "-I", str(source)]
    if language == "javascript":
        return None, [_find_tool(("node", "nodejs")), str(source)]
    if language in {"c11", "c17"}:
        standard = "c11" if language == "c11" else "c17"
        compiler = _find_tool(("cc", "gcc", "clang"))
        return [compiler, f"-std={standard}", "-O2", str(source), "-o", str(artifact)], [str(artifact)]
    if language == "cpp20":
        compiler = _find_tool(("c++", "g++", "clang++"))
        return [compiler, "-std=c++20", "-O2", str(source), "-o", str(artifact)], [str(artifact)]
    if language == "rust2021":
        compiler = _find_tool(("rustc",))
        return [compiler, "--edition=2021", str(source), "-o", str(artifact)], [str(artifact)]
    if language == "reaper":
        return None, [sys.executable, "-m", "reaper", str(source)]
    raise NexusError("PNX-E0104", f"no adapter registered for {language!r}")


def _child_environment(cell: Cell, inputs: dict[str, Any]) -> dict[str, str]:
    allowed = ("PATH", "HOME", "USERPROFILE", "SYSTEMROOT", "TEMP", "TMP", "TMPDIR")
    environment = {key: os.environ[key] for key in allowed if key in os.environ}
    payload = json.dumps(inputs, ensure_ascii=False, separators=(",", ":"))
    if len(payload.encode("utf-8")) > MAX_INPUTS_BYTES:
        raise NexusError("PNX-E0203", f"{cell.cell_id}: dependency input exceeds 512 KiB")
    environment["NEXUS_PROTOCOL"] = "polyglot-nexus.json.v1"
    environment["NEXUS_CELL_ID"] = cell.cell_id
    environment["NEXUS_INPUTS_JSON"] = payload
    return environment


async def _run_process(
    command: Sequence[str],
    cwd: Path,
    environment: dict[str, str],
    timeout: int,
    cell_id: str,
    stage: str,
) -> bytes:
    try:
        process = await asyncio.create_subprocess_exec(
            *command,
            cwd=str(cwd),
            env=environment,
            stdout=asyncio.subprocess.PIPE,
            stderr=asyncio.subprocess.PIPE,
        )
    except FileNotFoundError as error:
        raise NexusError("PNX-E0201", f"{cell_id}: executable unavailable: {command[0]}") from error
    except OSError as error:
        raise NexusError("PNX-E0201", f"{cell_id}: cannot start {stage}: {error}") from error

    async def read_limited(stream: asyncio.StreamReader, stream_name: str) -> bytes:
        chunks = bytearray()
        while True:
            chunk = await stream.read(64 * 1024)
            if not chunk:
                return bytes(chunks)
            if len(chunks) + len(chunk) > MAX_OUTPUT_BYTES:
                if process.returncode is None:
                    process.kill()
                raise NexusError(
                    "PNX-E0203",
                    f"{cell_id}: {stage} {stream_name} exceeded 1 MiB",
                )
            chunks.extend(chunk)

    stdout_task = asyncio.create_task(read_limited(process.stdout, "stdout"))
    stderr_task = asyncio.create_task(read_limited(process.stderr, "stderr"))
    try:
        returncode = await asyncio.wait_for(process.wait(), timeout=timeout)
        stdout, stderr = await asyncio.gather(stdout_task, stderr_task)
    except asyncio.TimeoutError as error:
        if process.returncode is None:
            process.kill()
        await process.wait()
        for task in (stdout_task, stderr_task):
            if not task.done():
                task.cancel()
        await asyncio.gather(stdout_task, stderr_task, return_exceptions=True)
        raise NexusError(
            "PNX-E0202",
            f"{cell_id}: {stage} exceeded the {timeout}s timeout",
        ) from error
    except NexusError:
        if process.returncode is None:
            process.kill()
        await process.wait()
        for task in (stdout_task, stderr_task):
            if not task.done():
                task.cancel()
        await asyncio.gather(stdout_task, stderr_task, return_exceptions=True)
        raise

    if returncode != 0:
        detail = stderr.decode("utf-8", errors="replace").strip()[-4000:]
        raise NexusError(
            "PNX-E0204",
            f"{cell_id}: {stage} exited with code {returncode}"
            + (f": {detail}" if detail else ""),
        )
    return stdout

async def _execute_one(cell: Cell, inputs: dict[str, Any], timeout: int) -> Any:
    environment = _child_environment(cell, inputs)
    suffix = SOURCE_SUFFIXES[cell.language]
    with tempfile.TemporaryDirectory(prefix="polyglot-nexus-") as temporary:
        workdir = Path(temporary)
        source_path = workdir / ("cell" + suffix)
        artifact_path = workdir / ("cell.exe" if os.name == "nt" else "cell")
        source_path.write_text(cell.source, encoding="utf-8", newline="\n")
        build_command, run_command = _commands(cell.language, source_path, artifact_path)
        if build_command is not None:
            await _run_process(
                build_command, workdir, environment, timeout, cell.cell_id, "compile"
            )
        output = await _run_process(
            run_command, workdir, environment, timeout, cell.cell_id, "execute"
        )

    try:
        return json.loads(output.decode("utf-8").strip())
    except (UnicodeError, json.JSONDecodeError) as error:
        raise NexusError(
            "PNX-E0205",
            f"{cell.cell_id}: stdout must contain exactly one UTF-8 JSON value; "
            "send diagnostics to stderr",
        ) from error


async def execute_cells(
    cells: Sequence[Cell],
    max_parallel: int = 4,
    timeout: int = 60,
) -> dict[str, Any]:
    """Run ready cells concurrently; dependent cells receive prior JSON results."""
    if not 1 <= max_parallel <= 32:
        raise NexusError("PNX-E0101", "max_parallel must be between 1 and 32")
    if not 1 <= timeout <= 600:
        raise NexusError("PNX-E0101", "timeout must be between 1 and 600 seconds")
    validate_graph(cells)

    pending = {cell.cell_id: cell for cell in cells}
    running: dict[str, asyncio.Task[Any]] = {}
    results: dict[str, Any] = {}

    while pending or running:
        ready = [
            cell for cell in pending.values()
            if all(dependency in results for dependency in cell.dependencies)
        ]
        while ready and len(running) < max_parallel:
            cell = ready.pop(0)
            pending.pop(cell.cell_id)
            inputs = {dependency: results[dependency] for dependency in cell.dependencies}
            running[cell.cell_id] = asyncio.create_task(
                _execute_one(cell, inputs, timeout)
            )

        if not running:
            raise NexusError("PNX-E0106", "no runnable cells remain; dependency graph is blocked")

        completed, _ = await asyncio.wait(
            tuple(running.values()), return_when=asyncio.FIRST_COMPLETED
        )
        for task in completed:
            cell_id = next(key for key, value in running.items() if value is task)
            running.pop(cell_id)
            try:
                results[cell_id] = task.result()
            except Exception:
                for other in running.values():
                    other.cancel()
                await asyncio.gather(*running.values(), return_exceptions=True)
                raise

    return results


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Validate, plan and run Polyglot Nexus .pnx source containers."
    )
    commands = parser.add_subparsers(dest="command", required=True)

    for name in ("validate", "plan", "run"):
        command = commands.add_parser(name)
        command.add_argument("source", help="path to a .pnx source container")
        if name == "run":
            command.add_argument("--jobs", type=int, default=4)
            command.add_argument("--timeout", type=int, default=60)

    arguments = parser.parse_args(argv)
    try:
        cells = parse_file(Path(arguments.source))
        if arguments.command == "validate":
            print(json.dumps({
                "schema": SCHEMA,
                "valid": True,
                "cells": [
                    {"id": cell.cell_id, "language": cell.language,
                     "depends_on": list(cell.dependencies)}
                    for cell in cells
                ],
            }, ensure_ascii=False, indent=2))
            return 0
        if arguments.command == "plan":
            print(json.dumps({
                "schema": SCHEMA,
                "execution_order": topological_order(cells),
                "parallelism": "independent ready cells",
            }, ensure_ascii=False, indent=2))
            return 0

        results = asyncio.run(
            execute_cells(cells, max_parallel=arguments.jobs, timeout=arguments.timeout)
        )
        print(json.dumps({"schema": "polyglot-nexus.result.v1", "results": results},
                         ensure_ascii=False, indent=2))
        return 0
    except NexusError as error:
        print(f"{error.code}: {error}", file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        print("PNX-E0206: execution interrupted", file=sys.stderr)
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
