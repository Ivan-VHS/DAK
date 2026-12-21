"""Command-line entry point for Klipot."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from .core import aggregate_reports, center_status, load_external_report, scan_path


def _print(data: object, as_json: bool) -> None:
    if as_json:
        print(json.dumps(data, ensure_ascii=False, indent=2, sort_keys=True))
        return
    if isinstance(data, dict) and data.get("schema") == "klipot.center-status.v1":
        print("Klipot — Security Center")
        print(f"State: {data['overall_state']} (provider coverage "
              f"{data['coverage']['ready_components']}/{data['coverage']['total_components']})")
        print()
        for item in data["components"]:
            print(f"{item['component']}: {item['status']} — {item['provider']}")
            for finding in item.get("findings", []):
                print(f"  ! {finding.get('message', 'Review required')}")
        print()
        print(data["notice"])
        return
    print(json.dumps(data, ensure_ascii=False, indent=2))


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="klipot",
        description="Klipot local-first security center. Observation is read-only; no firewall rules or files are changed.",
    )
    subparsers = parser.add_subparsers(dest="command", required=True)

    status = subparsers.add_parser("status", help="Inspect antivirus and firewall provider readiness")
    status.add_argument("--json", action="store_true", help="Print machine-readable JSON")

    scan = subparsers.add_parser("scan", help="Run an on-demand scan with an installed host provider")
    scan.add_argument("path", type=Path, help="File or directory to scan")
    scan.add_argument("--timeout", type=int, default=600, help="Scan timeout in seconds (5..3600)")
    scan.add_argument("--json", action="store_true", help="Print machine-readable JSON")

    ingest = subparsers.add_parser("ingest", help="Import specialist JSON reports and aggregate their verdicts")
    ingest.add_argument("reports", nargs="+", type=Path)
    ingest.add_argument("--json", action="store_true", help="Print machine-readable JSON")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command == "status":
            _print(center_status(), args.json)
            return 0
        if args.command == "scan":
            report = scan_path(args.path, timeout=args.timeout)
            _print(report, args.json)
            if report["verdict"] == "review":
                return 1
            if report["verdict"] == "unknown" or report["status"] != "completed":
                return 2
            return 0
        if args.command == "ingest":
            reports = [load_external_report(path) for path in args.reports]
            _print(aggregate_reports(reports), args.json)
            return 0
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        print(f"klipot: {exc}", file=sys.stderr)
        return 2
    parser.error("unsupported command")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
