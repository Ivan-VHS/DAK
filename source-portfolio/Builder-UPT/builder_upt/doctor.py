from __future__ import annotations
import json
import platform
from pathlib import Path
from .detect import inventory
from .executor import default_cache_root
from .packaging import EXCLUDED_DIRS

def diagnostics() -> dict[str, object]:
    tools = inventory()
    return {
        "schema": "builder-upt.diagnostics.v1",
        "host": {"system": platform.system(), "release": platform.release(), "machine": platform.machine(),
                 "python": platform.python_version()},
        "cache_root": str(default_cache_root()),
        "available_toolchains": [t.__dict__ for t in tools if t.available],
        "missing_toolchains": [t.name for t in tools if not t.available],
        "excluded_package_directories": sorted(EXCLUDED_DIRS),
    }
