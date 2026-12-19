from __future__ import annotations

import time

from duckid.oidc_external import ExternalOIDCProvider
from duckid.provider_catalog import ProviderCatalog
from duckid.vault import CredentialVault


class MemoryKeyring:
    class Backend:
        priority = 1
    class Errors:
        class PasswordDeleteError(Exception):
            pass
    errors = Errors()
    def __init__(self):
        self.values = {}
    def get_keyring(self):
        return self.Backend()
    def get_password(self, service, username):
        return self.values.get((service, username))
    def set_password(self, service, username, value):
        self.values[(service, username)] = value
    def delete_password(self, service, username):
        if (service, username) not in self.values:
            raise self.errors.PasswordDeleteError()
        del self.values[(service, username)]


def test_external_provider_rotates_access_token_on_refresh(monkeypatch):
    vault = CredentialVault(keyring_module=MemoryKeyring())
    catalog = ProviderCatalog(vault)
    record = {
        "name": "example-idp", "issuer": "https://idp.example.test", "client_id": "client",
        "client_secret": None, "redirect_uri": "http://127.0.0.1:8769/callback",
        "scopes": ["openid", "profile"],
        "metadata": {"token_endpoint": "https://idp.example.test/token"}, "enabled": True,
    }
    vault.put("oidcp-" + __import__("hashlib").sha256(b"example-idp").hexdigest()[:24], record)
    catalog.add_to_index("example-idp")
    vault.put("oidct-" + __import__("hashlib").sha256(b"example-idp").hexdigest()[:24], {
        "access_token": "expired", "refresh_token": "refresh-old", "expires_at": time.time() - 10,
        "profile": {"name": "Duck User"}, "subject": "subject-1",
    })
    calls = []
    def post(url, form):
        calls.append((url, form))
        return {"access_token": "fresh", "refresh_token": "refresh-new", "expires_in": 3600, "token_type": "Bearer"}
    monkeypatch.setattr("duckid.oidc_external._post_form", post)
    provider = ExternalOIDCProvider("example-idp", catalog)
    assert provider.access_token() == "fresh"
    assert calls[0][1]["grant_type"] == "refresh_token"
    assert vault.get("oidct-" + __import__("hashlib").sha256(b"example-idp").hexdigest()[:24])["refresh_token"] == "refresh-new"


def test_provider_identifier_maps_to_bounded_stable_keyring_names():
    from duckid.provider_catalog import provider_record_key, provider_token_key

    long_name = "provider-" + "x" * 24
    assert len(provider_record_key(long_name)) <= 32
    assert len(provider_token_key(long_name)) <= 32
    assert provider_record_key(long_name) == provider_record_key(long_name)
    assert provider_record_key(long_name) != provider_record_key(long_name + "x")
