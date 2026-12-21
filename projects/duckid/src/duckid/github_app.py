"""Non-interactive GitHub App installation authentication."""

from __future__ import annotations

import json
import time
import urllib.error
import urllib.request
from datetime import datetime
from typing import Any, Callable

from duckid.errors import ProviderError

API_ROOT = "https://api.github.com"
API_VERSION = "2026-03-10"


def create_app_jwt(app_id: str, private_key: str) -> str:
    """Create a short-lived RS256 JWT for the GitHub App itself."""
    try:
        import jwt
    except ImportError as exc:
        raise ProviderError("Install DuckID's PyJWT dependency to use GitHub App mode.") from exc

    now = int(time.time())
    try:
        return str(
            jwt.encode(
                {"iat": now - 60, "exp": now + 540, "iss": app_id},
                private_key,
                algorithm="RS256",
            )
        )
    except Exception as exc:
        raise ProviderError(
            "Could not sign a GitHub App JWT. Check the App ID and private key."
        ) from exc


def _request_json(
    method: str,
    url: str,
    jwt_token: str,
    body: dict[str, Any] | None = None,
) -> dict[str, Any]:
    encoded = None if body is None else json.dumps(body).encode("utf-8")
    request = urllib.request.Request(
        url,
        data=encoded,
        headers={
            "Accept": "application/vnd.github+json",
            "Authorization": f"Bearer {jwt_token}",
            "X-GitHub-Api-Version": API_VERSION,
            "User-Agent": "DuckID/0.2",
            **({"Content-Type": "application/json"} if encoded is not None else {}),
        },
        method=method,
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        if exc.code in (401, 403, 404):
            raise ProviderError(
                f"GitHub App authentication failed (HTTP {exc.code}). "
                "Check App ID, installation ID, installation state, and permissions."
            ) from exc
        raise ProviderError(f"GitHub App request failed (HTTP {exc.code}).") from exc
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise ProviderError("Could not reach the GitHub API.") from exc
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProviderError("GitHub returned an unreadable App response.") from exc

    if not isinstance(payload, dict):
        raise ProviderError("GitHub returned an invalid App response.")
    return payload


def _expiry_timestamp(value: str) -> float:
    if not isinstance(value, str):
        raise ProviderError("GitHub returned a token without an expiry time.")
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
        if parsed.tzinfo is None:
            raise ValueError("Timezone is missing.")
        return parsed.timestamp()
    except ValueError as exc:
        raise ProviderError("GitHub returned an invalid token expiry time.") from exc


def create_installation_token(
    app_id: str,
    installation_id: str,
    private_key: str,
    post_json: Callable[[str, str], dict[str, Any]] | None = None,
) -> dict[str, Any]:
    """Mint an installation token; it expires after approximately one hour."""
    if not app_id.isdigit() or not installation_id.isdigit():
        raise ProviderError("GitHub App ID and installation ID must be numeric.")

    jwt_token = create_app_jwt(app_id, private_key)
    endpoint = f"{API_ROOT}/app/installations/{installation_id}/access_tokens"
    if post_json is None:
        post_json = lambda url, token: _request_json("POST", url, token, {})
    payload = post_json(endpoint, jwt_token)

    token = payload.get("token")
    if not isinstance(token, str) or not token:
        raise ProviderError("GitHub did not return an installation access token.")

    expires_at = _expiry_timestamp(payload.get("expires_at"))
    if expires_at <= time.time():
        raise ProviderError("GitHub returned an already-expired installation token.")

    return {
        "access_token": token,
        "expires_at": expires_at,
        "token_type": "bearer",
        "permissions": payload.get("permissions", {}),
        "repository_selection": payload.get("repository_selection"),
    }


def fetch_installation(
    app_id: str,
    installation_id: str,
    private_key: str,
) -> dict[str, Any]:
    """Read the installation identity without a human OAuth session."""
    jwt_token = create_app_jwt(app_id, private_key)
    return _request_json(
        "GET",
        f"{API_ROOT}/app/installations/{installation_id}",
        jwt_token,
    )
