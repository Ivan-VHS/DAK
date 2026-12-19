"""Cryptographic primitives for DuckID's loopback-only OpenID Provider."""
from __future__ import annotations

import base64
import hashlib
import time
from typing import Any

from duckid.errors import DuckIDError
from duckid.identity_store import IdentityStore

ISSUER_HOST = "127.0.0.1"
DEFAULT_PORT = 8768
ACCESS_TOKEN_TTL = 600
REFRESH_TOKEN_TTL = 30 * 24 * 60 * 60


def b64url(data: bytes) -> str:
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode("ascii")


class OIDCIssuer:
    """Issue Ed25519-signed ID and access tokens for registered local apps."""

    def __init__(self, store: IdentityStore, port: int = DEFAULT_PORT) -> None:
        self.store = store
        self.issuer = f"http://{ISSUER_HOST}:{port}"
        self._private_key, self._public_key, self.kid = self._load_or_create_key()

    def _load_or_create_key(self):
        try:
            from cryptography.hazmat.primitives import serialization
            from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
        except ImportError as exc:
            raise DuckIDError("Install DuckID's cryptography dependency to initialize the local issuer.") from exc

        record = self.store.vault.get("oidc-signing-key")
        if record and isinstance(record.get("private_pem"), str):
            try:
                private_key = serialization.load_pem_private_key(record["private_pem"].encode("ascii"), password=None)
            except (ValueError, TypeError) as exc:
                raise DuckIDError("DuckID signing key is damaged. Do not delete it unless you intend to invalidate every app session.") from exc
            if not isinstance(private_key, Ed25519PrivateKey):
                raise DuckIDError("Stored DuckID signing key is not Ed25519.")
        else:
            self.store.vault.check_available()
            private_key = Ed25519PrivateKey.generate()
            private_pem = private_key.private_bytes(
                serialization.Encoding.PEM,
                serialization.PrivateFormat.PKCS8,
                serialization.NoEncryption(),
            ).decode("ascii")
            self.store.vault.put("oidc-signing-key", {"private_pem": private_pem, "algorithm": "EdDSA", "created_at": int(time.time())})

        public_key = private_key.public_key()
        raw_public = public_key.public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
        kid = hashlib.sha256(raw_public).hexdigest()[:24]
        return private_key, public_key, kid

    def metadata(self) -> dict[str, Any]:
        return {
            "issuer": self.issuer,
            "authorization_endpoint": self.issuer + "/authorize",
            "token_endpoint": self.issuer + "/token",
            "userinfo_endpoint": self.issuer + "/userinfo",
            "jwks_uri": self.issuer + "/jwks.json",
            "revocation_endpoint": self.issuer + "/revoke",
            "response_types_supported": ["code"],
            "grant_types_supported": ["authorization_code", "refresh_token"],
            "subject_types_supported": ["public"],
            "id_token_signing_alg_values_supported": ["EdDSA"],
            "token_endpoint_auth_methods_supported": ["none"],
            "code_challenge_methods_supported": ["S256"],
            "scopes_supported": ["openid", "profile", "offline_access"],
            "claims_supported": ["iss", "sub", "aud", "iat", "exp", "nonce", "name", "preferred_username"],
        }

    def jwks(self) -> dict[str, Any]:
        from cryptography.hazmat.primitives import serialization
        raw = self._public_key.public_bytes(serialization.Encoding.Raw, serialization.PublicFormat.Raw)
        return {"keys": [{"kty": "OKP", "crv": "Ed25519", "use": "sig", "alg": "EdDSA", "kid": self.kid, "x": b64url(raw)}]}

    def issue_pair(self, client: dict[str, Any], profile: dict[str, Any], scopes: list[str], nonce: str | None = None) -> dict[str, Any]:
        try:
            import jwt
        except ImportError as exc:
            raise DuckIDError("Install DuckID's PyJWT dependency to issue local tokens.") from exc
        import secrets
        now = int(time.time())
        base_claims = {
            "iss": self.issuer,
            "sub": profile["sub"],
            "aud": client["client_id"],
            "iat": now,
            "auth_time": now,
        }
        access_claims = {
            **base_claims,
            "exp": now + ACCESS_TOKEN_TTL,
            "jti": b64url(secrets.token_bytes(18)),
            "client_id": client["client_id"],
            "scope": " ".join(scopes),
            "token_use": "access",
        }
        id_claims = {**base_claims, "exp": now + ACCESS_TOKEN_TTL}
        if nonce:
            id_claims["nonce"] = nonce
        if "profile" in scopes:
            id_claims["name"] = profile["display_name"]
            id_claims["preferred_username"] = profile["preferred_username"]
        headers = {"kid": self.kid}
        access_token = jwt.encode(access_claims, self._private_key, algorithm="EdDSA", headers={**headers, "typ": "at+jwt"})
        id_token = jwt.encode(id_claims, self._private_key, algorithm="EdDSA", headers={**headers, "typ": "JWT"})
        return {"access_token": access_token, "id_token": id_token, "token_type": "Bearer", "expires_in": ACCESS_TOKEN_TTL, "scope": " ".join(scopes)}

    def decode_access_token(self, token: str) -> dict[str, Any]:
        try:
            import jwt
            claims = jwt.decode(token, self._public_key, algorithms=["EdDSA"], issuer=self.issuer, options={"verify_aud": False})
        except Exception as exc:
            raise DuckIDError("Access token is invalid or expired.") from exc
        if claims.get("token_use") != "access" or not isinstance(claims.get("client_id"), str):
            raise DuckIDError("Token is not a DuckID access token.")
        if claims.get("aud") != claims.get("client_id"):
            raise DuckIDError("Token audience does not match its client.")
        if self.store.get_client(claims["client_id"]) is None:
            raise DuckIDError("The application that received this token has been revoked.")
        return claims
