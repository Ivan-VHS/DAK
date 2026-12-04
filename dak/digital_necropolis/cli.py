"""Command-line entry point for local archive maintenance."""
from __future__ import annotations

import argparse
import json
from pathlib import Path

from .service import DigitalNecropolisService


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dak-digital-necropolis")
    parser.add_argument("--root", required=True, type=Path, help="local archive root")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("init", help="initialize the archive database and object store")
    commands.add_parser("verify-chain", help="verify the append-only audit hash chain")
    args = parser.parse_args(argv)

    service = DigitalNecropolisService(args.root)
    if args.command == "init":
        result = {"schema": "digital-necropolis.archive.v1", "initialized": True, "root": str(service.root)}
    else:
        result = service.verify_audit_chain()
    print(json.dumps(result, ensure_ascii=False, sort_keys=True))
    return 0 if result.get("valid", result.get("initialized", False)) else 2


if __name__ == "__main__":
    raise SystemExit(main())
