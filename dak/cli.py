"""Command-line tools for safe DAK image-layout planning."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from dak.image_layout import LayoutError, plan_image, validate_layout
from dak.image_profiles import PROFILES, evaluate_image_profile


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dak",
        description="DAK build and image-layout planning utilities",
    )
    commands = parser.add_subparsers(dest="command", required=True)
    layout = commands.add_parser(
        "plan-image",
        aliases=["image-layout"],
        help="calculate a partition layout without writing a disk image",
    )
    layout.add_argument("components", type=Path, help="JSON file containing a components array")
    layout.add_argument("--sector-size", type=int, default=512)
    layout.add_argument("--alignment-bytes", type=int, default=1024 * 1024)
    layout.add_argument("--first-usable-byte", type=int, default=1024 * 1024)
    layout.add_argument("--output", type=Path, help="optional JSON output path")
    profile = commands.add_parser("image-profile", aliases=["check-profile"], help="check a planned layout against a named Duck image profile")
    profile.add_argument("plan", type=Path, help="JSON plan emitted by plan-image")
    profile.add_argument("--profile", choices=tuple(PROFILES), default="duck-x86_64-workstation-v1")
    return parser


def _load_components(path: Path) -> list[dict[str, Any]]:
    if path.is_symlink() or not path.is_file():
        raise ValueError("components input must be a regular, non-symlink file")
    if path.stat().st_size > 1024 * 1024:
        raise ValueError("components input exceeds 1 MiB")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as error:
        raise ValueError(f"cannot read components JSON: {error}") from error
    components = payload.get("components") if isinstance(payload, dict) else payload
    if not isinstance(components, list):
        raise ValueError("components input must be an array or an object with a components array")
    return components


def main(argv: list[str] | None = None) -> int:
    arguments = list(sys.argv[1:] if argv is None else argv)
    if arguments and arguments[0] == "illidia":
        from dak.illidia import main as illidia_main
        return illidia_main(arguments[1:])
    args = build_parser().parse_args(arguments)
    try:
        if args.command in {"image-profile", "check-profile"}:
            if args.plan.is_symlink() or not args.plan.is_file():
                raise ValueError("plan input must be a regular, non-symlink file")
            if args.plan.stat().st_size > 4 * 1024 * 1024:
                raise ValueError("plan input exceeds 4 MiB")
            plan = json.loads(args.plan.read_text(encoding="utf-8"))
            report = evaluate_image_profile(plan, args.profile)
            rendered = json.dumps(report, ensure_ascii=False, sort_keys=True, indent=2) + "\n"
            sys.stdout.write(rendered)
            return 0 if report["passed"] else 1

        components = _load_components(args.components)
        result = plan_image(
            components,
            sector_size=args.sector_size,
            alignment_bytes=args.alignment_bytes,
            first_usable_byte=args.first_usable_byte,
        )
        validate_layout(result)
        rendered = json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2) + "\n"
        if args.output:
            if args.output.is_symlink() or not args.output.parent.is_dir():
                raise ValueError("output must be a regular path in an existing directory")
            args.output.write_text(rendered, encoding="utf-8", newline="\n")
        sys.stdout.write(rendered)
    except (OSError, TypeError, ValueError, LayoutError) as error:
        print(f"dak: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
