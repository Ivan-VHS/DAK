"""External OpenID Connect provider configuration and discovery."""
from __future__ import annotations

import hashlib
import json
import re
import urllib.error
import urllib.request
from typing import Any
from urllib.parse import urlsplit

from duckid.errors import DuckIDError
from duckid.vault import CredentialVault

_PROVIDER = re.compile(r"^[a-z][a-z0-9-]{1,31}$")


def provider_record_key(name: str) -> str:
    return "oidcp-" + hashlib.sha256(name.encode("utf-8")).hexdigest()[:24]


def provider_token_key(name: str) -> str:
    return "oidct-" + hashlib.sha256(name.encode("utf-8")).hexdigest()[:24]


def _https_or_loopback(url: str) -> bool:
    try:
        parsed = urlsplit(url)
        _ = parsed.port
    except (TypeError, ValueError):
        return False
    if not parsed.netloc or not parsed.hostname or parsed.username or parsed.password or parsed.fragment:
        return False
    if parsed.scheme == "https":
        return True
    return parsed.scheme == "http" and parsed.hostname == "127.0.0.1"


def discover(issuer: str) -> dict[str, Any]:
    issuer = issuer.rstrip("/")
    if not _https_or_loopback(issuer):
        raise DuckIDError("External OIDC issuers must use HTTPS.")
    request = urllib.request.Request(issuer + "/.well-known/openid-configuration", headers={"Accept": "application/json", "User-Agent": "DuckID/0.3"})
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            final_url = urlsplit(response.geturl())
            initial_url = urlsplit(issuer + "/.well-known/openid-configuration")
            if (final_url.scheme != initial_url.scheme
                    or final_url.hostname != initial_url.hostname
                    or final_url.port != initial_url.port):
                raise DuckIDError("OIDC discovery must not redirect to another origin or downgrade transport.")
            metadata = json.loads(response.read().decode("utf-8"))
    except (urllib.error.URLError, TimeoutError, OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DuckIDError("Could not load the provider's OIDC discovery document.") from exc
    if not isinstance(metadata, dict) or metadata.get("issuer", "").rstrip("/") != issuer:
        raise DuckIDError("OIDC discovery issuer does not match the configured issuer URL.")
    for key in ("authorization_endpoint", "token_endpoint", "jwks_uri"):
        value = metadata.get(key)
        if not isinstance(value, str) or not _https_or_loopback(value):
            raise DuckIDError(f"Provider discovery returned an invalid {key}.")
    if "code" not in metadata.get("response_types_supported", ["code"]):
        raise DuckIDError("Provider does not support authorization-code flow.")
    if "S256" not in metadata.get("code_challenge_methods_supported", []):
        raise DuckIDError("Provider does not advertise PKCE S256 support; DuckID will not downgrade authorization security.")
    return metadata


class ProviderCatalog:
    """Configured external OIDC providers; client secrets never leave the OS vault."""

    def __init__(self, vault: CredentialVault | None = None) -> None:
        self.vault = vault or CredentialVault()

    def configure(self, name: str, issuer: str, client_id: str, redirect_uri: str, scopes: list[str] | None = None, client_secret: str | None = None) -> dict[str, Any]:
        if not isinstance(name, str) or not _PROVIDER.fullmatch(name):
            raise DuckIDError("Provider name must be a lowercase id (2-32 letters, digits or dashes).")
        if not isinstance(client_id, str) or not client_id.strip() or len(client_id) > 256:
            raise DuckIDError("OIDC client ID is required.")
        from duckid.identity_store import validate_loopback_redirect
        validate_loopback_redirect(redirect_uri)
        metadata = discover(issuer)
        selected = sorted(set(scopes or ["openid", "profile", "email"]))
        if "openid" not in selected or not set(selected).issubset({"openid", "profile", "email", "offline_access"}):
            raise DuckIDError("OIDC scopes must include openid and may include profile, email or offline_access.")
        record = {
            "name": name,
            "issuer": issuer.rstrip("/"),
            "client_id": client_id.strip(),
            "client_secret": client_secret,
            "redirect_uri": redirect_uri,
            "scopes": selected,
            "metadata": metadata,
            "enabled": True,
        }
        self.vault.put(provider_record_key(name), record)
        self.add_to_index(name)
        return {"name": name, "issuer": record["issuer"], "client_id": record["client_id"], "redirect_uri": redirect_uri, "scopes": selected, "enabled": True}

    def get(self, name: str) -> dict[str, Any] | None:
        if not isinstance(name, str) or not _PROVIDER.fullmatch(name):
            return None
        record = self.vault.get(provider_record_key(name))
        if not record or record.get("enabled") is not True:
            return None
        return record

    def list(self) -> list[dict[str, Any]]:
        index = self.vault.get("oidc-provider-index") or {"items": []}
        result = []
        for name in index.get("items", []):
            item = self.get(name)
            if item:
                result.append({key: item.get(key) for key in ("name", "issuer", "client_id", "redirect_uri", "scopes", "enabled")})
        return result

    def add_to_index(self, name: str) -> None:
        index = self.vault.get("oidc-provider-index") or {"items": []}
        items = sorted(set(index.get("items", [])) | {name})
        self.vault.put("oidc-provider-index", {"items": items})

    def revoke(self, name: str) -> bool:
        record = self.get(name)
        if not record:
            return False
        # A removed provider is not recoverable from a stale keyring record.
        self.vault.delete(provider_token_key(name))
        self.vault.delete(provider_record_key(name))
        return True
