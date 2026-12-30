"""OPlague's functional modules and declarative framework planning."""

from .impact import DIMENSIONS, PROFILES, get_profile, rank_profiles, search_profiles
from .plugins import PluginError, PluginManager, list_plugins
from .clife import EvidenceSnapshot, WorkbenchState, choose_recovery, export_evidence, save_evidence, load_evidence
from .framework_scale import (
    FrameworkContract, FrameworkHealth, FrameworkScaleError,
    from_plugin_specs, resolve_pipeline, validate_catalog,
)

from .inspection import (
    MAX_ARCHIVE_ENTRIES,
    MAX_COMPRESSION_RATIO,
    MAX_EXPANDED_BYTES,
    MAX_INF_BYTES,
    MAX_PACKAGE_BYTES,
    inspect_package,
    parse_inf_text,
)

__all__ = [
    "DIMENSIONS", "PROFILES", "get_profile", "rank_profiles", "search_profiles",
    "PluginError", "PluginManager", "list_plugins",
    "EvidenceSnapshot", "WorkbenchState", "choose_recovery", "export_evidence",
    "save_evidence", "load_evidence",
    "FrameworkContract", "FrameworkHealth", "FrameworkScaleError",
    "from_plugin_specs", "resolve_pipeline", "validate_catalog",
    "MAX_ARCHIVE_ENTRIES", "MAX_COMPRESSION_RATIO", "MAX_EXPANDED_BYTES",
    "MAX_INF_BYTES", "MAX_PACKAGE_BYTES", "inspect_package", "parse_inf_text",
]
