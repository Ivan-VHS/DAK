from __future__ import annotations

import http.client
import json
import re
import threading
import urllib.error
import urllib.parse
import urllib.request

import pytest

from duckid.errors import DuckIDError
from duckid.identity_store import IdentityStore
from duckid.oidc_issuer import OIDCIssuer
from duckid.oidc_server import DuckIDOIDCServer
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
        key = (service, username)
        if key not in self.values:
            raise self.errors.PasswordDeleteError()
        del self.values[key]


@pytest.fixture()
def store():
    vault = CredentialVault(keyring_module=MemoryKeyring())
    identity = IdentityStore(vault)
    identity.initialize("Test Duck")
    return identity


def _form(url: str, data: dict[str, str]):
    parsed = urllib.parse.urlsplit(url)
    connection = http.client.HTTPConnection(parsed.hostname, parsed.port, timeout=5)
    body = urllib.parse.urlencode(data)
    connection.request("POST", parsed.path, body=body, headers={
        "Content-Type": "application/x-www-form-urlencoded",
        "Host": f"{parsed.hostname}:{parsed.port}",
    })
    response = connection.getresponse()
    payload = response.read()
    result = (response.status, dict(response.getheaders()), payload)
    connection.close()
    return result


def test_native_client_redirects_are_loopback_only(store):
    with pytest.raises(DuckIDError):
        store.register_client("Remote App", "https://evil.example/callback")
    with pytest.raises(DuckIDError):
        store.register_client("Remote App", "http://127.0.0.1/callback")
    with pytest.raises(DuckIDError):
        store.register_client("Remote App", "http://127.0.0.1:43123/callback?next=https://evil.example")


def test_local_identity_is_stable_and_app_revocation_is_persistent(store):
    import hashlib
    before = store.profile()["sub"]
    app = store.register_client("Mora", "http://127.0.0.1:43123/callback")
    assert store.profile()["sub"] == before
    assert store.get_client(app["client_id"])["client_name"] == "Mora"

    session_key = "oidcs-" + hashlib.sha256(app["client_id"].encode("utf-8")).hexdigest()[:24]
    store.vault.put(session_key, {"access_token": "local-access", "refresh_token": "local-refresh"})
    store.save_refresh_tokens({"items": {"refresh-hash": {
        "client_id": app["client_id"], "sub": before, "scope": ["openid", "offline_access"], "expires_at": 9999999999
    }}})

    assert store.revoke_client(app["client_id"])
    assert store.get_client(app["client_id"]) is None
    assert store.vault.get(session_key) is None
    assert store.get_refresh_tokens()["items"] == {}


def test_jwks_exposes_only_public_ed25519_key(store):
    issuer = OIDCIssuer(store, 8768)
    jwks = issuer.jwks()
    key = jwks["keys"][0]
    assert key["kty"] == "OKP"
    assert key["crv"] == "Ed25519"
    assert "d" not in key
    assert issuer.metadata()["code_challenge_methods_supported"] == ["S256"]


def test_authorization_requires_registered_redirect(store):
    server = DuckIDOIDCServer(store, port=0)
    thread = threading.Thread(target=server.httpd.serve_forever, daemon=True)
    thread.start()
    try:
        app = store.register_client("Mora", "http://127.0.0.1:43123/callback")
        query = urllib.parse.urlencode({
            "client_id": app["client_id"],
            "redirect_uri": "http://127.0.0.1:9999/callback",
            "response_type": "code",
            "scope": "openid profile",
            "state": "state",
            "nonce": "nonce",
            "code_challenge": "A" * 43,
            "code_challenge_method": "S256",
        })
        request = urllib.request.Request(
            server.issuer.issuer + "/authorize?" + query,
            headers={"Host": f"127.0.0.1:{server.port}"},
        )
        with pytest.raises(urllib.error.HTTPError) as error:
            urllib.request.urlopen(request)
        assert error.value.code == 400
        assert "Unknown application" in error.value.read().decode()
    finally:
        server.httpd.shutdown()
        server.httpd.server_close()
        thread.join(timeout=2)


