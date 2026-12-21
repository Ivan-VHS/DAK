#!/usr/bin/env python3
"""TLS-verifying HTTP health probe for the self-hosted Forgejo endpoint."""
from __future__ import annotations

import argparse
import json
import ssl
import sys
from pathlib import Path
from urllib.error import URLError
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]


def read_env() -> dict[str, str]:
    values: dict[str, str] = {}
    for raw in (ROOT / ".env").read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            raise ValueError("invalid .env line")
        key, value = line.split("=", 1)
        if key in values:
            raise ValueError(f"duplicate .env key: {key}")
        values[key] = value
    return values


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", help="override base URL; normally read from .env")
    parser.add_argument("--ca", type=Path, help="trusted Caddy root CA PEM file")
    parser.add_argument("--timeout", type=float, default=8.0)
    args = parser.parse_args()

    try:
        values = read_env()
        base = (args.url or values["FORGEJO_ROOT_URL"]).rstrip("/")
        if not base.startswith("https://"):
            raise ValueError("health URL must use HTTPS")
        context = ssl.create_default_context(cafile=str(args.ca) if args.ca else None)
        request = Request(base + "/api/healthz", headers={"Accept": "application/json"})
        with urlopen(request, context=context, timeout=args.timeout) as response:
            payload = response.read(65536).decode("utf-8", errors="strict")
            if response.status != 200:
                raise ValueError(f"health endpoint returned HTTP {response.status}")
        try:
            body = json.loads(payload)
        except json.JSONDecodeError:
            body = {"response": payload[:200]}
        print(json.dumps({"ok": True, "url": base, "health": body}, ensure_ascii=False))
        return 0
    except (OSError, KeyError, ValueError, URLError, ssl.SSLError) as exc:
        print(f"Forgejo healthcheck failed: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
