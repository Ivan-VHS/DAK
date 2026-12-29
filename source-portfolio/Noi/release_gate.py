from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from . import __version__
from .ai_scale import discover_backend
from .ecosystem import integration_report
from .lookdev import LENS_PROFILE_IDS, LENS_PROFILES, LUT_CATEGORIES, SHADER_NAMES, available_shaders, iter_lut_files, validate_lut_file
from .mods import list_mods
from .rpr_contract import CONTRACT_PATH, PROJECT_ROOT, load_contract
from .ui_contract import build_ui_contract_receipt

ROOT = PROJECT_ROOT
ASSET_ROOT = Path(__file__).resolve().parent / "assets"


def build_release_receipt() -> dict[str, Any]:
    failures: list[str] = []
    warnings: list[str] = []
    luts = list(iter_lut_files())
    invalid_luts = [str(path.relative_to(ROOT)) for path in luts if not validate_lut_file(path)[0]]
    if len(LUT_CATEGORIES) != 15 or sum(map(len, LUT_CATEGORIES.values())) != 150 or len(luts) != 150:
        failures.append("LUT library is not exactly 15 categories / 150 files")
    if invalid_luts:
        failures.extend(f"Invalid LUT: {path}" for path in invalid_luts[:20])
    shaders = available_shaders()
    if len(shaders) != len(SHADER_NAMES):
        failures.append("Shader pack is incomplete")
    for _, path in shaders:
        content = path.read_text(encoding="utf-8")
        if "//!HOOK" not in content or "vec4 hook()" not in content:
            failures.append(f"Shader hook directives missing: {path.name}")
    focus = [ASSET_ROOT / "shaders" / name for name in ("noi_focus_peaking_soft.glsl", "noi_focus_peaking.glsl", "noi_focus_peaking_strong.glsl")]
    for path in focus:
        if not path.is_file() or "//!HOOK" not in path.read_text(encoding="utf-8"):
            failures.append(f"Focus shader missing or invalid: {path.name}")
    mods = list_mods()
    if len(mods) < 23:
        failures.append("Built-in mod pack contains fewer than 23 valid .noi-mod packages")
    try:
        contract = load_contract()
        if contract.get("version") != __version__:
            warnings.append("Pipeline contract version differs from package version")
    except Exception as exc:
        failures.append(f"Reaper pipeline contract failed: {exc}")
    rpr_files = sorted((ROOT / "reaper").glob("*.rpr"))
    if len(rpr_files) < 4:
        failures.append("Reaper source modules are incomplete")
    if set(LENS_PROFILE_IDS) != set(LENS_PROFILES) or len(set(LENS_PROFILE_IDS.values())) != len(LENS_PROFILE_IDS):
        failures.append("Optics display-label to Reaper-ID registry is incomplete or ambiguous")
    else:
        optics_source = (ROOT / "reaper" / "noi_optics.rpr").read_text(encoding="utf-8")
        absent_ids = [profile_id for profile_id in LENS_PROFILE_IDS.values() if f'"{profile_id}"' not in optics_source]
        if absent_ids:
            failures.append(f"Reaper optics catalogue is missing {len(absent_ids)} GUI profile ID(s)")
    if not (ASSET_ROOT / "THIRD_PARTY_NOTICES.md").is_file() or not (ASSET_ROOT / "LICENSE").is_file():
        failures.append("Packaged license or third-party notices are missing")
    ui_receipt = build_ui_contract_receipt()
    if ui_receipt["status"] == "FAIL":
        failures.extend(f"UI contract: {item}" for item in ui_receipt["failures"])
    ai = discover_backend()
    if not ai.available:
        warnings.append("No compatible real-time AI Video Scale backend is installed; neural features remain unavailable")
    # The four-function feature fabric is versioned and each group must be a
    # real, owned contract with a substantial tag inventory (not a flat buzzword dump).
    catalog_path = ROOT / "integrations" / "feature_catalog.v1.json"
    if not catalog_path.is_file():
        catalog_path = ASSET_ROOT / "feature_catalog.v1.json"
    try:
        catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
        groups = catalog.get("grouping", [])
        if catalog.get("schema") != "noi.feature-catalog.v1" or catalog.get("function_count") != 4 or len(groups) != 4:
            failures.append("Four-function feature catalog schema is invalid")
        short_groups = [group.get("id", "unknown") for group in groups if len(set(group.get("tags", []))) < 50]
        if short_groups:
            failures.append(f"Feature groups contain fewer than 50 unique tags: {', '.join(short_groups)}")
    except (OSError, ValueError, TypeError) as exc:
        catalog = {}
        groups = []
        failures.append(f"Feature catalog failed: {exc}")
    fabric_path = ROOT / "integrations" / "studio_fabric_contract.v1.json"
    if not fabric_path.is_file():
        fabric_path = ASSET_ROOT / "studio_fabric_contract.v1.json"
    try:
        fabric = json.loads(fabric_path.read_text(encoding="utf-8"))
        if fabric.get("schema") != "noi.studio-fabric-contract.v1" or len(fabric.get("functions", [])) != 4:
            failures.append("Studio fabric contract is invalid")
    except (OSError, ValueError, TypeError) as exc:
        failures.append(f"Studio fabric contract failed: {exc}")
    native_root = ROOT / "native"
    native_core_available = all((native_root / item).is_file() for item in (
        "CMakeLists.txt", "include/noi/studio_core.hpp", "src/studio_core.cpp", "src/smoke.cpp"
    ))
    if native_root.exists() and not native_core_available:
        failures.append("C++20 native core source is incomplete")
    integrations = integration_report()
    required = {"Pytyliki", "Reaper", "OPlague", "VentuSample", "DAK", "Kaskad", "DIND", "SAM", "Noi"}
    seen = {item["repository"] for item in integrations["integrations"]}
    if required - seen:
        failures.append("Ecosystem integration inventory is incomplete")
    status = "FAIL" if failures else ("PASS WITH WARNINGS" if warnings else "PASS")
    return {
        "schema": "noi.release-receipt.v1",
        "product": "Noi",
        "version": __version__,
        "status": status,
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "checks": {
            "lut_categories": len(LUT_CATEGORIES),
            "lut_files": len(luts),
            "invalid_luts": len(invalid_luts),
            "standard_shaders": len(shaders),
            "focus_shaders": sum(path.is_file() for path in focus),
            "lens_profiles": len(LENS_PROFILES),
            "lens_profile_ids": len(LENS_PROFILE_IDS),
            "valid_mod_packages": len(mods),
            "reaper_modules": len(rpr_files),
            "ecosystem_repositories": len(seen),
            "studio_functions": len(groups),
            "feature_tags": sum(len(group.get("tags", [])) for group in groups),
            "native_cpp20_core_available": native_core_available,
            "ai_backend_available": ai.available,
            "ui_contract_checks_passed": ui_receipt["passed"],
            "ui_contract_checks_total": ui_receipt["total"],
            "ui_contract_status": ui_receipt["status"],
            "color_rules": sum(len(section.get("rules", [])) for section in json.loads((ASSET_ROOT / "color-covenant-2026.v1.json").read_text(encoding="utf-8")).get("sections", [])),
        },
        "failures": failures,
        "warnings": warnings,
    }


def write_release_receipt(destination: Path) -> Path:
    receipt = build_release_receipt()
    path = Path(destination)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(receipt, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return path


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()