def test_pkce_code_is_one_time_and_refresh_token_rotates(store):
    app = store.register_client("Mora", "http://127.0.0.1:43123/callback", ["openid", "profile", "offline_access"])
    server = DuckIDOIDCServer(store, port=0)
    thread = threading.Thread(target=server.httpd.serve_forever, daemon=True)
    thread.start()
    try:
        import base64
        import hashlib
        verifier = "v" * 43
        challenge = base64.urlsafe_b64encode(hashlib.sha256(verifier.encode()).digest()).rstrip(b"=").decode()
        query = urllib.parse.urlencode({
            "client_id": app["client_id"], "redirect_uri": app["redirect_uri"],
            "response_type": "code", "scope": "openid profile offline_access", "state": "state-1",
            "nonce": "nonce-1", "code_challenge": challenge, "code_challenge_method": "S256",
        })
        request = urllib.request.Request(
            server.issuer.issuer + "/authorize?" + query,
            headers={"Host": f"127.0.0.1:{server.port}"},
        )
        with urllib.request.urlopen(request) as response:
            approval = response.read().decode()
        challenge_id = re.search(r"name='challenge_id' value='([^']+)'", approval).group(1)
        status, headers, _ = _form(server.issuer.issuer + "/approve", {
            "challenge_id": challenge_id, "decision": "approve",
        })
        assert status == 302
        callback = urllib.parse.urlsplit(headers["Location"])
        code = urllib.parse.parse_qs(callback.query)["code"][0]
        status, _, payload = _form(server.issuer.issuer + "/token", {
            "grant_type": "authorization_code", "client_id": app["client_id"],
            "redirect_uri": app["redirect_uri"], "code": code, "code_verifier": verifier,
        })
        assert status == 200
        tokens = json.loads(payload)
        assert tokens["token_type"] == "Bearer"
        assert tokens["refresh_token"]
        assert tokens["id_token"]

        status, _, _ = _form(server.issuer.issuer + "/token", {
            "grant_type": "authorization_code", "client_id": app["client_id"],
            "redirect_uri": app["redirect_uri"], "code": code, "code_verifier": verifier,
        })
        assert status == 400

        old_refresh = tokens["refresh_token"]
        status, _, payload = _form(server.issuer.issuer + "/token", {
            "grant_type": "refresh_token", "client_id": app["client_id"], "refresh_token": old_refresh,
        })
        assert status == 200
        rotated = json.loads(payload)
        assert rotated["refresh_token"] != old_refresh

        status, _, _ = _form(server.issuer.issuer + "/token", {
            "grant_type": "refresh_token", "client_id": app["client_id"], "refresh_token": old_refresh,
        })
        assert status == 400
    finally:
        server.httpd.shutdown()
        server.httpd.server_close()
        thread.join(timeout=2)


def test_userinfo_accepts_valid_token_then_rejects_after_app_revocation(store):
    app = store.register_client("Mora", "http://127.0.0.1:43123/callback")
    server = DuckIDOIDCServer(store, port=0)
    thread = threading.Thread(target=server.httpd.serve_forever, daemon=True)
    thread.start()
    try:
        tokens = server.issuer.issue_pair(app, store.profile(), ["openid", "profile"], "nonce")
        request = urllib.request.Request(
            server.issuer.issuer + "/userinfo",
            headers={"Host": f"127.0.0.1:{server.port}", "Authorization": "Bearer " + tokens["access_token"]},
        )
        with urllib.request.urlopen(request) as response:
            userinfo = json.loads(response.read())
        assert userinfo["sub"] == store.profile()["sub"]
        assert userinfo["name"] == "Test Duck"

        store.revoke_client(app["client_id"])
        with pytest.raises(urllib.error.HTTPError) as error:
            urllib.request.urlopen(request)
        assert error.value.code == 401
    finally:
        server.httpd.shutdown()
        server.httpd.server_close()
        thread.join(timeout=2)


def test_issuer_metadata_has_discovery_and_revocation_endpoints(store):
    issuer = OIDCIssuer(store, 8768)
    metadata = issuer.metadata()
    assert metadata["issuer"] == "http://127.0.0.1:8768"
    assert metadata["authorization_endpoint"].endswith("/authorize")
    assert metadata["token_endpoint"].endswith("/token")
    assert metadata["userinfo_endpoint"].endswith("/userinfo")
    assert metadata["revocation_endpoint"].endswith("/revoke")
    assert metadata["grant_types_supported"] == ["authorization_code", "refresh_token"]


