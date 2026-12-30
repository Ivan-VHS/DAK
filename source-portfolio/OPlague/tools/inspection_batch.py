"""Bounded, ordered batch preflight for read-only driver package inspection.

The batch runner processes one file at a time. It checks source identity again
after each injected inspection so a path swap or mutation is not silently
reported as a stable read-only snapshot.
"""
from __future__ import annotations

from collections.abc import Callable, Sequence
from dataclasses import dataclass
from pathlib import Path
import stat
from typing import Any

MAX_PACKAGES = 64
MAX_PACKAGE_BYTES = 512 * 1024 * 1024
MAX_BATCH_SOURCE_BYTES = 8 * 1024 * 1024 * 1024


@dataclass(frozen=True, slots=True)
class BatchInspectionBudget:
    max_packages: int = MAX_PACKAGES
    max_package_bytes: int = MAX_PACKAGE_BYTES
    max_total_source_bytes: int = MAX_BATCH_SOURCE_BYTES

    def validate(self) -> None:
        for name, value in (
            ("max_packages", self.max_packages),
            ("max_package_bytes", self.max_package_bytes),
            ("max_total_source_bytes", self.max_total_source_bytes),
        ):
            if isinstance(value, bool) or not isinstance(value, int) or value <= 0:
                raise ValueError(f"{name} must be a positive integer")


def _source_identity(path: Path) -> tuple[int, int, int, int, int]:
    info = path.lstat()
    if stat.S_ISLNK(info.st_mode) or not stat.S_ISREG(info.st_mode):
        raise ValueError(f"symbolic-link package source is not a regular file: {path}")
    return (
        int(info.st_dev),
        int(info.st_ino),
        int(info.st_size),
        int(info.st_mtime_ns),
        int(info.st_ctime_ns),
    )


def inspect_batch(
    sources: Sequence[str | Path],
    inspector: Callable[[str | Path], dict[str, Any]],
    *,
    budget: BatchInspectionBudget = BatchInspectionBudget(),
) -> list[dict[str, Any]]:
    """Preflight the full batch, then inspect in supplied order, one at a time.

    No package is inspected until every selected path and aggregate byte budget
    has passed preflight. The injected inspector must itself remain read-only.
    Each source must retain its file identity for the duration of its inspection.
    """
    budget.validate()
    if not isinstance(sources, (list, tuple)) or not sources:
        raise ValueError("select at least one driver package")
    if len(sources) > budget.max_packages:
        raise ValueError(f"batch contains more than {budget.max_packages} packages")
    if not callable(inspector):
        raise TypeError("inspector must be callable")

    normalized: list[tuple[Path, tuple[int, int, int, int, int]]] = []
    total_bytes = 0
    for source in sources:
        path = Path(source).expanduser()
        identity = _source_identity(path)
        size = identity[2]
        suffix = path.suffix.casefold()
        if suffix not in {".inf", ".zip"}:
            raise ValueError(f"unsupported package extension: {path.suffix or '<none>'}")
        if size > budget.max_package_bytes:
            raise ValueError(f"package exceeds the {budget.max_package_bytes}-byte batch limit: {path.name}")
        total_bytes += size
        if total_bytes > budget.max_total_source_bytes:
            raise ValueError("selected packages exceed the aggregate batch byte budget")
        normalized.append((path, identity))

    reports: list[dict[str, Any]] = []
    for path, before in normalized:
        report = inspector(path)
        after = _source_identity(path)
        if after != before:
            raise RuntimeError(f"package source changed during read-only inspection: {path.name}")
        reports.append(report)
    return reports


def discover_package_files(
    directory: str | Path,
    *,
    max_packages: int = MAX_PACKAGES,
    max_depth: int = 8,
) -> list[Path]:
    """Discover INF and ZIP packages deterministically without following links."""
    import os

    if isinstance(max_packages, bool) or not isinstance(max_packages, int) or max_packages < 1:
        raise ValueError("max_packages must be a positive integer")
    if isinstance(max_depth, bool) or not isinstance(max_depth, int) or max_depth < 0:
        raise ValueError("max_depth must be a nonnegative integer")
    root = Path(directory).expanduser()
    if root.is_symlink() or not root.is_dir():
        raise ValueError("package directory must be a real directory, not a symbolic link")
    root = root.resolve(strict=True)

    selected: list[Path] = []
    for current, directories, filenames in os.walk(root, topdown=True, followlinks=False):
        base = Path(current)
        depth = len(base.relative_to(root).parts)
        safe_directories: list[str] = []
        for name in sorted(directories, key=str.casefold):
            child = base / name
            if child.is_symlink():
                raise ValueError(f"symbolic-link directory is not allowed: {child}")
            if depth < max_depth:
                safe_directories.append(name)
        directories[:] = safe_directories

        for name in sorted(filenames, key=str.casefold):
            candidate = base / name
            if candidate.suffix.casefold() not in {".inf", ".zip"}:
                continue
            _source_identity(candidate)
            selected.append(candidate)
            if len(selected) > max_packages:
                raise ValueError(f"directory contains more than {max_packages} package files")

    selected.sort(key=lambda item: item.relative_to(root).as_posix().casefold())
    if not selected:
        raise ValueError("no .inf or .zip driver packages found")
    return selected


def inspect_directory(
    directory: str | Path,
    inspector: Callable[[str | Path], dict[str, Any]],
    *,
    budget: BatchInspectionBudget = BatchInspectionBudget(),
    max_depth: int = 8,
) -> list[dict[str, Any]]:
    """Discover then preflight and inspect a directory using the batch budget."""
    sources = discover_package_files(
        directory, max_packages=budget.max_packages, max_depth=max_depth
    )
    return inspect_batch(sources, inspector, budget=budget)
