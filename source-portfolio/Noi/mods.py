from __future__ import annotations

import json
import math
import shutil
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .rpr_contract import ALLOWED_MOD_STEPS
from .settings import config_dir

ASSET_MOD_ROOT = Path(__file__).resolve().parent / "assets" / "mods"
USER_MOD_ROOT = config_dir() / "mods"
MAX_ARCHIVE_BYTES = 2 * 1024 * 1024
MAX_MANIFEST_BYTES = 128 * 1024
MAX_STAGES = 12


@dataclass(frozen=True)
class ModDefinition:
    mod_id: str
    name: str
    category: str
    description: str
    version: str
    path: Path
    is_builtin: bool
    pipeline: tuple[dict[str, Any], ...]


def _number(value: Any, field: str, low: float, high: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{field} must be numeric")
    result = float(value)
    if not math.isfinite(result) or result < low or result > high:
        raise ValueError(f"{field} must be between {low} and {high}")
    return result


def validate_manifest(payload: Any, archive_path: Path) -> ModDefinition:
    if not isinstance(payload, dict) or payload.get("schema") != "noi.mod.v1":
        raise ValueError("Unsupported .noi-mod manifest schema")
    mod_id = str(payload.get("id", ""))
    if not mod_id or len(mod_id) > 64 or any(c not in "abcdefghijklmnopqrstuvwxyz0123456789-._" for c in mod_id):
        raise ValueError("Mod id must be a short lowercase identifier")
    name = str(payload.get("name", "")).strip()
    category = str(payload.get("category", "")).strip()
    description = str(payload.get("description", "")).strip()
    version = str(payload.get("version", "1.0.0"))
    if not name or len(name) > 80 or not category or len(category) > 48 or len(description) > 500:
        raise ValueError("Invalid mod name, category or description")
    steps = payload.get("pipeline", [])
    if not isinstance(steps, list) or len(steps) > MAX_STAGES:
        raise ValueError(f"A mod must contain no more than {MAX_STAGES} pipeline stages")
    clean_steps: list[dict[str, Any]] = []
    for step in steps:
        if not isinstance(step, dict) or step.get("type") not in ALLOWED_MOD_STEPS:
            raise ValueError("Mod contains an unsupported processing operation")
        kind = step["type"]
        clean: dict[str, Any] = {"type": kind}
        limits: dict[str, tuple[float, float]] = {
            "contrast": (0.5, 1.8), "brightness": (-0.2, 0.2), "saturation": (0.0, 2.0),
            "amount": (0.0, 1.5), "strength": (0.0, 1.0), "sigma": (0.0, 0.8),
            "angle": (0.1, 1.5), "crh": (-8.0, 8.0), "cbh": (-8.0, 8.0),
            "k1": (-0.08, 0.08), "k2": (-0.03, 0.03),
            "rs": (-0.5, 0.5), "gs": (-0.5, 0.5), "bs": (-0.5, 0.5),
            "noise": (0.0, 8.0),
        }
        allowed = {
            "eq": ("contrast", "brightness", "saturation"),
            "unsharp": ("amount",), "hqdn3d": ("strength",), "deband": (),
            "vignette": ("angle",), "gblur": ("sigma",),
            "chromashift": ("crh", "cbh"), "lenscorrection": ("k1", "k2"),
            "noise": ("noise",), "colorbalance": ("rs", "gs", "bs"),
        }[kind]
        if any(key != "type" and key not in allowed for key in step):
            raise ValueError(f"Unexpected parameter for {kind}")
        for field in allowed:
            if field in step:
                low, high = limits[field]
                clean[field] = _number(step[field], field, low, high)
        clean_steps.append(clean)
    return ModDefinition(mod_id, name, category, description, version, archive_path, False, tuple(clean_steps))


def read_mod(path: Path, is_builtin: bool = False) -> ModDefinition:
    path = Path(path)
    if path.suffix.lower() != ".noi-mod" or not path.is_file():
        raise ValueError("Choose a .noi-mod package")
    if path.stat().st_size > MAX_ARCHIVE_BYTES:
        raise ValueError("Mod package is too large")
    try:
        with zipfile.ZipFile(path, "r") as archive:
            infos = archive.infolist()
            # Data-only protocol: a package contains exactly one root manifest.
            # This also excludes path traversal, symlinks, binaries and archive payload tricks.
            if len(infos) != 1 or infos[0].filename != "manifest.json" or infos[0].is_dir():
                raise ValueError("Mod package must contain only a root manifest.json")
            if infos[0].file_size > MAX_MANIFEST_BYTES or infos[0].compress_size > MAX_MANIFEST_BYTES:
                raise ValueError("Mod manifest exceeds the size limit")
            manifest_info = infos[0]
            if manifest_info is None or manifest_info.file_size > MAX_MANIFEST_BYTES:
                raise ValueError("Mod package has no valid manifest.json")
            payload = json.loads(archive.read(manifest_info).decode("utf-8"))
    except (zipfile.BadZipFile, UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ValueError(f"Invalid .noi-mod package: {exc}") from exc
    definition = validate_manifest(payload, path)
    return ModDefinition(**{**definition.__dict__, "is_builtin": is_builtin})


def list_mods() -> list[ModDefinition]:
    USER_MOD_ROOT.mkdir(parents=True, exist_ok=True)
    candidates: list[ModDefinition] = []
    seen: set[str] = set()
    for root, is_builtin in ((ASSET_MOD_ROOT, True), (USER_MOD_ROOT, False)):
        if not root.exists():
            continue
        for path in sorted(root.glob("*.noi-mod")):
            try:
                definition = read_mod(path, is_builtin=is_builtin)
            except (OSError, ValueError):
                continue
            if definition.mod_id not in seen:
                candidates.append(definition)
                seen.add(definition.mod_id)
    return candidates


def import_mod(source: Path) -> ModDefinition:
    definition = read_mod(Path(source))
    USER_MOD_ROOT.mkdir(parents=True, exist_ok=True)
    destination = USER_MOD_ROOT / f"{definition.mod_id}.noi-mod"
    if destination.exists():
        raise FileExistsError(f"A mod named {definition.mod_id} is already installed")
    shutil.copy2(source, destination)
    return read_mod(destination)


def remove_user_mod(mod_id: str) -> bool:
    target = USER_MOD_ROOT / f"{mod_id}.noi-mod"
    if not target.exists():
        return False
    target.unlink()
    return True


def build_mod_filters(definition: ModDefinition) -> list[str]:
    filters: list[str] = []
    for step in definition.pipeline:
        kind = step["type"]
        if kind == "eq":
            args = {key: step.get(key, default) for key, default in (("contrast", 1.0), ("brightness", 0.0), ("saturation", 1.0))}
            filters.append("lavfi=[eq=" + ":".join(f"{key}={args[key]:.3f}" for key in args) + "]")
        elif kind == "unsharp":
            filters.append(f"lavfi=[unsharp=5:5:{step.get('amount', 0.2):.3f}:5:5:0]")
        elif kind == "hqdn3d":
            strength = step.get("strength", 0.25)
            spatial = 1.0 + 3.0 * strength
            temporal = 1.0 + 2.0 * strength
            filters.append(f"lavfi=[hqdn3d={spatial:.3f}:{spatial * .75:.3f}:{temporal:.3f}:{temporal * .75:.3f}]")
        elif kind == "deband":
            filters.append("lavfi=[deband=1thr=0.02:2thr=0.02:3thr=0.02:4thr=0.02]")
        elif kind == "vignette":
            filters.append(f"lavfi=[vignette=angle={step.get('angle', 0.55):.3f}]")
        elif kind == "gblur":
            filters.append(f"lavfi=[gblur=sigma={step.get('sigma', 0.08):.3f}]")
        elif kind == "chromashift":
            filters.append(f"lavfi=[chromashift=crh={int(round(step.get('crh', 0.0)))}:cbh={int(round(step.get('cbh', 0.0)))}]")
        elif kind == "lenscorrection":
            filters.append(f"lavfi=[lenscorrection=cx=0.5:cy=0.5:k1={step.get('k1', 0.0):.4f}:k2={step.get('k2', 0.0):.4f}]")
        elif kind == "noise":
            filters.append(f"lavfi=[noise=alls={step.get('noise', 1.0):.2f}:allf=t]")
        elif kind == "colorbalance":
            filters.append(f"lavfi=[colorbalance=rs={step.get('rs', 0.0):.3f}:gs={step.get('gs', 0.0):.3f}:bs={step.get('bs', 0.0):.3f}]")
    return filters
