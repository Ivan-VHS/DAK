"""Command-line entry point for local archive maintenance."""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path

from .http_api import create_server
from .service import DigitalNecropolisService


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="dak-digital-necropolis")
    parser.add_argument("--root", required=True, type=Path, help="local archive root")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("init", help="initialize the archive database and object store")
    commands.add_parser("verify-chain", help="verify the append-only audit hash chain")
    serve = commands.add_parser("serve", help="run the authenticated loopback-only JSON API")
    serve.add_argument("--host", default="127.0.0.1")
    serve.add_argument("--port", type=int, default=8765)
    serve.add_argument("--token-env", default="DAK_DN_API_TOKEN",
                       help="environment variable holding a bearer token of at least 32 characters")
    serve.add_argument("--cors-origin", action="append", default=[],
                       help="exact local MORA origin, e.g. http://127.0.0.1:4173; repeat to allow additional local origins")
    args = parser.parse_args(argv)

    service = DigitalNecropolisService(args.root)
    if args.command == "serve":
        token = os.environ.get(args.token_env, "")
        try:
            server = create_server(service, host=args.host, port=args.port, token=token,
                                   allowed_origins=tuple(args.cors_origin))
        except ValueError as error:
            parser.error(str(error))
        print(json.dumps({"status":"listening","host":args.host,"port":server.server_address[1],
                          "health":"/health","authentication":"bearer-required"}, sort_keys=True), flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            return 130
        finally:
            server.server_close()
        return 0
    if args.command == "init":
        result = {"schema": "digital-necropolis.archive.v1", "initialized": True, "root": str(service.root)}
    else:
        result = service.verify_audit_chain()
    print(json.dumps(result, ensure_ascii=False, sort_keys=True))
    return 0 if result.get("valid", result.get("initialized", False)) else 2


if __name__ == "__main__":
    raise SystemExit(main())
