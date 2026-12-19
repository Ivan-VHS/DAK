"""DuckID command line interface."""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
import webbrowser
from typing import Sequence

from duckid.errors import DuckIDError, ProviderError
from duckid.github import (
    begin_device_authorization,
    fetch_user,
    wait_for_device_token,
)
from duckid.sdk import get_access_token
from duckid.vault import CredentialVault


def _github_client_id() -> str:
    value = os.environ.get("DUCKID_GITHUB_CLIENT_ID", "").strip()
    if not value:
        raise ProviderError(
            "Set DUCKID_GITHUB_CLIENT_ID to the Client ID of your GitHub OAuth App."
        )
    return value


def _login_github() -> int:
    client_id = _github_client_id()
    scopes = os.environ.get("DUCKID_GITHUB_SCOPES", "read:user public_repo")
    authorization = begin_device_authorization(client_id, scopes)

    print("Approve DuckID in your browser:")
    print(f"  {authorization.verification_uri}")
    print(f"  Code: {authorization.user_code}")
    try:
        webbrowser.open(authorization.verification_uri)
    except Exception:
        pass

    print("Waiting for GitHub authorization...")
    token_payload = wait_for_device_token(client_id, authorization)
    expires_at = None
    if token_payload.get("expires_in") is not None:
        expires_at = time.time() + int(token_payload["expires_in"])

    credential = {
        "access_token": token_payload["access_token"],
        "refresh_token": token_payload.get("refresh_token"),
        "expires_at": expires_at,
        "refresh_token_expires_in": token_payload.get("refresh_token_expires_in"),
        "token_type": token_payload.get("token_type", "bearer"),
        "scope": token_payload.get("scope", scopes),
    }
    CredentialVault().put("github", credential)
    print("GitHub connected. Credentials saved in the OS credential manager.")
    return 0


def _status() -> int:
    vault = CredentialVault()
    connected = vault.get("github") is not None
    print(f"GitHub: {'connected' if connected else 'not connected'}")
    return 0


def _whoami(provider: str) -> int:
    if provider != "github":
        raise ProviderError(f"Provider '{provider}' is not connected yet.")
    profile = fetch_user(get_access_token(provider))
    name = profile.get("name") or profile["login"]
    print(f"{name} (@{profile['login']})")
    return 0


def _run(provider: str, command: list[str]) -> int:
    if provider != "github":
        raise ProviderError(f"Provider '{provider}' is not connected yet.")
    if command and command[0] == "--":
        command = command[1:]
    if not command:
        raise ProviderError("Provide a command after '--'.")
    token = get_access_token(provider)
    environment = os.environ.copy()
    environment["GITHUB_TOKEN"] = token
    environment["GH_TOKEN"] = token
    completed = subprocess.run(command, env=environment, check=False)
    return int(completed.returncode)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="duckid",
        description="One local credential broker for integrated Duck applications.",
    )
    commands = parser.add_subparsers(dest="command_name", required=True)

    login = commands.add_parser("login", help="Connect a provider once.")
    login.add_argument("provider", choices=("github",))

    status = commands.add_parser("status", help="Show connected providers.")
    status.set_defaults(action="status")

    whoami = commands.add_parser("whoami", help="Show the active provider identity.")
    whoami.add_argument("provider", choices=("github",))

    run = commands.add_parser("run", help="Run an integrated command with a provider token.")
    run.add_argument("provider", choices=("github",))
    run.add_argument("argv", nargs=argparse.REMAINDER)

    logout = commands.add_parser("logout", help="Disconnect a provider.")
    logout.add_argument("provider", choices=("github",))
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command_name == "login":
            return _login_github()
        if args.command_name == "status":
            return _status()
        if args.command_name == "whoami":
            return _whoami(args.provider)
        if args.command_name == "run":
            return _run(args.provider, args.argv)
        if args.command_name == "logout":
            removed = CredentialVault().delete(args.provider)
            print("GitHub disconnected." if removed else "GitHub was already disconnected.")
            return 0
        parser.error("Unknown command.")
    except DuckIDError as exc:
        print(f"duckid: {exc}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
