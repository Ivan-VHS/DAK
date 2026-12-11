#!/usr/bin/env python3
"""Export the canonical compressed DAK OS component inventory as UTF-8 CSV."""
from __future__ import annotations

import argparse
import gzip
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_INPUT = ROOT / "contracts" / "os" / "os_component_inventory.v1.csv.gz"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=DEFAULT_INPUT)
    parser.add_argument("--output", type=Path, default=Path("os_component_inventory.v1.csv"))
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with gzip.open(args.input, "rb") as source, args.output.open("wb") as target:
        while chunk := source.read(64 * 1024):
            target.write(chunk)
    print(f"Wrote {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
