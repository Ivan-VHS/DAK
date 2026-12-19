"""Generic OpenID Connect authorization-code + PKCE client for external providers."""
from __future__ import annotations

import hashlib
import json
import secrets
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from typing import Any
from urllib.parse import parse_qs, urlencode, urlsplit, urlunsplit

from duckid.errors import DuckIDError
from duckid.identity_store import validate_loopback_redirect
from duckid.oidc_issuer import b64url
from duckid.provider_catalog import ProviderCatalog, provider_token_key


def _http_json(url: str, headers: dict[str, str] | None = None) -> dict[str, Any]:
    request = urllib.request.Request(url, headers={"Accept": "application/json", "User-Agent": "DuckID/0.3", **(headers or {})})
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            value = json.loads(response.read().decode("utf-8"))
    except (urllib.error.URLError, TimeoutError, OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DuckIDError("Could not reach the configured identity provider.") from exc
    if not isinstance(value, dict):
        raise DuckIDError("Identity provider returned an invalid JSON document.")
    return value


def _post_form(url: str, form: dict[str, str]) -> dict[str, Any]:
    request = urllib.request.Request(url, data=urllib.parse.urlencode(form).encode("utf-8"), headers={
        "Accept": "application/json",
        "Content-Type": "application/x-www-form-urlencoded",
        "User-Agent": "DuckID/0.3",
    }, method="POST")
    try:
        with urllib.request.urlopen(request, timeout=20) as response:
            payload = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        raise DuckIDError(f"Identity provider token exchange failed (HTTP {exc.code}).") from exc
    except (urllib.error.URLError, TimeoutError, OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DuckIDError("Could not complete the identity provider token exchange.") from exc
    if not isinstance(payload, dict) or payload.get("error"):
        raise DuckIDError("Identity provider rejected the token exchange.")
    return payload


def _verify_id_token(record: dict[str, Any], token: str, nonce: str | None) -> dict[str, Any]:
    try:
        import jwt
        header = jwt.get_unverified_header(token)
        allowed = record["metadata"].get("id_token_signing_alg_values_supported", ["RS256"])
        algorithm = header.get("alg")
        if algorithm not in allowed or algorithm not in {"RS256", "RS384", "RS512", "ES256", "ES384", "EdDSA"}:
            raise ValueError("Unsupported ID token algorithm")
        jwks = _http_json(record["metadata"]["jwks_uri"])
        jwk = next(item for item in jwks.get("keys", []) if item.get("kid") == header.get("kid"))
        signing_key = jwt.PyJWK.from_dict(jwk, algorithm=algorithm).key
        claims = jwt.decode(token, signing_key, algorithms=[algorithm], issuer=record["issuer"], audience=record["client_id"], leeway=10)
    except Exception as exc:
        raise DuckIDError("Identity provider returned an invalid or unverifiable ID token.") from exc
    subject = claims.get("sub")
    if not isinstance(subject, str) or not subject:
        raise DuckIDError("Identity provider ID token has no valid subject.")
    audiences = claims.get("aud")
    if isinstance(audiences, list) and len(audiences) > 1 and claims.get("azp") != record["client_id"]:
        raise DuckIDError("Identity provider ID token has multiple audiences without a matching authorized party.")
    authorized_party = claims.get("azp")
    if authorized_party is not None and authorized_party != record["client_id"]:
        raise DuckIDError("Identity provider ID token authorized party does not match this client.")
    if nonce is not None and claims.get("nonce") != nonce:
        raise DuckIDError("Identity provider ID token nonce does not match this login.")
    return claims


class ExternalOIDCProvider:
    def __init__(self, name: str, catalog: ProviderCatalog | None = None) -> None:
        self.name = name
        self.catalog = catalog or ProviderCatalog()
        self.record = self.catalog.get(name)
        if self.record is None:
            raise DuckIDError(f"OIDC provider '{name}' is not configured.")
        validate_loopback_redirect(self.record["redirect_uri"])

    def login(self, open_browser=webbrowser.open, timeout: int = 180) -> dict[str, Any]:
        record = self.record
        redirect = urlsplit(record["redirect_uri"])
        expected_state = secrets.token_urlsafe(32)
        nonce = secrets.token_urlsafe(24)
        verifier = b64url(secrets.token_bytes(48))
        challenge = b64url(hashlib.sha256(verifier.encode("ascii")).digest())
        received: dict[str, str] = {}
        event = threading.Event()

        class CallbackHandler(BaseHTTPRequestHandler):
            def log_message(self, _format: str, *_args: Any) -> None:
                return
            def log_request(self, *_args: Any, **_kwargs: Any) -> None:
                return
            def do_GET(self) -> None:
                parsed = urlsplit(self.path)
                query = {key: values[0] for key, values in parse_qs(parsed.query).items() if values}
                if parsed.path != redirect.path or query.get("state") != expected_state:
                    self.send_error(400)
                    return
                received.update(query)
                body = b"Identity provider sign-in finished. Return to DuckID."
                self.send_response(200)
                self.send_header("Content-Type", "text/plain; charset=utf-8")
                self.send_header("Cache-Control", "no-store")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                event.set()

        server = ThreadingHTTPServer(("127.0.0.1", redirect.port), CallbackHandler)
        server.daemon_threads = True
        worker = threading.Thread(target=server.serve_forever, kwargs={"poll_interval": 0.1}, daemon=True)
        worker.start()
        metadata = record["metadata"]
        query = {
            "client_id": record["client_id"],
            "redirect_uri": record["redirect_uri"],
            "response_type": "code",
            "scope": " ".join(record["scopes"]),
            "state": expected_state,
            "nonce": nonce,
            "code_challenge": challenge,
            "code_challenge_method": "S256",
        }
        parsed_authorization = urlsplit(metadata["authorization_endpoint"])
        merged_query = dict(parse_qs(parsed_authorization.query))
        merged_query.update({key: [value] for key, value in query.items()})
        auth_url = urlunsplit((parsed_authorization.scheme, parsed_authorization.netloc, parsed_authorization.path, urlencode({key: value[0] for key, value in merged_query.items()}), ""))
        try:
            try:
                opened = open_browser(auth_url)
            except Exception:
                opened = False
            if not opened:
                print(f"Open this identity provider URL: {auth_url}")
            if not event.wait(timeout):
                raise DuckIDError("External identity provider sign-in timed out.")
        finally:
            server.shutdown()
            server.server_close()
            worker.join(timeout=2)

        if received.get("error"):
            raise DuckIDError("External identity provider sign-in was denied.")
        code = received.get("code")
        if not code:
            raise DuckIDError("Identity provider callback did not contain an authorization code.")
        form = {
            "grant_type": "authorization_code",
            "client_id": record["client_id"],
            "redirect_uri": record["redirect_uri"],
            "code": code,
            "code_verifier": verifier,
        }
        if record.get("client_secret"):
            form["client_secret"] = record["client_secret"]
        tokens = _post_form(metadata["token_endpoint"], form)
        id_token = tokens.get("id_token")
        if not isinstance(id_token, str):
            raise DuckIDError("Provider did not return an OIDC ID token.")
        claims = _verify_id_token(record, id_token, nonce)
        expires_at = time.time() + int(tokens.get("expires_in", 3600))
        credential = {
            "access_token": tokens.get("access_token"),
            "refresh_token": tokens.get("refresh_token"),
            "id_token": id_token,
            "expires_at": expires_at,
            "token_type": tokens.get("token_type", "Bearer"),
            "scope": tokens.get("scope", " ".join(record["scopes"])),
            "subject": claims.get("sub"),
            "profile": {key: claims[key] for key in ("name", "preferred_username", "email", "picture") if key in claims},
        }
        if not isinstance(credential["access_token"], str) or not credential["access_token"]:
            raise DuckIDError("Provider returned an empty access token.")
        self.catalog.vault.put(provider_token_key(self.name), credential)
        return {"provider": self.name, "subject": credential["subject"], "profile": credential["profile"], "expires_at": expires_at}

    def access_token(self) -> str:
        key = provider_token_key(self.name)
        credential = self.catalog.vault.get(key)
        if credential is None:
            raise DuckIDError(f"Provider '{self.name}' is not connected. Run 'duckid login {self.name}'.")
        if float(credential.get("expires_at", 0)) > time.time() + 60:
            return str(credential["access_token"])
        refresh_token = credential.get("refresh_token")
        if not refresh_token:
            raise DuckIDError(f"Provider '{self.name}' session expired. Run 'duckid login {self.name}'.")
        form = {"grant_type": "refresh_token", "client_id": self.record["client_id"], "refresh_token": str(refresh_token)}
        if self.record.get("client_secret"):
            form["client_secret"] = self.record["client_secret"]
        tokens = _post_form(self.record["metadata"]["token_endpoint"], form)
        updated = dict(credential)
        updated.update({
            "access_token": tokens.get("access_token"),
            "refresh_token": tokens.get("refresh_token", refresh_token),
            "expires_at": time.time() + int(tokens.get("expires_in", 3600)),
            "token_type": tokens.get("token_type", "Bearer"),
            "scope": tokens.get("scope", credential.get("scope", "")),
        })
        if not isinstance(updated["access_token"], str) or not updated["access_token"]:
            raise DuckIDError("Provider refresh returned an empty access token.")
        self.catalog.vault.put(key, updated)
        return updated["access_token"]

    def whoami(self) -> dict[str, Any]:
        credential = self.catalog.vault.get(provider_token_key(self.name))
        if not credential:
            raise DuckIDError(f"Provider '{self.name}' is not connected.")
        return {"provider": self.name, "subject": credential.get("subject"), **(credential.get("profile") or {})}

    def logout(self) -> bool:
        credential = self.catalog.vault.get(provider_token_key(self.name))
        if not credential:
            return False
        revoke_endpoint = self.record["metadata"].get("revocation_endpoint")
        refresh_token = credential.get("refresh_token")
        if isinstance(revoke_endpoint, str) and refresh_token:
            form = {"token": str(refresh_token), "client_id": self.record["client_id"]}
            if self.record.get("client_secret"):
                form["client_secret"] = self.record["client_secret"]
            try:
                _post_form(revoke_endpoint, form)
            except DuckIDError:
                pass
        return self.catalog.vault.delete(provider_token_key(self.name))
