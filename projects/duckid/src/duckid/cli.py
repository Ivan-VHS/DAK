"""DuckID command-line control plane."""
from __future__ import annotations
import argparse
import getpass
import json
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
from duckid.identity_store import IdentityStore
from duckid.oidc_client import LocalOIDCClient
from duckid.oidc_external import ExternalOIDCProvider
from duckid.oidc_server import DuckIDOIDCServer
from duckid.provider_catalog import ProviderCatalog
from duckid.sdk import get_access_token
from duckid.vault import CredentialVault


def _vault() -> CredentialVault:
    vault = CredentialVault()
    vault.check_available()
    return vault


def _configure_github_app(args: argparse.Namespace) -> int:
    try:
        private_key = Path(args.private_key_file).expanduser().read_text(encoding="utf-8")
    except OSError as exc:
        raise ProviderError("Could not read the GitHub App private key file.") from exc
    if not args.app_id.isdigit() or not args.installation_id.isdigit():
        raise ProviderError("App ID and installation ID must be numeric.")
    if "-----BEGIN" not in private_key or "PRIVATE KEY-----" not in private_key:
        raise ProviderError("The selected file does not look like a PEM private key.")
    vault = _vault()
    vault.put("github-app", {"app_id": args.app_id, "installation_id": args.installation_id, "private_key": private_key})
    vault.delete("github-installation")
    print("GitHub App configured in the OS credential manager.")
    return 0


def _login_github() -> int:
    client_id = os.environ.get("DUCKID_GITHUB_CLIENT_ID", "").strip()
    if not client_id:
        raise ProviderError("Set DUCKID_GITHUB_CLIENT_ID to your GitHub OAuth App Client ID.")
    scopes = os.environ.get("DUCKID_GITHUB_SCOPES", "read:user public_repo")
    authorization = begin_device_authorization(client_id, scopes)
    print("Approve DuckID at:", authorization.verification_uri)
    print("Device code:", authorization.user_code)
    try:
        webbrowser.open(authorization.verification_uri)
    except Exception:
        pass
    token_payload = wait_for_device_token(client_id, authorization)
    expires_at = time.time() + int(token_payload["expires_in"]) if token_payload.get("expires_in") else None
    _vault().put("github", {
        "access_token": token_payload["access_token"],
        "refresh_token": token_payload.get("refresh_token"),
        "expires_at": expires_at,
        "refresh_token_expires_in": token_payload.get("refresh_token_expires_in"),
        "token_type": token_payload.get("token_type", "bearer"),
        "scope": token_payload.get("scope", scopes),
    })
    print("GitHub user identity connected.")
    return 0


def _initialize_identity(args: argparse.Namespace) -> int:
    profile = IdentityStore(_vault()).initialize(args.name)
    print(f"DuckID local identity initialized: {profile['display_name']} ({profile['sub']})")
    print("This identity is stored in the OS credential manager and does not depend on a cloud provider.")
    return 0


def _register_app(args: argparse.Namespace) -> int:
    record = IdentityStore(_vault()).register_client(args.name, args.redirect_uri, args.scope)
    print(json.dumps({
        "client_id": record["client_id"],
        "client_name": record["client_name"],
        "redirect_uri": record["redirect_uri"],
        "scope": record["scope"],
    }, indent=2))
    print("The client ID is public configuration. The app must use Authorization Code + PKCE S256.")
    return 0


def _list_apps() -> int:
    print(json.dumps(IdentityStore(_vault()).list_clients(), ensure_ascii=False, indent=2))
    return 0


def _revoke_app(client_id: str) -> int:
    changed = IdentityStore(_vault()).revoke_client(client_id)
    print("Application revoked; local refresh grants removed." if changed else "Application was not active.")
    return 0


def _login_app(client_id: str) -> int:
    store = IdentityStore(_vault())
    client = store.get_client(client_id)
    if client is None:
        raise DuckIDError("Unknown or revoked local application.")
    token = LocalOIDCClient(client_id, client["redirect_uri"], store=store).get_access_token()
    print("Local DuckID sign-in completed. Token stored in the OS credential manager.")
    del token
    return 0


