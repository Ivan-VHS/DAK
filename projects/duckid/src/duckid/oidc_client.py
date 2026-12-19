"""Native Duck application helper for local DuckID OIDC sessions."""
from __future__ import annotations

import hashlib
import secrets
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import json
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any
from urllib.parse import parse_qs, urlsplit

from duckid.errors import DuckIDError
from duckid.identity_store import IdentityStore, validate_loopback_redirect
from duckid.oidc_issuer import DEFAULT_PORT, b64url


def create_pkce_pair() -> tuple[str, str]:
    verifier = b64url(secrets.token_bytes(48))
    challenge = b64url(hashlib.sha256(verifier.encode("ascii")).digest())
    return verifier, challenge


def _post_form(url: str, form: dict[str, str]) -> dict[str, Any]:
    request = urllib.request.Request(
        url,
        data=urllib.parse.urlencode(form).encode("utf-8"),
        headers={"Accept": "application/json", "Content-Type": "application/x-www-form-urlencoded", "User-Agent": "DuckID/0.3"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except (urllib.error.URLError, TimeoutError, OSError, urllib.error.HTTPError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DuckIDError("Could not complete the local DuckID token exchange.") from exc
    if not isinstance(payload, dict) or payload.get("error"):
        raise DuckIDError("DuckID rejected the local token exchange.")
    return payload


def _session_key(client_id: str) -> str:
    return "oidc-session-" + hashlib.sha256(client_id.encode("utf-8")).hexdigest()[:24]


class LocalOIDCClient:
    """Perform one-time local approval, then silently refresh native app sessions."""

    def __init__(self, client_id: str, redirect_uri: str, issuer: str | None = None, store: IdentityStore | None = None) -> None:
        self.store = store or IdentityStore()
        self.client_id = client_id
        self.redirect_uri = validate_loopback_redirect(redirect_uri)
        self.issuer = (issuer or f"http://127.0.0.1:{DEFAULT_PORT}").rstrip("/")
        parsed_issuer = urlsplit(self.issuer)
        if parsed_issuer.scheme != "http" or parsed_issuer.hostname != "127.0.0.1":
            raise DuckIDError("The native DuckID client accepts only its loopback issuer.")

    def _verify_id_token(self, token: str, nonce: str) -> None:
        try:
            import jwt
            from cryptography.hazmat.primitives import serialization
            signing_record = self.store.vault.get("oidc-signing-key")
            if not signing_record or not isinstance(signing_record.get("private_pem"), str):
                raise ValueError("Local DuckID signing key is unavailable")
            private_key = serialization.load_pem_private_key(signing_record["private_pem"].encode("ascii"), password=None)
            public_key = private_key.public_key()
            public_bytes = public_key.public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
            expected_kid = hashlib.sha256(public_bytes).hexdigest()[:24]
            with urllib.request.urlopen(self.issuer + "/jwks.json", timeout=10) as response:
                jwks = json.loads(response.read().decode("utf-8"))
            key_data = next(item for item in jwks["keys"] if item.get("alg") == "EdDSA" and item.get("kid") == expected_kid)
            key = jwt.PyJWK.from_dict(key_data, algorithm="EdDSA").key
            claims = jwt.decode(token, key, algorithms=["EdDSA"], issuer=self.issuer, audience=self.client_id)
        except Exception as exc:
            raise DuckIDError("DuckID returned an invalid local ID token or signing-key fingerprint.") from exc
        if claims.get("nonce") != nonce:
            raise DuckIDError("DuckID ID token nonce does not match this login.")

    def get_access_token(self, open_browser=webbrowser.open, timeout: int = 120) -> str:
        from duckid.auto_start import ensure_local_issuer
        self.store.profile()
        client = self.store.get_client(self.client_id)
        if client is None:
            raise DuckIDError("This Duck application is not registered with the local DuckID issuer.")
        ensure_local_issuer(self.issuer)
        key = _session_key(self.client_id)
        session = self.store.vault.get(key)
        if session and float(session.get("expires_at", 0)) > time.time() + 60:
            return str(session["access_token"])
        if session and session.get("refresh_token"):
            try:
                refreshed = _post_form(self.issuer + "/token", {
                    "grant_type": "refresh_token",
                    "client_id": self.client_id,
                    "refresh_token": str(session["refresh_token"]),
                })
                self._save_session(key, refreshed)
                return str(refreshed["access_token"])
            except (DuckIDError, KeyError, TypeError):
                # Keep the old refresh credential on transient errors; a fresh
                # interactive authorization below can replace it if it was revoked.
                pass
        return self._interactive_login(key, open_browser, timeout)

    def _save_session(self, key: str, tokens: dict[str, Any]) -> None:
        if not isinstance(tokens.get("access_token"), str):
            raise DuckIDError("DuckID did not return a local app access token.")
        refresh_token = tokens.get("refresh_token")
        if refresh_token is not None and not isinstance(refresh_token, str):
            raise DuckIDError("DuckID returned an invalid refresh token.")
        self.store.vault.put(key, {
            "access_token": tokens["access_token"],
            "refresh_token": refresh_token,
            "expires_at": time.time() + int(tokens.get("expires_in", 600)),
            "scope": tokens.get("scope", "openid profile"),
        })

    def _interactive_login(self, key: str, open_browser, timeout: int) -> str:
        redirect = urlsplit(self.redirect_uri)
        event = threading.Event()
        received: dict[str, str] = {}
        expected_state = secrets.token_urlsafe(32)

        class CallbackHandler(BaseHTTPRequestHandler):
            def log_message(self, _format: str, *_args: Any) -> None:
                return

            def do_GET(self) -> None:
                parsed = urlsplit(self.path)
                query = {name: values[0] for name, values in parse_qs(parsed.query).items() if values}
                if parsed.path != redirect.path or query.get("state") != expected_state:
                    self.send_error(400)
                    return
                received.update(query)
                body = b"DuckID sign-in finished. You can close this window and return to the application."
                self.send_response(200)
                self.send_header("Content-Type", "text/plain; charset=utf-8")
                self.send_header("Cache-Control", "no-store")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                event.set()

            def log_request(self, *_args: Any, **_kwargs: Any) -> None:
                return

        server = ThreadingHTTPServer(("127.0.0.1", redirect.port), CallbackHandler)
        server.daemon_threads = True
        worker = threading.Thread(target=server.serve_forever, kwargs={"poll_interval": 0.1}, daemon=True)
        worker.start()
        verifier, challenge = create_pkce_pair()
        nonce = secrets.token_urlsafe(24)
        query = urllib.parse.urlencode({
            "client_id": self.client_id,
            "redirect_uri": self.redirect_uri,
            "response_type": "code",
            "scope": " ".join(client.get("scope", ["openid", "profile"])),
            "state": expected_state,
            "nonce": nonce,
            "code_challenge": challenge,
            "code_challenge_method": "S256",
        })
        auth_url = f"{self.issuer}/authorize?{query}"
        try:
            try:
                opened = open_browser(auth_url)
            except Exception:
                opened = False
            if not opened:
                print(f"Open this DuckID approval URL: {auth_url}")
            if not event.wait(timeout):
                raise DuckIDError("Local DuckID approval timed out.")
        finally:
            server.shutdown()
            server.server_close()
            worker.join(timeout=2)

        if "error" in received:
            raise DuckIDError("Local DuckID sign-in was denied.")
        code = received.get("code")
        if not code:
            raise DuckIDError("Local DuckID callback did not contain an authorization code.")
        tokens = _post_form(self.issuer + "/token", {
            "grant_type": "authorization_code",
            "client_id": self.client_id,
            "redirect_uri": self.redirect_uri,
            "code": code,
            "code_verifier": verifier,
        })
        id_token = tokens.get("id_token")
        if not isinstance(id_token, str):
            raise DuckIDError("DuckID did not return an ID token.")
        self._verify_id_token(id_token, nonce)
        self._save_session(key, tokens)
        return str(tokens["access_token"])
