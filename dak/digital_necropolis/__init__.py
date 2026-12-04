"""Governed, local-first digital heritage archive services.

This package implements archive preservation and directive enforcement only.
It does not implement a consciousness upload, a living-person preservation
workflow, or an autonomous post-mortem agent runtime.
"""

from .service import (
    ArchiveError,
    AuthorizationError,
    DigitalDirective,
    DigitalNecropolisService,
    FixityReport,
    IntegrityError,
)

__all__ = [
    "ArchiveError",
    "AuthorizationError",
    "DigitalDirective",
    "DigitalNecropolisService",
    "FixityReport",
    "IntegrityError",
]