def _configure_provider(args: argparse.Namespace) -> int:
    secret = getpass.getpass("OIDC client secret (leave blank for a public PKCE client): ")
    record = ProviderCatalog(_vault()).configure(
        args.name, args.issuer, args.client_id, args.redirect_uri, args.scope, secret or None
    )
    print(json.dumps(record, ensure_ascii=False, indent=2))
    print(f"Provider configuration saved. Run 'duckid login {args.name}' to connect.")
    return 0


def _provider_list() -> int:
    print(json.dumps(ProviderCatalog(_vault()).list(), ensure_ascii=False, indent=2))
    return 0


def _provider_remove(name: str) -> int:
    catalog = ProviderCatalog(_vault())
    try:
        ExternalOIDCProvider(name, catalog).logout()
    except DuckIDError:
        pass
    removed = catalog.revoke(name)
    print("Provider disabled and local tokens removed." if removed else "Provider was not configured.")
    return 0


def _status() -> int:
    vault = _vault()
    store = IdentityStore(vault)
    status = store.status()
    github_app = vault.get("github-app")
    github_user = vault.get("github")
    status["github"] = (
        "app-installed" if github_app and github_app.get("installation_id")
        else "app-created-install-pending" if github_app
        else "user-oauth" if github_user else "not-connected"
    )
    status["external_oidc_providers"] = [item["name"] for item in ProviderCatalog(vault).list()]
    status["issuer"] = "http://127.0.0.1:8768" if status["identity_initialized"] else None
    print(json.dumps(status, ensure_ascii=False, indent=2))
    return 0


def _whoami(provider: str) -> int:
    if provider == "local":
        profile = IdentityStore(_vault()).profile()
        print(f"{profile['display_name']} ({profile['sub']})")
        return 0
    if provider == "github":
        vault = _vault()
        app_config = vault.get("github-app")
        if app_config is not None:
            installation_id = app_config.get("installation_id")
            if not isinstance(installation_id, str) or not installation_id.isdigit():
                raise ProviderError("GitHub App is not installed yet. Finish the App installation flow first.")
            installation = fetch_installation(str(app_config["app_id"]), installation_id, str(app_config["private_key"]))
            account = installation.get("account") or {}
            account_name = account.get("login") or account.get("name") or "GitHub account"
            print(f"GitHub App installation for {account_name} (installation {installation_id})")
            return 0
        profile = fetch_user(get_access_token(provider))
        print(f"{profile.get('name') or profile['login']} (@{profile['login']})")
        return 0
    result = ExternalOIDCProvider(provider, ProviderCatalog(_vault())).whoami()
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


def _login_provider(provider: str) -> int:
    if provider == "github":
        return _login_github()
    result = ExternalOIDCProvider(provider, ProviderCatalog(_vault())).login()
    print(f"Connected {provider}: {result.get('profile') or result.get('subject')}")
    return 0