def test_oidc_provider_catalog_keeps_client_secret_in_secure_vault(store, monkeypatch):
    from duckid import provider_catalog
    metadata = {
        "issuer": "https://login.example.test",
        "authorization_endpoint": "https://login.example.test/authorize",
        "token_endpoint": "https://login.example.test/token",
        "jwks_uri": "https://login.example.test/jwks",
        "response_types_supported": ["code"],
        "code_challenge_methods_supported": ["S256"],
    }
    monkeypatch.setattr(provider_catalog, "discover", lambda _issuer: metadata)
    catalog = provider_catalog.ProviderCatalog(store.vault)
    configured = catalog.configure(
        "example-idp", "https://login.example.test", "public-client",
        "http://127.0.0.1:8769/callback", client_secret="private-client-secret"
    )
    assert configured["name"] == "example-idp"
    assert catalog.list()[0]["name"] == "example-idp"
    assert catalog.get("example-idp")["client_secret"] == "private-client-secret"
    assert "client_secret" not in catalog.list()[0]
    assert catalog.revoke("example-idp")
    assert catalog.get("example-idp") is None


def test_oidc_provider_catalog_rejects_pkce_downgrade(store, monkeypatch):
    from duckid import provider_catalog
    metadata = {
        "issuer": "https://login.example.test",
        "authorization_endpoint": "https://login.example.test/authorize",
        "token_endpoint": "https://login.example.test/token",
        "jwks_uri": "https://login.example.test/jwks",
        "response_types_supported": ["code"],
        "code_challenge_methods_supported": ["plain"],
    }

    class Response:
        def __enter__(self):
            return self
        def __exit__(self, *_args):
            return False
        def read(self):
            return json.dumps(metadata).encode()
        def geturl(self):
            return "https://login.example.test/.well-known/openid-configuration"

    monkeypatch.setattr(provider_catalog.urllib.request, "urlopen", lambda *_args, **_kwargs: Response())
    with pytest.raises(DuckIDError, match="PKCE S256"):
        provider_catalog.ProviderCatalog(store.vault).configure(
            "example-idp", "https://login.example.test", "public-client",
            "http://127.0.0.1:8769/callback"
        )


def test_short_session_without_offline_access_does_not_issue_refresh_token(store):
    app = store.register_client("One-shot App", "http://127.0.0.1:43123/callback", ["openid", "profile"])
    server = DuckIDOIDCServer(store, port=0)
    thread = threading.Thread(target=server.httpd.serve_forever, daemon=True)
    thread.start()
    try:
        import base64
        import hashlib
        verifier = "v" * 43
        challenge = base64.urlsafe_b64encode(hashlib.sha256(verifier.encode()).digest()).rstrip(b"=").decode()
        query = urllib.parse.urlencode({
            "client_id": app["client_id"], "redirect_uri": app["redirect_uri"],
            "response_type": "code", "scope": "openid profile", "state": "state-short",
            "nonce": "nonce-short", "code_challenge": challenge, "code_challenge_method": "S256",
        })
        request = urllib.request.Request(
            server.issuer.issuer + "/authorize?" + query,
            headers={"Host": f"127.0.0.1:{server.port}"},
        )
        with urllib.request.urlopen(request) as response:
            approval = response.read().decode()
        challenge_id = re.search(r"name='challenge_id' value='([^']+)'", approval).group(1)
        status, headers, _ = _form(server.issuer.issuer + "/approve", {
            "challenge_id": challenge_id, "decision": "approve",
        })
        assert status == 302
        code = urllib.parse.parse_qs(urllib.parse.urlsplit(headers["Location"]).query)["code"][0]
        status, _, payload = _form(server.issuer.issuer + "/token", {
            "grant_type": "authorization_code", "client_id": app["client_id"],
            "redirect_uri": app["redirect_uri"], "code": code, "code_verifier": verifier,
        })
        assert status == 200
        tokens = json.loads(payload)
        assert tokens["access_token"]
        assert "refresh_token" not in tokens
    finally:
        server.httpd.shutdown()
        server.httpd.server_close()
        thread.join(timeout=2)


def test_access_token_revocation_is_loaded_after_issuer_restart(store):
    app = store.register_client("Restart Test App", "http://127.0.0.1:43123/callback")
    server = DuckIDOIDCServer(store, port=0)
    thread = threading.Thread(target=server.httpd.serve_forever, daemon=True)
    thread.start()
    try:
        tokens = server.issuer.issue_pair(app, store.profile(), ["openid", "profile"])
        claims = server.issuer.decode_access_token(tokens["access_token"])
        status, _, _ = _form(server.issuer.issuer + "/revoke", {
            "token": tokens["access_token"],
        })
        assert status == 200
        assert claims["jti"] in server._revoked_jtis
    finally:
        server.httpd.shutdown()
        server.httpd.server_close()
        thread.join(timeout=2)

    restarted = DuckIDOIDCServer(store, port=0)
    try:
        assert claims["jti"] in restarted._revoked_jtis
    finally:
        restarted.httpd.server_close()
