#!/usr/bin/env python3
"""Inspect every INF/ZIP package in a directory without extracting content."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from oplague.inspection import inspect_package
from tools.inspection_batch import BatchInspectionBudget, inspect_directory


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Read-only bounded inspection of every INF/ZIP driver package in a directory."
    )
    parser.add_argument("directory", type=Path)
    parser.add_argument("--max-depth", type=int, default=8)
    parser.add_argument("--max-packages", type=int, default=64)
    parser.add_argument("--max-package-bytes", type=int, default=512 * 1024 * 1024)
    parser.add_argument("--max-total-bytes", type=int, default=8 * 1024 * 1024 * 1024)
    args = parser.parse_args(argv)
    try:
        budget = BatchInspectionBudget(
            max_packages=args.max_packages,
            max_package_bytes=args.max_package_bytes,
            max_total_source_bytes=args.max_total_bytes,
        )
        reports = inspect_directory(
            args.directory, inspect_package, budget=budget, max_depth=args.max_depth
        )
    except (OSError, ValueError, TypeError) as error:
        print(f"oplague directory inspection: {error}", file=sys.stderr)
        return 2

    print(json.dumps({
        "schema": "oplague.directory-inspection.v1",
        "root": str(args.directory.resolve()),
        "packages_inspected": len(reports),
        "read_only": True,
        "extracted": False,
        "executed": False,
        "reports": reports,
    }, ensure_ascii=False, sort_keys=True, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
