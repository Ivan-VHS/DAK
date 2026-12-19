"""Local identity and native application registry for DuckID."""
from __future__ import annotations

import hashlib
import re
import secrets
import threading
import uuid
from datetime import datetime, timezone
from typing import Any
from urllib.parse import urlsplit

from duckid.errors import DuckIDError
from duckid.vault import CredentialVault

_CLIENT_ID = re.compile(r"^duck_[A-Za-z0-9_-]{24,80}$")
_APP_NAME = re.compile(r"^[A-Za-z0-9][A-Za-z0-9 ._-]{0,63}$")
_CLIENT_SCOPES = {"openid", "profile", "offline_access"}
_STORE_LOCK = threading.RLock()


def utc_timestamp() -> int:
    return int(datetime.now(timezone.utc).timestamp())


def validate_loopback_redirect(uri: str) -> str:
    """Allow only exact HTTP loopback callbacks for installed native apps."""
    if not isinstance(uri, str) or len(uri) > 512:
        raise DuckIDError("Redirect URI must be a short loopback HTTP URL.")
    parsed = urlsplit(uri)
    if parsed.scheme != "http" or parsed.hostname != "127.0.0.1":
        raise DuckIDError("Native application redirects must use numeric loopback address 127.0.0.1.")
    if parsed.username or parsed.password or parsed.query or parsed.fragment:
        raise DuckIDError("Redirect URI cannot contain credentials, query strings or fragments.")
    try:
        port = parsed.port
    except ValueError as exc:
        raise DuckIDError("Redirect URI has an invalid port.") from exc
    if port is None or not 1024 <= port <= 65535:
        raise DuckIDError("Redirect URI must specify a non-privileged port (1024-65535).")
    if not parsed.path.startswith("/") or ".." in parsed.path.split("/"):
        raise DuckIDError("Redirect URI path is invalid.")
    return uri


class IdentityStore:
    """Persistent identity metadata and client grants backed only by OS keyring."""

    def __init__(self, vault: CredentialVault | None = None) -> None:
        self.vault = vault or CredentialVault()

    def initialize(self, display_name: str) -> dict[str, Any]:
        self.vault.check_available()
        name = display_name.strip() if isinstance(display_name, str) else ""
        if not _APP_NAME.fullmatch(name):
            raise DuckIDError("Display name must be 1-64 letters, numbers, spaces, dots, dashes or underscores.")
        with _STORE_LOCK:
            current = self.vault.get("duckid-profile")
            if current is not None:
                raise DuckIDError("A DuckID local identity already exists. Use 'duckid identity rename' to change its name.")
            profile = {
                "sub": str(uuid.uuid4()),
                "display_name": name,
                "preferred_username": re.sub(r"[^a-z0-9]+", "-", name.casefold()).strip("-") or "duck-user",
                "created_at": utc_timestamp(),
                "schema_version": 1,
            }
            self.vault.put("duckid-profile", profile)
            return profile

    def rename(self, display_name: str) -> dict[str, Any]:
        name = display_name.strip() if isinstance(display_name, str) else ""
        if not _APP_NAME.fullmatch(name):
            raise DuckIDError("Display name must be 1-64 letters, numbers, spaces, dots, dashes or underscores.")
        with _STORE_LOCK:
            profile = self.profile()
            profile["display_name"] = name
            profile["preferred_username"] = re.sub(r"[^a-z0-9]+", "-", name.casefold()).strip("-") or "duck-user"
            self.vault.put("duckid-profile", profile)
            return profile

    def profile(self) -> dict[str, Any]:
        profile = self.vault.get("duckid-profile")
        if not profile or not isinstance(profile.get("sub"), str):
            raise DuckIDError("No local DuckID identity exists. Run 'duckid init --name <name>' first.")
        return profile

    def list_clients(self) -> list[dict[str, Any]]:
        clients = self.vault.get("oidc-clients") or {"items": []}
        return [item for item in clients.get("items", []) if isinstance(item, dict)]

    def register_client(self, name: str, redirect_uri: str, scopes: list[str] | None = None) -> dict[str, Any]:
        self.profile()
        clean_name = name.strip() if isinstance(name, str) else ""
        if not _APP_NAME.fullmatch(clean_name):
            raise DuckIDError("Application name must be 1-64 safe characters.")
        callback = validate_loopback_redirect(redirect_uri)
        selected = sorted(set(scopes or ["openid", "profile", "offline_access"]))
        if not selected or "openid" not in selected or not set(selected).issubset(_CLIENT_SCOPES):
            raise DuckIDError("Allowed local OIDC scopes are 'openid', 'profile' and 'offline_access'; openid is required.")
        with _STORE_LOCK:
            record = {
                "client_id": "duck_" + secrets.token_urlsafe(24),
                "client_name": clean_name,
                "redirect_uri": callback,
                "scope": selected,
                "created_at": utc_timestamp(),
                "enabled": True,
            }
            current = self.vault.get("oidc-clients") or {"items": []}
            items = [item for item in current.get("items", []) if isinstance(item, dict)]
            items.append(record)
            self.vault.put("oidc-clients", {"schema_version": 1, "items": items})
            return record

    def get_client(self, client_id: str) -> dict[str, Any] | None:
        if not isinstance(client_id, str) or not _CLIENT_ID.fullmatch(client_id):
            return None
        return next((item for item in self.list_clients() if item.get("client_id") == client_id and item.get("enabled") is True), None)

    def revoke_client(self, client_id: str) -> bool:
        with _STORE_LOCK:
            current = self.vault.get("oidc-clients") or {"items": []}
            items = [item for item in current.get("items", []) if isinstance(item, dict)]
            changed = False
            for item in items:
                if item.get("client_id") == client_id and item.get("enabled") is True:
                    item["enabled"] = False
                    item["revoked_at"] = utc_timestamp()
                    changed = True
            if changed:
                self.vault.put("oidc-clients", {"schema_version": 1, "items": items})
                session_key = "oidc-session-" + hashlib.sha256(client_id.encode("utf-8")).hexdigest()[:24]
                self.vault.delete(session_key)
                refresh = self.get_refresh_tokens()
                refresh_items = refresh.get("items", {})
                refresh["items"] = {
                    key: value for key, value in refresh_items.items()
                    if value.get("client_id") != client_id
                }
                self.save_refresh_tokens(refresh)
            return changed

    def get_refresh_tokens(self) -> dict[str, Any]:
        return self.vault.get("oidc-refresh") or {"items": {}}

    def save_refresh_tokens(self, value: dict[str, Any]) -> None:
        self.vault.put("oidc-refresh", value)

    def status(self) -> dict[str, Any]:
        profile = self.vault.get("duckid-profile")
        return {
            "identity_initialized": bool(profile and profile.get("sub")),
            "display_name": profile.get("display_name") if profile else None,
            "subject": profile.get("sub") if profile else None,
            "registered_apps": sum(1 for item in self.list_clients() if item.get("enabled") is True),
        }
