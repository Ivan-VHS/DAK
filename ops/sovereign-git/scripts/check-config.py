#!/usr/bin/env python3
"""Validate deployment inputs before Docker Compose receives them."""
from __future__ import annotations

import os
import re
import stat
import sys
from pathlib import Path
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]
ENV_FILE = ROOT / ".env"
DIGEST_IMAGE = re.compile(r"^[^\s@]+@sha256:[0-9a-f]{64}$")
HOST = re.compile(r"^(?=.{1,253}$)(?:[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?\.)+[A-Za-z]{2,63}$")
IDENTIFIER = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def fail(message: str) -> None:
    raise ValueError(message)


def read_env(path: Path) -> dict[str, str]:
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        fail("missing .env; copy .env.example and protect it with chmod 600")
    values: dict[str, str] = {}
    for number, raw in enumerate(lines, 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            fail(f".env line {number} is not KEY=VALUE")
        key, value = line.split("=", 1)
        if not IDENTIFIER.fullmatch(key) or not value or value != value.strip():
            fail(f".env line {number} has an invalid key or empty/padded value")
        if key in values:
            fail(f".env contains duplicate key {key}")
        if any(ord(char) < 32 for char in value):
            fail(f".env value for {key} contains a control character")
        values[key] = value
    return values


def validate(values: dict[str, str], env_file: Path = ENV_FILE) -> None:
    required = {
        "FORGEJO_IMAGE", "POSTGRES_IMAGE", "CADDY_IMAGE",
        "FORGEJO_DOMAIN", "FORGEJO_ROOT_URL", "FORGEJO_ACTIONS_URL",
        "POSTGRES_DB", "POSTGRES_USER", "POSTGRES_PASSWORD",
        "FORGEJO_ADMIN_USER", "FORGEJO_ADMIN_EMAIL", "FORGEJO_ADMIN_PASSWORD",
    }
    missing = sorted(required - values.keys())
    if missing:
        fail("missing required .env keys: " + ", ".join(missing))

    for name in ("FORGEJO_IMAGE", "POSTGRES_IMAGE", "CADDY_IMAGE"):
        if not DIGEST_IMAGE.fullmatch(values[name]):
            fail(f"{name} must be a full image reference pinned by sha256 digest")

    for name in ("POSTGRES_PASSWORD", "FORGEJO_ADMIN_PASSWORD"):
        value = values[name]
        if len(value) < 64 or "REPLACE" in value.upper():
            fail(f"{name} must be a separately generated secret of at least 64 characters")
    if values["POSTGRES_PASSWORD"] == values["FORGEJO_ADMIN_PASSWORD"]:
        fail("database and administrator passwords must be different")

    domain = values["FORGEJO_DOMAIN"].lower()
    if not HOST.fullmatch(domain):
        fail("FORGEJO_DOMAIN must be a fully qualified DNS hostname")

    root_url = urlsplit(values["FORGEJO_ROOT_URL"])
    actions_url = urlsplit(values["FORGEJO_ACTIONS_URL"])
    for name, parsed in (("FORGEJO_ROOT_URL", root_url), ("FORGEJO_ACTIONS_URL", actions_url)):
        if parsed.scheme != "https" or parsed.hostname is None:
            fail(f"{name} must be an absolute HTTPS URL")
        if parsed.username or parsed.password or parsed.query or parsed.fragment:
            fail(f"{name} must not contain credentials, query parameters or fragments")
        if parsed.hostname.lower() != domain or parsed.path not in ("", "/"):
            fail(f"{name} must use FORGEJO_DOMAIN and the root path")
    if (root_url.hostname, root_url.port) != (actions_url.hostname, actions_url.port):
        fail("FORGEJO_ACTIONS_URL must use the same origin as FORGEJO_ROOT_URL")

    for name in ("POSTGRES_DB", "POSTGRES_USER", "FORGEJO_ADMIN_USER"):
        if not IDENTIFIER.fullmatch(values[name]):
            fail(f"{name} contains unsupported characters")
    if "@" not in values["FORGEJO_ADMIN_EMAIL"]:
        fail("FORGEJO_ADMIN_EMAIL must be a valid email address")

    if "FORGEJO_SSH_PORT" in values and (
        not values["FORGEJO_SSH_PORT"].isdigit()
        or not 1 <= int(values["FORGEJO_SSH_PORT"]) <= 65535
    ):
        fail("FORGEJO_SSH_PORT must be a TCP port from 1 through 65535")

    if os.name != "nt":
        mode = stat.S_IMODE(env_file.stat().st_mode)
        if mode & 0o077:
            fail(".env must not be accessible to group or other users; run chmod 600 .env")


def main() -> int:
    try:
        values = read_env(ENV_FILE)
        validate(values)
        print("sovereign-git config: valid")
        return 0
    except (ValueError, OSError) as exc:
        print(f"sovereign-git config: invalid: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
