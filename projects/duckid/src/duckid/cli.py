"""DuckID command line interface."""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
import webbrowser
from pathlib import Path
from typing import Sequence

from duckid.errors import DuckIDError, ProviderError
from duckid.bootstrap import run_github_app_bootstrap
from duckid.github import begin_device_authorization, fetch_user, wait_for_device_token
from duckid.github_app import fetch_installation
from duckid.sdk import get_access_token
from duckid.vault import CredentialVault


def _github_client_id() -> str:
    value = os.environ.get("DUCKID_GITHUB_CLIENT_ID", "").strip()
    if not value:
        raise ProviderError(
            "Set DUCKID_GITHUB_CLIENT_ID to the Client ID of your GitHub OAuth App."
        )
    return value


def _configure_github_app(args: argparse.Namespace) -> int:
    try:
        private_key = Path(args.private_key_file).expanduser().read_text(encoding="utf-8")
    except OSError as exc:
        raise ProviderError("Could not read the GitHub App private key file.") from exc

    if not args.app_id.isdigit() or not args.installation_id.isdigit():
        raise ProviderError("App ID and installation ID must be numeric.")
    if "-----BEGIN" not in private_key or "PRIVATE KEY-----" not in private_key:
        raise ProviderError("The selected file does not look like a PEM private key.")

    vault = CredentialVault()
    vault.put(
        "github-app",
        {
            "app_id": args.app_id,
            "installation_id": args.installation_id,
            "private_key": private_key,
        },
    )
    vault.delete("github-installation")
    print("GitHub App configured in the OS credential manager.")
    print("DuckID will mint and renew installation tokens automatically.")
    return 0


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
    print("GitHub user connected. Credentials saved in the OS credential manager.")
    return 0


def _status() -> int:
    vault = CredentialVault()
    app_configured = vault.get("github-app") is not None
    user_connected = vault.get("github") is not None
    if app_configured and (vault.get("github-app") or {}).get("installation_id"):
        print("GitHub: connected via GitHub App (non-interactive installation identity)")
    elif app_configured:
        print("GitHub: App created; installation still pending")
    elif user_connected:
        print("GitHub: connected via user OAuth")
    else:
        print("GitHub: not connected")
    return 0


def _whoami(provider: str) -> int:
    if provider != "github":
        raise ProviderError(f"Provider '{provider}' is not connected yet.")

    vault = CredentialVault()
    app_config = vault.get("github-app")
    if app_config is not None:
        installation_id = app_config.get("installation_id")
        if not isinstance(installation_id, str) or not installation_id.isdigit():
            raise ProviderError(
                "The GitHub App exists but is not installed yet. "
                "Finish 'duckid bootstrap github-app' in the waiting terminal."
            )
        installation = fetch_installation(
            str(app_config["app_id"]),
            installation_id,
            str(app_config["private_key"]),
        )
        account = installation.get("account") or {}
        account_name = account.get("login") or account.get("name") or "GitHub account"
        print(
            f"GitHub App installation for {account_name} "
            f"(installation {app_config['installation_id']})"
        )
        return 0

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


def _logout_github() -> int:
    vault = CredentialVault()
    removed = False
    for provider in ("github", "github-app", "github-installation"):
        removed = vault.delete(provider) or removed
    print("Local GitHub credentials removed." if removed else "GitHub was already disconnected.")
    print("To revoke the App completely, uninstall it from GitHub settings.")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="duckid",
        description="One local credential broker for integrated Duck applications.",
    )
    commands = parser.add_subparsers(dest="command_name", required=True)

    configure = commands.add_parser("configure", help="Configure a non-interactive provider.")
    configure_sub = configure.add_subparsers(dest="configure_provider", required=True)
    github_app = configure_sub.add_parser("github-app", help="Configure a GitHub App installation.")
    github_app.add_argument("--app-id", required=True)
    github_app.add_argument("--installation-id", required=True)
    github_app.add_argument("--private-key-file", required=True)

    bootstrap = commands.add_parser("bootstrap", help="Create and install the DuckID GitHub App.")
    bootstrap.add_subparsers(dest="bootstrap_provider", required=True).add_parser(
        "github-app", help="Create the private GitHub App and install it on selected repositories."
    )

    login = commands.add_parser("login", help="Connect a provider as a user.")
    login.add_argument("provider", choices=("github",))

    commands.add_parser("status", help="Show connected providers.")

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
        if args.command_name == "bootstrap" and args.bootstrap_provider == "github-app":
            return run_github_app_bootstrap()
        if args.command_name == "configure" and args.configure_provider == "github-app":
            return _configure_github_app(args)
        if args.command_name == "login":
            return _login_github()
        if args.command_name == "status":
            return _status()
        if args.command_name == "whoami":
            return _whoami(args.provider)
        if args.command_name == "run":
            return _run(args.provider, args.argv)
        if args.command_name == "logout":
            return _logout_github()
        parser.error("Unknown command.")
    except DuckIDError as exc:
        print(f"duckid: {exc}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
