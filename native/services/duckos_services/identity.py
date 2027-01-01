"""DuckID adapter for DuckOS user-space services.

Importing the core services package does not require DuckID to be installed.
Identity features load the optional DuckID package only when invoked.
"""
from __future__ import annotations

from collections.abc import Callable, Sequence

from .common import ServiceError


def _load_cli() -> Callable[[Sequence[str] | None], int]:
    try:
        from duckid.cli import main
    except ImportError as exc:
        raise ServiceError(
            "DuckID is not installed. Run: python -m pip install ./projects/duckid"
        ) from exc
    return main


def _load_sdk() -> Callable[[str], str]:
    try:
        from duckid.sdk import get_access_token
    except ImportError as exc:
        raise ServiceError(
            "DuckID is not installed. Run: python -m pip install ./projects/duckid"
        ) from exc
    return get_access_token


def _load_local_sdk() -> Callable[..., str]:
    try:
        from duckid.sdk import get_local_access_token
    except ImportError as exc:
        raise ServiceError(
            "DuckID is not installed. Run: python -m pip install ./projects/duckid"
        ) from exc
    return get_local_access_token


def dispatch(arguments: Sequence[str]) -> int:
    """Dispatch an identity subcommand to DuckID without exposing secrets."""
    argv = list(arguments) or ["status"]
    try:
        return int(_load_cli()(argv))
    except ServiceError:
        raise
    except Exception as exc:
        raise ServiceError(f"DuckID command failed: {exc}") from exc


def get_access_token(provider: str) -> str:
    """Return a provider token in memory for a trusted native application."""
    try:
        token = _load_sdk()(provider)
    except ServiceError:
        raise
    except Exception as exc:
        raise ServiceError(f"Could not obtain the {provider} identity: {exc}") from exc
    if not isinstance(token, str) or not token:
        raise ServiceError("DuckID returned an empty provider token.")
    return token


def get_local_access_token(client_id: str, redirect_uri: str, *, issuer: str | None = None) -> str:
    """Return a local Duck identity token for a registered native application."""
    try:
        token = _load_local_sdk()(client_id, redirect_uri, issuer=issuer)
    except ServiceError:
        raise
    except Exception as exc:
        raise ServiceError(f"Could not obtain the local Duck identity: {exc}") from exc
    if not isinstance(token, str) or not token:
        raise ServiceError("DuckID returned an empty local identity token.")
    return token