def _logout(provider: str) -> int:
    vault = _vault()
    if provider == "github":
        removed = False
        for key in ("github", "github-app", "github-installation"):
            removed = vault.delete(key) or removed
        print("Local GitHub credentials removed." if removed else "GitHub was already disconnected.")
        return 0
    if provider == "local":
        raise DuckIDError("The local DuckID authority is the root identity. Revoke individual apps instead of logging out the authority.")
    removed = ExternalOIDCProvider(provider, ProviderCatalog(vault)).logout()
    print("Provider session removed." if removed else "No provider session was stored.")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="duckid", description="DuckID local identity authority and provider broker.")
    commands = parser.add_subparsers(dest="command_name", required=True)

    init = commands.add_parser("init", help="Create the independent local Duck identity.")
    init.add_argument("--name", required=True, help="Local profile display name")

    identity = commands.add_parser("identity", help="Manage the local Duck identity profile.")
    identity_commands = identity.add_subparsers(dest="identity_command", required=True)
    rename = identity_commands.add_parser("rename")
    rename.add_argument("--name", required=True)

    app = commands.add_parser("app", help="Register and control native Duck applications.")
    app_commands = app.add_subparsers(dest="app_command", required=True)
    register = app_commands.add_parser("register")
    register.add_argument("--name", required=True)
    register.add_argument("--redirect-uri", required=True)
    register.add_argument("--scope", nargs="+", default=["openid", "profile", "offline_access"])
    app_commands.add_parser("list")
    revoke = app_commands.add_parser("revoke")
    revoke.add_argument("client_id")
    login_app = app_commands.add_parser("login")
    login_app.add_argument("client_id")

    provider = commands.add_parser("provider", help="Add and manage external OIDC providers.")
    provider_commands = provider.add_subparsers(dest="provider_command", required=True)
    provider_add = provider_commands.add_parser("add")
    provider_add.add_argument("name")
    provider_add.add_argument("--issuer", required=True)
    provider_add.add_argument("--client-id", required=True)
    provider_add.add_argument("--redirect-uri", required=True)
    provider_add.add_argument("--scope", nargs="+", default=["openid", "profile", "email"])
    provider_commands.add_parser("list")
    provider_remove = provider_commands.add_parser("remove")
    provider_remove.add_argument("name")

    serve = commands.add_parser("serve", help="Run the local loopback-only DuckID OIDC authority.")
    serve.add_argument("--host", default="127.0.0.1")
    serve.add_argument("--port", type=int, default=8768)

    configure = commands.add_parser("configure", help="Configure a non-interactive provider.")
    configure_sub = configure.add_subparsers(dest="configure_provider", required=True)
    github_app = configure_sub.add_parser("github-app")
    github_app.add_argument("--app-id", required=True)
    github_app.add_argument("--installation-id", required=True)
    github_app.add_argument("--private-key-file", required=True)

    bootstrap = commands.add_parser("bootstrap", help="Create and install the DuckID GitHub App.")
    bootstrap.add_subparsers(dest="bootstrap_provider", required=True).add_parser("github-app")

    login = commands.add_parser("login", help="Connect an external provider.")
    login.add_argument("provider")
    commands.add_parser("status", help="Show the local identity and all active integrations.")

    whoami = commands.add_parser("whoami", help="Show the active identity.")
    whoami.add_argument("provider", help="local, github, or configured OIDC provider id")

    run = commands.add_parser("run", help="Run an integrated command with a provider token.")
    run.add_argument("provider")
    run.add_argument("argv", nargs=argparse.REMAINDER)

    logout = commands.add_parser("logout", help="Remove a provider session.")
    logout.add_argument("provider")
    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        if args.command_name == "init":
            return _initialize_identity(args)
        if args.command_name == "identity":
            profile = IdentityStore(_vault()).rename(args.name)
            print(f"Updated local identity: {profile['display_name']}")
            return 0
        if args.command_name == "app":
            if args.app_command == "register":
                return _register_app(args)
            if args.app_command == "list":
                return _list_apps()
            if args.app_command == "revoke":
                return _revoke_app(args.client_id)
            return _login_app(args.client_id)
        if args.command_name == "provider":
            if args.provider_command == "add":
                return _configure_provider(args)
            if args.provider_command == "list":
                return _provider_list()
            return _provider_remove(args.name)
        if args.command_name == "serve":
            DuckIDOIDCServer(IdentityStore(_vault()), args.host, args.port).serve_forever()
            return 0
        if args.command_name == "bootstrap":
            return run_github_app_bootstrap()
        if args.command_name == "configure":
            return _configure_github_app(args)
        if args.command_name == "login":
            return _login_provider(args.provider)
        if args.command_name == "status":
            return _status()
        if args.command_name == "whoami":
            return _whoami(args.provider)
        if args.command_name == "run":
            command = args.argv[1:] if args.argv and args.argv[0] == "--" else args.argv
            if not command:
                raise DuckIDError("Provide a command after '--'.")
            token = get_access_token(args.provider)
            env = os.environ.copy()
            env["DUCKID_TOKEN"] = token
            if args.provider == "github":
                env["GITHUB_TOKEN"] = token
                env["GH_TOKEN"] = token
            return int(subprocess.run(command, env=env, check=False).returncode)
        if args.command_name == "logout":
            return _logout(args.provider)
        parser.error("Unknown command.")
    except DuckIDError as exc:
        print(f"duckid: {exc}", file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
