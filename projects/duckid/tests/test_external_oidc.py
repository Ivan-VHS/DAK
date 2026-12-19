from __future__ import annotations

import time

import pytest

from duckid.errors import DuckIDError
from duckid.oidc_external import ExternalOIDCProvider, _verify_id_token
from duckid.provider_catalog import ProviderCatalog, _https_or_loopback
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
    from duckid.provider_catalog import provider_record_key, provider_token_key
    vault.put(provider_record_key("example-idp"), record)
    catalog.add_to_index("example-idp")
    vault.put(provider_token_key("example-idp"), {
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
    assert vault.get(provider_token_key("example-idp"))["refresh_token"] == "refresh-new"


def test_provider_identifier_maps_to_bounded_stable_keyring_names():
    from duckid.provider_catalog import provider_record_key, provider_token_key
    long_name = "provider-" + "x" * 24
    assert len(provider_record_key(long_name)) <= 32
    assert len(provider_token_key(long_name)) <= 32
    assert provider_record_key(long_name) == provider_record_key(long_name)
    assert provider_record_key(long_name) != provider_record_key(long_name + "x")


@pytest.mark.parametrize("url", [
    "http://example.com",
    "https://user:pass@login.example.test",
    "https://login.example.test#fragment",
    "https://",
    "http://localhost:8768",
])
def test_external_oidc_endpoints_reject_untrusted_url_forms(url):
    assert not _https_or_loopback(url)


def test_external_oidc_allows_https_and_numeric_loopback():
    assert _https_or_loopback("https://login.example.test/tenant/v2.0")
    assert _https_or_loopback("http://127.0.0.1:9000/issuer")


def test_verify_external_id_token_requires_valid_subject_and_azp(monkeypatch):
    class DummyJWT:
        @staticmethod
        def get_unverified_header(_token):
            return {"alg": "RS256", "kid": "key-1"}

        class PyJWK:
            @staticmethod
            def from_dict(_jwk, algorithm=None):
                return type("Key", (), {"key": object()})()

        @staticmethod
        def decode(*_args, **_kwargs):
            return {
                "iss": "https://login.example.test",
                "aud": ["client", "another-client"],
                "sub": "user-1",
                "azp": "different-client",
                "nonce": "nonce-1",
            }

    monkeypatch.setitem(__import__("sys").modules, "jwt", DummyJWT)
    monkeypatch.setattr(
        "duckid.oidc_external._http_json",
        lambda _url: {"keys": [{"kid": "key-1", "kty": "RSA", "alg": "RS256"}]},
    )
    record = {
        "metadata": {"id_token_signing_alg_values_supported": ["RS256"], "jwks_uri": "https://login.example.test/keys"},
        "issuer": "https://login.example.test",
        "client_id": "client",
    }
    with pytest.raises(DuckIDError, match="authorized party"):
        _verify_id_token(record, "signed-token", "nonce-1")
