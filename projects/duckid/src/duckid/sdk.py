"""Shared token access for trusted Duck applications."""
from __future__ import annotations

import os
import time
from typing import Any

from duckid.errors import ProviderError
from duckid.github import refresh_access_token
from duckid.github_app import create_installation_token
from duckid.identity_store import IdentityStore
from duckid.oidc_client import LocalOIDCClient
from duckid.oidc_external import ExternalOIDCProvider
from duckid.provider_catalog import ProviderCatalog
from duckid.vault import CredentialVault


def _expiry_timestamp(payload: dict[str, Any]) -> float | None:
    value = payload.get("expires_in")
    if value is None:
        return None
    try:
        return time.time() + max(0, int(value))
    except (TypeError, ValueError):
        return None


def _github_app_token(vault: CredentialVault, app_config: dict[str, Any]) -> str:
    cached = vault.get("github-installation")
    if cached is not None:
        try:
            if float(cached.get("expires_at", 0)) > time.time() + 120:
                token = cached.get("access_token")
                if isinstance(token, str) and token:
                    return token
        except (TypeError, ValueError):
            pass
    app_id = str(app_config.get("app_id", "")).strip()
    installation_id = str(app_config.get("installation_id", "")).strip()
    private_key = app_config.get("private_key")
    if not app_id.isdigit() or not installation_id.isdigit() or not isinstance(private_key, str):
        raise ProviderError("The saved GitHub App configuration is invalid. Configure it again.")
    token_record = create_installation_token(app_id, installation_id, private_key)
    vault.put("github-installation", token_record)
    return str(token_record["access_token"])


def get_access_token(provider: str) -> str:
    """Get an in-memory token for GitHub or a configured external OIDC provider."""
    vault = CredentialVault()
    if provider == "github":
        app_config = vault.get("github-app")
        if app_config is not None:
            return _github_app_token(vault, app_config)
        client_id = os.environ.get("DUCKID_GITHUB_CLIENT_ID", "").strip()
        credential = vault.get("github")
        if credential is None:
            raise ProviderError("GitHub is not connected. Configure a GitHub App or run 'duckid login github'.")
        expires_at = credential.get("expires_at")
        if expires_at is not None:
            try:
                near_expiry = float(expires_at) <= time.time() + 90
            except (TypeError, ValueError):
                raise ProviderError("Stored GitHub credential expiry is invalid. Sign in again.")
            if near_expiry:
                refresh_token = credential.get("refresh_token")
                if not refresh_token or not client_id:
                    raise ProviderError("GitHub access token is expired or expiring. Run 'duckid login github'.")
                refreshed = refresh_access_token(client_id, str(refresh_token))
                credential = {
                    "access_token": refreshed["access_token"],
                    "refresh_token": refreshed.get("refresh_token", refresh_token),
                    "expires_at": _expiry_timestamp(refreshed),
                    "refresh_token_expires_in": refreshed.get("refresh_token_expires_in"),
                    "token_type": refreshed.get("token_type", "bearer"),
                    "scope": refreshed.get("scope", credential.get("scope", "")),
                }
                vault.put("github", credential)
        token = credential.get("access_token")
        if not isinstance(token, str) or not token:
            raise ProviderError("Stored GitHub credential is invalid. Sign in again.")
        return token
    return ExternalOIDCProvider(provider, ProviderCatalog(vault)).access_token()


def get_local_access_token(client_id: str, redirect_uri: str, *, issuer: str | None = None) -> str:
    """Obtain a short-lived token for a registered native Duck application.

    Starts the local DuckID issuer if it is not already running. First use asks
    the local user to approve the app; later use silently rotates refresh tokens.
    """
    return LocalOIDCClient(client_id, redirect_uri, issuer=issuer, store=IdentityStore()).get_access_token()
