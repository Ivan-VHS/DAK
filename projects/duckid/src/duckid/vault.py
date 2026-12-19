"""OS-backed credential storage. There is intentionally no file fallback."""

from __future__ import annotations

import json
import re
from typing import Any

from duckid.errors import VaultUnavailable

_SERVICE_NAME = "DuckID"
_PROVIDER_NAME = re.compile(r"^[a-z][a-z0-9-]{0,31}$")


class CredentialVault:
    """Store provider records in the active operating-system keyring."""

    def __init__(self, keyring_module: Any | None = None) -> None:
        self._keyring_module = keyring_module

    def _keyring(self) -> Any:
        if self._keyring_module is not None:
            return self._keyring_module

        try:
            import keyring
        except ImportError as exc:
            raise VaultUnavailable(
                "DuckID needs the 'keyring' package. Install the project dependencies."
            ) from exc

        try:
            backend = keyring.get_keyring()
            priority = float(backend.priority)
        except Exception as exc:
            raise VaultUnavailable(
                "The operating-system credential store is unavailable. "
                "Configure Windows Credential Manager, macOS Keychain, "
                "or a Linux Secret Service backend."
            ) from exc

        if priority <= 0:
            raise VaultUnavailable(
                "No secure OS credential backend is configured. "
                "DuckID will not store tokens in plaintext."
            )
        return keyring

    @staticmethod
    def _validate_provider(provider: str) -> str:
        if not isinstance(provider, str) or not _PROVIDER_NAME.fullmatch(provider):
            raise ValueError("Invalid provider identifier.")
        return provider

    def get(self, provider: str) -> dict[str, Any] | None:
        provider = self._validate_provider(provider)
        keyring = self._keyring()
        try:
            raw = keyring.get_password(_SERVICE_NAME, provider)
        except Exception as exc:
            raise VaultUnavailable("Could not read the OS credential store.") from exc

        if raw is None:
            return None
        try:
            value = json.loads(raw)
        except (TypeError, json.JSONDecodeError) as exc:
            raise VaultUnavailable(
                "The stored DuckID credential is damaged. Remove it and sign in again."
            ) from exc
        if not isinstance(value, dict) or not isinstance(value.get("access_token"), str):
            raise VaultUnavailable(
                "The stored DuckID credential has an invalid shape. Sign in again."
            )
        return value

    def put(self, provider: str, credential: dict[str, Any]) -> None:
        provider = self._validate_provider(provider)
        if not isinstance(credential, dict) or not isinstance(
            credential.get("access_token"), str
        ):
            raise ValueError("A credential record must contain an access_token.")
        keyring = self._keyring()
        serialized = json.dumps(credential, separators=(",", ":"), sort_keys=True)
        try:
            keyring.set_password(_SERVICE_NAME, provider, serialized)
        except Exception as exc:
            raise VaultUnavailable(
                "Could not save credentials to the OS credential store."
            ) from exc

    def delete(self, provider: str) -> bool:
        provider = self._validate_provider(provider)
        keyring = self._keyring()
        try:
            keyring.delete_password(_SERVICE_NAME, provider)
            return True
        except getattr(getattr(keyring, "errors", object()), "PasswordDeleteError", Exception):
            return False
        except Exception as exc:
            raise VaultUnavailable(
                "Could not remove credentials from the OS credential store."
            ) from exc
