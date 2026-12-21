"""DuckID shared identity and credential broker."""

__version__ = "0.3.0"

from duckid.errors import DuckIDError, VaultUnavailable

__all__ = ["DuckIDError", "VaultUnavailable", "__version__"]
