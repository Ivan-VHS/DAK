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

    bav = commands.add_parser(
        "beelzebub",
        help="inspect, build and run the local Beelzebub endpoint scanner",
    )
    bav.add_argument("--app-dir", type=Path, help="explicit checked-in Beelzebub application directory")
    bav.add_argument("--cache-dir", type=Path, help="user-space directory for the built scanner JAR")
    bav_commands = bav.add_subparsers(dest="bav_command", required=True)
    bav_commands.add_parser("status", help="report scanner availability and enforcement boundaries")
    bav_build = bav_commands.add_parser("build", help="compile the checked-in Java 17+ scanner")
    bav_build.add_argument("--timeout", type=int, default=180)
    bav_scan = bav_commands.add_parser("scan", help="scan one explicitly selected directory")
    bav_scan.add_argument("target", type=Path)
    bav_scan.add_argument("--timeout", type=int, default=600)
    bav_scan.add_argument("--report", type=Path, help="write the JSON report to this path")
    bav_scan.add_argument("--no-build", action="store_true", help="refuse to compile if the scanner JAR is missing or stale")
    bav_self_test = bav_commands.add_parser("self-test", help="run the EICAR and scanner conformance checks")
    bav_self_test.add_argument("--timeout", type=int, default=60)
    bav_commands.add_parser("gui", help="open the Beelzebub AV user-space window")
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
    args = build_parser().parse_args(argv)
    if args.command == "beelzebub":
        from dak.beelzebub import BeelzebubError, BeelzebubWorkbench

        try:
            workbench = BeelzebubWorkbench(args.app_dir, cache_dir=args.cache_dir)
            if args.bav_command == "status":
                result = workbench.inspect()
                exit_code = 0
            elif args.bav_command == "build":
                artifact = workbench.build(timeout=args.timeout)
                result = {
                    "schema": "dak.beelzebub.build.v1",
                    "built": True,
                    "artifact": str(artifact),
                }
                exit_code = 0
            elif args.bav_command == "scan":
                exit_code, result = workbench.scan(
                    args.target,
                    timeout=args.timeout,
                    report_path=args.report,
                    build=not args.no_build,
                )
            elif args.bav_command == "self-test":
                result = workbench.self_test(timeout=args.timeout)
                exit_code = 0
            elif args.bav_command == "gui":
                result = workbench.launch_gui()
                exit_code = 0
            else:
                raise BeelzebubError("unsupported Beelzebub command")
            sys.stdout.write(json.dumps(result, ensure_ascii=False, sort_keys=True, indent=2) + "\n")
            return exit_code
        except (BeelzebubError, OSError, ValueError) as error:
            print(f"dak beelzebub: {error}", file=sys.stderr)
            return 2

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
