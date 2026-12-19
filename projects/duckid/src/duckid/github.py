"""GitHub OAuth Device Flow and small API helpers."""

from __future__ import annotations

import json
import time
import urllib.error
import urllib.parse
import urllib.request
from dataclasses import dataclass
from typing import Any, Callable

from duckid.errors import ProviderError

DEVICE_CODE_URL = "https://github.com/login/device/code"
ACCESS_TOKEN_URL = "https://github.com/login/oauth/access_token"
API_USER_URL = "https://api.github.com/user"
DEVICE_GRANT = "urn:ietf:params:oauth:grant-type:device_code"


@dataclass(frozen=True)
class DeviceAuthorization:
    device_code: str
    user_code: str
    verification_uri: str
    expires_in: int
    interval: int


def _post_form(url: str, values: dict[str, str]) -> dict[str, Any]:
    body = urllib.parse.urlencode(values).encode("utf-8")
    request = urllib.request.Request(
        url,
        data=body,
        headers={
            "Accept": "application/json",
            "Content-Type": "application/x-www-form-urlencoded",
            "User-Agent": "DuckID/0.1",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        raise ProviderError(f"GitHub authorization request failed (HTTP {exc.code}).") from exc
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise ProviderError("Could not reach GitHub. Check the network and try again.") from exc
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProviderError("GitHub returned an unreadable authorization response.") from exc

    if not isinstance(payload, dict):
        raise ProviderError("GitHub returned an invalid authorization response.")
    return payload


def begin_device_authorization(
    client_id: str,
    scopes: str = "read:user public_repo",
    post_form: Callable[[str, dict[str, str]], dict[str, Any]] = _post_form,
) -> DeviceAuthorization:
    if not client_id.strip():
        raise ProviderError("Set DUCKID_GITHUB_CLIENT_ID before signing in.")
    values = {"client_id": client_id}
    if scopes.strip():
        values["scope"] = scopes.strip()
    payload = post_form(DEVICE_CODE_URL, values)

    if payload.get("error"):
        raise ProviderError(_provider_error(payload))
    try:
        authorization = DeviceAuthorization(
            device_code=str(payload["device_code"]),
            user_code=str(payload["user_code"]),
            verification_uri=str(payload["verification_uri"]),
            expires_in=int(payload["expires_in"]),
            interval=max(1, int(payload.get("interval", 5))),
        )
    except (KeyError, TypeError, ValueError) as exc:
        raise ProviderError("GitHub returned an incomplete device authorization.") from exc

    if not authorization.device_code or not authorization.user_code:
        raise ProviderError("GitHub returned an empty device authorization code.")
    if authorization.expires_in <= 0:
        raise ProviderError("GitHub returned an expired device authorization.")
    if authorization.verification_uri != "https://github.com/login/device":
        raise ProviderError("GitHub returned an unexpected verification address.")
    return authorization


def _provider_error(payload: dict[str, Any]) -> str:
    error = str(payload.get("error", "unknown_error"))
    messages = {
        "authorization_pending": "Authorization is still pending.",
        "slow_down": "GitHub asked the client to slow down polling.",
        "expired_token": "The device code expired. Start a new login.",
        "access_denied": "GitHub authorization was denied.",
        "device_flow_disabled": "Enable Device Flow in the GitHub App/OAuth App settings.",
    }
    return messages.get(error, f"GitHub authorization failed ({error}).")


def wait_for_device_token(
    client_id: str,
    authorization: DeviceAuthorization,
    post_form: Callable[[str, dict[str, str]], dict[str, Any]] = _post_form,
    sleep: Callable[[float], None] = time.sleep,
    monotonic: Callable[[], float] = time.monotonic,
) -> dict[str, Any]:
    deadline = monotonic() + authorization.expires_in
    interval = authorization.interval

    while monotonic() < deadline:
        sleep(min(interval, max(0.0, deadline - monotonic())))
        payload = post_form(
            ACCESS_TOKEN_URL,
            {
                "client_id": client_id,
                "device_code": authorization.device_code,
                "grant_type": DEVICE_GRANT,
            },
        )
        if isinstance(payload.get("access_token"), str) and payload["access_token"]:
            return payload

        error = str(payload.get("error", ""))
        if error == "authorization_pending":
            continue
        if error == "slow_down":
            interval += 5
            continue
        raise ProviderError(_provider_error(payload))

    raise ProviderError("GitHub device authorization timed out. Start a new login.")


def refresh_access_token(
    client_id: str,
    refresh_token: str,
    post_form: Callable[[str, dict[str, str]], dict[str, Any]] = _post_form,
) -> dict[str, Any]:
    payload = post_form(
        ACCESS_TOKEN_URL,
        {
            "client_id": client_id,
            "grant_type": "refresh_token",
            "refresh_token": refresh_token,
        },
    )
    if payload.get("error") or not payload.get("access_token"):
        raise ProviderError(_provider_error(payload))
    return payload


def fetch_user(access_token: str) -> dict[str, Any]:
    request = urllib.request.Request(
        API_USER_URL,
        headers={
            "Accept": "application/vnd.github+json",
            "Authorization": f"Bearer {access_token}",
            "X-GitHub-Api-Version": "2022-11-28",
            "User-Agent": "DuckID/0.1",
        },
    )
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        if exc.code == 401:
            raise ProviderError("GitHub rejected the stored credential. Sign in again.") from exc
        raise ProviderError(f"GitHub profile request failed (HTTP {exc.code}).") from exc
    except (urllib.error.URLError, TimeoutError, OSError) as exc:
        raise ProviderError("Could not reach the GitHub API.") from exc
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProviderError("GitHub returned an unreadable profile response.") from exc

    if not isinstance(payload, dict) or not isinstance(payload.get("login"), str):
        raise ProviderError("GitHub returned an invalid profile response.")
    return payload
