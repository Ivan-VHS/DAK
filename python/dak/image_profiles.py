"""Named, evidence-bounded disk-image layout profiles for Duck.

This validates a proposed layout only. It does not write a disk image, create a
GPT, inspect firmware, or claim that the resulting image will boot.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from .image_layout import LayoutError, validate_layout

_MIB = 1024 * 1024
_GIB = 1024 * _MIB

PROFILES: dict[str, dict[str, Any]] = {
    "duck-x86_64-workstation-v1": {
        "sector_size": 512,
        "minimum_partition_bytes": {
            "efi": 260 * _MIB,
            "boot": 64 * _MIB,
            "rootfs": 1 * _GIB,
        },
    }
}


def evaluate_image_profile(
    plan: dict[str, Any], profile: str = "duck-x86_64-workstation-v1"
) -> dict[str, Any]:
    """Return a deterministic set of checks for a named Duck image layout."""
    if profile not in PROFILES:
        raise ValueError(f"unknown image profile: {profile}")
    validate_layout(plan)
    specification = PROFILES[profile]
    partitions = {item["name"]: item for item in plan["partitions"]}
    checks: list[dict[str, Any]] = []

    actual_sector_size = plan.get("sector_size")
    expected_sector_size = specification["sector_size"]
    checks.append({
        "id": "sector-size",
        "passed": actual_sector_size == expected_sector_size,
        "expected": expected_sector_size,
        "actual": actual_sector_size,
    })

    for name, minimum in specification["minimum_partition_bytes"].items():
        partition = partitions.get(name)
        actual = partition["size_bytes"] if partition else None
        checks.append({
            "id": f"partition:{name}",
            "passed": actual is not None and actual >= minimum,
            "partition": name,
            "minimum_bytes": minimum,
            "actual_bytes": actual,
        })

    passed = all(item["passed"] for item in checks)
    return {
        "schema": "dak.image-profile-check.v1",
        "profile": profile,
        "passed": passed,
        "checks": checks,
        "write_performed": False,
        "gpt_created": False,
        "bootability_verified": False,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="python -m dak.image_profiles",
        description="Check a planned image against a named Duck layout profile.",
    )
    parser.add_argument("plan", type=Path, help="JSON file emitted by dak plan-image")
    parser.add_argument("--profile", choices=tuple(PROFILES),
                        default="duck-x86_64-workstation-v1")
    args = parser.parse_args(argv)
    try:
        if args.plan.is_symlink() or not args.plan.is_file():
            raise ValueError("plan must be a regular, non-symlink file")
        if args.plan.stat().st_size > 4 * 1024 * 1024:
            raise ValueError("plan exceeds the 4 MiB limit")
        plan = json.loads(args.plan.read_text(encoding="utf-8"))
        report = evaluate_image_profile(plan, args.profile)
    except (OSError, UnicodeError, json.JSONDecodeError, TypeError, ValueError, LayoutError) as error:
        print(f"dak image profile: {error}", file=sys.stderr)
        return 2
    print(json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2))
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
