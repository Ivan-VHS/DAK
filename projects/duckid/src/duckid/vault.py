"""OS-backed secret storage. There is intentionally no file fallback."""

from __future__ import annotations

import json
import re
from typing import Any

from duckid.errors import VaultUnavailable

_SERVICE_NAME = "DuckID"
_PROVIDER_NAME = re.compile(r"^[a-z][a-z0-9-]{0,31}$")


class CredentialVault:
    """Store provider configuration and credentials in the OS keyring."""

    _SECURE_BACKEND_PREFIXES = (
        "keyring.backends.Windows",
        "keyring.backends.macOS",
        "keyring.backends.SecretService",
        "keyring.backends.libsecret",
        "keyring.backends.kwallet",
    )

    @classmethod
    def _is_native_secure_backend(cls, backend: Any) -> bool:
        try:
            priority = float(backend.priority)
        except (AttributeError, TypeError, ValueError):
            return False
        module_name = type(backend).__module__
        return priority > 0 and any(
            module_name.startswith(prefix) for prefix in cls._SECURE_BACKEND_PREFIXES
        )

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
            backend_module = type(backend).__module__
        except Exception as exc:
            raise VaultUnavailable(
                "The operating-system credential store is unavailable. "
                "Configure Windows Credential Manager, macOS Keychain, "
                "or a Linux Secret Service/KWallet backend."
            ) from exc

        if not self._is_native_secure_backend(backend):
            raise VaultUnavailable(
                "DuckID requires a native OS credential backend "
                "(Windows Credential Manager, macOS Keychain, Linux Secret Service or KWallet). "
                "File-based and plaintext keyring backends are deliberately refused."
            )
        return keyring

    @staticmethod
    def _validate_provider(provider: str) -> str:
        if not isinstance(provider, str) or not _PROVIDER_NAME.fullmatch(provider):
            raise ValueError("Invalid provider identifier.")
        return provider

    def check_available(self) -> None:
        """Fail before a setup flow starts if no secure OS credential store is ready."""
        self._keyring()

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
                "The stored DuckID record is damaged. Remove it and configure again."
            ) from exc
        if not isinstance(value, dict):
            raise VaultUnavailable("The stored DuckID record is invalid.")
        return value

    def put(self, provider: str, credential: dict[str, Any]) -> None:
        provider = self._validate_provider(provider)
        if not isinstance(credential, dict) or not credential:
            raise ValueError("A non-empty credential record is required.")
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
        delete_error = getattr(getattr(keyring, "errors", None), "PasswordDeleteError", None)
        try:
            keyring.delete_password(_SERVICE_NAME, provider)
            return True
        except Exception as exc:
            if delete_error is not None and isinstance(exc, delete_error):
                return False
            raise VaultUnavailable(
                "Could not remove credentials from the OS credential store."
            ) from exc
