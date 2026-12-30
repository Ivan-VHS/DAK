from __future__ import annotations

import json
from functools import lru_cache
from pathlib import Path
from typing import Any

MODULE_ROOT = Path(__file__).resolve().parent
SOURCE_ROOT = MODULE_ROOT.parents[1]
# In a source checkout, keep the human-authored root RPR modules authoritative.
# In a wheel/PyInstaller build, fall back to the packaged asset copies.
PROJECT_ROOT = SOURCE_ROOT if (SOURCE_ROOT / "reaper").is_dir() else (MODULE_ROOT / "assets")
CONTRACT_PATH = MODULE_ROOT / "assets" / "noi_pipeline_contract.v1.json"


@lru_cache(maxsize=1)
def load_contract() -> dict[str, Any]:
    """Load the generated, versioned contract projection of the normative Reaper source."""
    payload = json.loads(CONTRACT_PATH.read_text(encoding="utf-8"))
    if payload.get("schema") != "noi.pipeline-contract.v1":
        raise ValueError("Unsupported Noi pipeline contract")
    if payload.get("source_language") != "Reaper":
        raise ValueError("Noi pipeline source must remain authored in Reaper")
    return payload


def source_modules() -> tuple[Path, ...]:
    contract = load_contract()
    return tuple(PROJECT_ROOT / item for item in contract.get("source_modules", ()))


def validate_rpr_sources() -> tuple[bool, list[str]]:
    failures: list[str] = []
    for path in source_modules():
        if not path.is_file():
            failures.append(f"Missing Reaper source: {path.name}")
            continue
        source = path.read_text(encoding="utf-8")
        if "export craft" not in source or "yield" not in source:
            failures.append(f"Invalid Reaper module surface: {path.name}")
    return not failures, failures


PIPELINE_ORDER = tuple(load_contract()["pipeline_order"])
ALLOWED_MOD_STEPS = frozenset(load_contract()["allowed_mod_steps"])
FOCUS_MODES = tuple(load_contract()["focus_modes"])
