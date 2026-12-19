"""Loopback-only DuckID OpenID Provider with PKCE, approval, and rotating refresh tokens."""
from __future__ import annotations

import hashlib
import html
import json
import re
import secrets
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlencode, urlsplit, urlunsplit
from typing import Any

from duckid.errors import DuckIDError
from duckid.identity_store import IdentityStore
from duckid.oidc_issuer import OIDCIssuer, REFRESH_TOKEN_TTL, b64url

_MAX_BODY = 32 * 1024


def _pkce_challenge(verifier: str) -> str:
    return b64url(hashlib.sha256(verifier.encode("ascii")).digest())


class DuckIDOIDCServer:
    """A local OIDC authority. It never binds to a LAN or public interface."""

    def __init__(self, store: IdentityStore | None = None, host: str = "127.0.0.1", port: int = 8768) -> None:
        if host != "127.0.0.1":
            raise DuckIDError("DuckID's local issuer must bind to 127.0.0.1 only.")
        self.store = store or IdentityStore()
        self.store.profile()
        self.issuer = OIDCIssuer(self.store, port)
        self.host = host
        self.port = port
        self._pending: dict[str, dict[str, Any]] = {}
        self._codes: dict[str, dict[str, Any]] = {}
        stored_revocations = self.store.vault.get("oidc-revoked-jtis") or {"items": {}}
        now = int(time.time())
        raw_items = stored_revocations.get("items", {})
        items = raw_items if isinstance(raw_items, dict) else {}
        self._revoked_jtis: set[str] = {
            jti for jti, expiry in items.items()
            if isinstance(jti, str) and isinstance(expiry, int) and expiry > now
        }
        if len(self._revoked_jtis) != len(items) or not isinstance(raw_items, dict):
            self.store.vault.put("oidc-revoked-jtis", {
                "items": {jti: expiry for jti, expiry in items.items()
                          if isinstance(jti, str) and isinstance(expiry, int) and expiry > now}
            })
        self._lock = threading.RLock()
        owner = self

        class Handler(BaseHTTPRequestHandler):
            server_version = "DuckID/0.3"
            sys_version = ""

            def log_message(self, _format: str, *_args: Any) -> None:
                # OAuth codes and state parameters must never enter server logs.
                return

            def _local_host_ok(self) -> bool:
                host_header = (self.headers.get("Host") or "").lower()
                expected = {f"127.0.0.1:{owner.port}", f"localhost:{owner.port}"}
                return host_header in expected

            def _headers(self, content_type: str = "application/json; charset=utf-8") -> None:
                self.send_header("Content-Type", content_type)
                self.send_header("Cache-Control", "no-store")
                self.send_header("Pragma", "no-cache")
                self.send_header("X-Content-Type-Options", "nosniff")
                self.send_header("Referrer-Policy", "no-referrer")
                self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'")

            def _json(self, status: int, payload: dict[str, Any]) -> None:
                body = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
                self.send_response(status)
                self._headers()
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

            def _page(self, status: int, title: str, message: str, challenge_id: str | None = None, app_name: str = "") -> None:
                content = ""
                if challenge_id:
                    safe_id = html.escape(challenge_id, quote=True)
                    safe_app = html.escape(app_name)
                    content = (
                        f"<p><strong>{safe_app}</strong> requests access to your Duck identity.</p>"
                        f"<p>Permissions: {html.escape(owner._approval_description(challenge_id))}</p>"
                        "<form method='post' action='/approve'>"
                        f"<input type='hidden' name='challenge_id' value='{safe_id}'>"
                        "<button name='decision' value='approve'>Allow</button> "
                        "<button name='decision' value='deny'>Deny</button></form>"
                    )
                page = (
                    "<!doctype html><html lang='en'><meta charset='utf-8'>"
                    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
                    "<title>DuckID approval</title><body style='font:16px system-ui;max-width:680px;"
                    "margin:10vh auto;padding:28px;background:#101010;color:#eee'>"
                    f"<h1>{html.escape(title)}</h1><p>{html.escape(message)}</p>{content}"
                    "</body></html>"
                ).encode("utf-8")
                self.send_response(status)
                self._headers("text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(page)))
                self.end_headers()
                self.wfile.write(page)

            def _form(self) -> dict[str, str]:
                content_type = (self.headers.get("Content-Type") or "").split(";", 1)[0].strip().lower()
                if content_type != "application/x-www-form-urlencoded":
                    raise DuckIDError("Requests must use application/x-www-form-urlencoded.")
                try:
                    length = int(self.headers.get("Content-Length", "0"))
                except ValueError as exc:
                    raise DuckIDError("Invalid request length.") from exc
                if length <= 0 or length > _MAX_BODY:
                    raise DuckIDError("Request body is empty or too large.")
                raw = self.rfile.read(length).decode("utf-8")
                values = parse_qs(raw, keep_blank_values=True, strict_parsing=True)
                return {key: items[0] for key, items in values.items() if items}

            def do_GET(self) -> None:
                if not self._local_host_ok():
                    self._json(421, {"error": "misdirected_request"})
                    return
                parsed = urlsplit(self.path)
                if parsed.path == "/.well-known/openid-configuration":
                    self._json(200, owner.issuer.metadata())
                    return
                if parsed.path == "/jwks.json":
                    self._json(200, owner.issuer.jwks())
                    return
                if parsed.path == "/healthz":
                    self._json(200, {"service": "DuckID", "ready": True, "issuer": owner.issuer.issuer, **owner.store.status()})
                    return
                if parsed.path == "/authorize":
                    query = {key: values[0] for key, values in parse_qs(parsed.query).items() if values}
                    owner._authorize(self, query)
                    return
                if parsed.path == "/userinfo":
                    owner._userinfo(self)
                    return
                self._json(404, {"error": "not_found"})

            def do_POST(self) -> None:
                if not self._local_host_ok():
                    self._json(421, {"error": "misdirected_request"})
                    return
                try:
                    if self.path == "/approve":
                        owner._approve(self, self._form())
                    elif self.path == "/token":
                        owner._token(self, self._form())
                    elif self.path == "/revoke":
                        owner._revoke(self, self._form())
                    else:
                        self._json(404, {"error": "not_found"})
                except (DuckIDError, UnicodeDecodeError, ValueError) as exc:
                    self._json(400, {"error": "invalid_request", "error_description": str(exc)})

        self.httpd = ThreadingHTTPServer((host, port), Handler)
        self.httpd.daemon_threads = True
        self.port = int(self.httpd.server_address[1])
        if self.issuer.issuer != f"http://127.0.0.1:{self.port}":
            self.issuer = OIDCIssuer(self.store, self.port)

    def _approval_description(self, challenge_id: str) -> str:
        pending = self._pending.get(challenge_id, {})
        descriptions = []
        if "profile" in pending.get("scope", []):
            descriptions.append("read your local display name")
        if "offline_access" in pending.get("scope", []):
            descriptions.append("keep this app signed in with a rotating session for up to 30 days")
        return "sign in" + (" and " + " and ".join(descriptions) if descriptions else "")

    def _authorize(self, handler: BaseHTTPRequestHandler, query: dict[str, str]) -> None:
        required = ("client_id", "redirect_uri", "response_type", "scope", "state", "nonce", "code_challenge", "code_challenge_method")
        if any(not query.get(key) for key in required):
            handler._page(400, "Invalid authorization request", "Required OIDC and PKCE parameters are missing.")
            return
        client = self.store.get_client(query["client_id"])
        if client is None or query["redirect_uri"] != client.get("redirect_uri"):
            handler._page(400, "Unknown application", "This application is not registered or its callback does not match.")
            return
        scopes = sorted(set(query["scope"].split()))
        if query["response_type"] != "code" or query["code_challenge_method"] != "S256" or not set(scopes).issubset(set(client.get("scope", []))) or "openid" not in scopes:
            handler._page(400, "Unsupported authorization request", "DuckID requires authorization code flow with PKCE S256 and registered scopes.")
            return
        if (len(query["state"]) > 256 or len(query["nonce"]) > 256
                or not re.fullmatch(r"[A-Za-z0-9_-]{43}", query["code_challenge"])):
            handler._page(400, "Invalid authorization request", "State, nonce or PKCE challenge has an invalid format.")
            return
        challenge_id = secrets.token_urlsafe(32)
        with self._lock:
            now = time.time()
            self._pending = {key: value for key, value in self._pending.items() if value["expires_at"] > now}
            self._codes = {key: value for key, value in self._codes.items() if value["expires_at"] > now}
            if len(self._pending) >= 256 or len(self._codes) >= 256:
                handler._page(429, "Too many sign-in requests", "Close unused approval pages and try again.")
                return
            self._pending[challenge_id] = {
                "client_id": client["client_id"],
                "redirect_uri": client["redirect_uri"],
                "scope": scopes,
                "state": query["state"],
                "nonce": query["nonce"],
                "code_challenge": query["code_challenge"],
                "expires_at": time.time() + 180,
            }
        handler._page(200, "Approve DuckID sign-in", "A local application is asking to use your Duck identity. Review the name and permissions below.", challenge_id, client["client_name"])

    def _approve(self, handler: BaseHTTPRequestHandler, form: dict[str, str]) -> None:
        origin = handler.headers.get("Origin")
        if origin and origin.rstrip("/") != self.issuer.issuer:
            handler._json(403, {"error": "access_denied"})
            return
        challenge_id = form.get("challenge_id", "")
        decision = form.get("decision", "")
        with self._lock:
            pending = self._pending.pop(challenge_id, None)
        if not pending or pending["expires_at"] < time.time():
            handler._page(400, "Request expired", "Start sign-in again from the application.")
            return
        if decision != "approve":
            params = {"error": "access_denied", "state": pending["state"]}
        else:
            code = secrets.token_urlsafe(32)
            with self._lock:
                self._codes[hashlib.sha256(code.encode()).hexdigest()] = {**pending, "expires_at": time.time() + 90}
            params = {"code": code, "state": pending["state"]}
        redirect = urlsplit(pending["redirect_uri"])
        callback = urlunsplit((redirect.scheme, redirect.netloc, redirect.path, urlencode(params), ""))
        handler.send_response(302)
        handler.send_header("Location", callback)
        handler.send_header("Cache-Control", "no-store")
        handler.send_header("Referrer-Policy", "no-referrer")
        handler.send_header("Content-Length", "0")
        handler.end_headers()

    def _token(self, handler: BaseHTTPRequestHandler, form: dict[str, str]) -> None:
        grant_type = form.get("grant_type")
        if grant_type == "authorization_code":
            code = form.get("code", "")
            code_hash = hashlib.sha256(code.encode()).hexdigest()
            # Pop under lock: authorization codes are single-use, even under concurrent redemption.
            with self._lock:
                record = self._codes.pop(code_hash, None)
            if not record or record["expires_at"] < time.time():
                raise DuckIDError("Authorization code is invalid or expired.")
            client = self.store.get_client(form.get("client_id", ""))
            verifier = form.get("code_verifier", "")
            if (not client or record["client_id"] != client["client_id"]
                    or form.get("redirect_uri") != record["redirect_uri"]
                    or not re.fullmatch(r"[A-Za-z0-9._~-]{43,128}", verifier)):
                raise DuckIDError("Client, redirect URI or PKCE verifier does not match.")
            if not secrets.compare_digest(_pkce_challenge(verifier), record["code_challenge"]):
                raise DuckIDError("PKCE verification failed.")
            profile = self.store.profile()
            tokens = self.issuer.issue_pair(client, profile, record["scope"], record["nonce"])
            if "offline_access" in record["scope"]:
                tokens["refresh_token"] = self._new_refresh_token(client["client_id"], profile["sub"], record["scope"])
            handler._json(200, tokens)
            return
        if grant_type == "refresh_token":
            refresh_token = form.get("refresh_token", "")
            refresh_hash = hashlib.sha256(refresh_token.encode()).hexdigest()
            with self._lock:
                stored = self.store.get_refresh_tokens()
                record = stored.get("items", {}).pop(refresh_hash, None)
                if record is None or record.get("expires_at", 0) < time.time() or record.get("client_id") != form.get("client_id"):
                    handler._json(400, {"error": "invalid_grant"})
                    return
                self.store.save_refresh_tokens(stored)
            client = self.store.get_client(record["client_id"])
            if client is None or "offline_access" not in record.get("scope", []):
                handler._json(400, {"error": "invalid_client"})
                return
            tokens = self.issuer.issue_pair(client, self.store.profile(), record["scope"])
            tokens["refresh_token"] = self._new_refresh_token(client["client_id"], record["sub"], record["scope"])
            handler._json(200, tokens)
            return
        handler._json(400, {"error": "unsupported_grant_type"})

    def _new_refresh_token(self, client_id: str, subject: str, scopes: list[str]) -> str:
        token = secrets.token_urlsafe(48)
        token_hash = hashlib.sha256(token.encode()).hexdigest()
        with self._lock:
            stored = self.store.get_refresh_tokens()
            items = stored.setdefault("items", {})
            now = int(time.time())
            stored["items"] = {key: value for key, value in items.items() if value.get("expires_at", 0) > now}
            stored["items"][token_hash] = {
                "client_id": client_id,
                "sub": subject,
                "scope": scopes,
                "created_at": now,
                "expires_at": now + REFRESH_TOKEN_TTL,
            }
            self.store.save_refresh_tokens(stored)
        return token

    def _userinfo(self, handler: BaseHTTPRequestHandler) -> None:
        authorization = handler.headers.get("Authorization", "")
        if not authorization.startswith("Bearer "):
            handler._json(401, {"error": "invalid_token"})
            return
        try:
            claims = self.issuer.decode_access_token(authorization[7:])
        except DuckIDError:
            handler._json(401, {"error": "invalid_token"})
            return
        if claims.get("jti") in self._revoked_jtis:
            handler._json(401, {"error": "invalid_token"})
            return
        profile = self.store.profile()
        result = {"sub": profile["sub"]}
        if "profile" in str(claims.get("scope", "")).split():
            result.update({"name": profile["display_name"], "preferred_username": profile["preferred_username"]})
        handler._json(200, result)

    def _revoke(self, handler: BaseHTTPRequestHandler, form: dict[str, str]) -> None:
        token = form.get("token", "")
        if not token:
            handler._json(200, {})
            return
        token_hash = hashlib.sha256(token.encode()).hexdigest()
        with self._lock:
            stored = self.store.get_refresh_tokens()
            if stored.get("items", {}).pop(token_hash, None) is not None:
                self.store.save_refresh_tokens(stored)
                handler._json(200, {})
                return
        try:
            claims = self.issuer.decode_access_token(token)
            jti = claims.get("jti")
            expires_at = claims.get("exp")
            if isinstance(jti, str) and isinstance(expires_at, int) and expires_at > int(time.time()):
                with self._lock:
                    saved = self.store.vault.get("oidc-revoked-jtis") or {"items": {}}
                    items = {
                        key: expiry for key, expiry in saved.get("items", {}).items()
                        if isinstance(key, str) and isinstance(expiry, int) and expiry > int(time.time())
                    }
                    items[jti] = expires_at
                    # Access tokens are short-lived. Bound the revocation journal
                    # to prevent untrusted local apps from growing it indefinitely.
                    items = dict(sorted(items.items(), key=lambda item: item[1], reverse=True)[:5000])
                    self.store.vault.put("oidc-revoked-jtis", {"items": items})
                    self._revoked_jtis = set(items)
        except DuckIDError:
            pass
        handler._json(200, {})

    def serve_forever(self) -> None:
        print(f"DuckID local OpenID Provider listening at {self.issuer.issuer}")
        print("Bound to loopback only. Press Ctrl+C to stop.")
        try:
            self.httpd.serve_forever(poll_interval=0.25)
        except KeyboardInterrupt:
            pass
        finally:
            self.httpd.server_close()
