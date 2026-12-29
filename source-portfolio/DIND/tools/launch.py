#!/usr/bin/env python3
"""Start the DIND local-only browser editor preview."""

from __future__ import annotations

import argparse
import socket
import threading
import webbrowser
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
APP_DIR = ROOT / "app"


class LocalOnlyServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True


def available_port(host: str, requested: int) -> int:
    if requested:
        with socket.socket() as sock:
            sock.bind((host, requested))
        return requested
    with socket.socket() as sock:
        sock.bind((host, 0))
        return int(sock.getsockname()[1])


def main() -> int:
    parser = argparse.ArgumentParser(description="Run the DIND local editor.")
    parser.add_argument("--host", default="127.0.0.1", help="Loopback only by default.")
    parser.add_argument("--port", type=int, default=0, help="Use 0 for an available local port.")
    parser.add_argument("--no-browser", action="store_true", help="Do not open a browser window.")
    args = parser.parse_args()

    if args.host not in {"127.0.0.1", "localhost", "::1"}:
        parser.error("DIND preview is local-only; bind to loopback.")
    if not APP_DIR.is_dir():
        raise SystemExit(f"Application directory not found: {APP_DIR}")

    port = available_port(args.host, args.port)
    handler = lambda *a, **kw: SimpleHTTPRequestHandler(*a, directory=str(APP_DIR), **kw)
    server = LocalOnlyServer((args.host, port), handler)
    url = f"http://{args.host}:{port}/"
    print(f"DIND local preview: {url}")
    print("Press Ctrl+C to stop. Source media is not uploaded.")

    if not args.no_browser:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()

    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        print("\nStopping DIND preview.")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
