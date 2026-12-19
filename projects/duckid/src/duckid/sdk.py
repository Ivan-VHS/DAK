"""Small integration surface for Duck applications."""

from __future__ import annotations

import os
import time
from typing import Any

from duckid.errors import ProviderError
from duckid.github import refresh_access_token
from duckid.vault import CredentialVault


def _expiry_timestamp(payload: dict[str, Any]) -> float | None:
    value = payload.get("expires_in")
    if value is None:
        return None
    try:
        seconds = int(value)
    except (TypeError, ValueError):
        return None
    return time.time() + max(0, seconds)


def get_access_token(provider: str) -> str:
    """Return a valid provider token in memory, refreshing it when possible."""
    if provider != "github":
        raise ProviderError(f"Provider '{provider}' is not connected yet.")

    client_id = os.environ.get("DUCKID_GITHUB_CLIENT_ID", "").strip()
    credential = CredentialVault().get(provider)
    if credential is None:
        raise ProviderError("GitHub is not connected. Run 'duckid login github' first.")

    expires_at = credential.get("expires_at")
    if expires_at is not None:
        try:
            is_near_expiry = float(expires_at) <= time.time() + 90
        except (TypeError, ValueError):
            raise ProviderError("Stored credential expiry is invalid. Sign in again.")
        if is_near_expiry:
            refresh_token = credential.get("refresh_token")
            if not refresh_token or not client_id:
                raise ProviderError(
                    "GitHub access token is expired or expiring. Run 'duckid login github'."
                )
            refreshed = refresh_access_token(client_id, str(refresh_token))
            credential = {
                "access_token": refreshed["access_token"],
                "refresh_token": refreshed.get("refresh_token", refresh_token),
                "expires_at": _expiry_timestamp(refreshed),
                "refresh_token_expires_in": refreshed.get("refresh_token_expires_in"),
                "token_type": refreshed.get("token_type", "bearer"),
                "scope": refreshed.get("scope", credential.get("scope", "")),
            }
            CredentialVault().put(provider, credential)

    token = credential.get("access_token")
    if not isinstance(token, str) or not token:
        raise ProviderError("Stored GitHub credential is invalid. Sign in again.")
    return token
