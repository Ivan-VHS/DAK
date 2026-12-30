"""Narrow bridge that asks the installed Reaper reference runtime to validate projects."""
from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any, Mapping

from .model import validate_project


class RprBridgeError(RuntimeError):
    """The authoritative Reaper project contract could not be verified."""


def project_to_reaper_data(project: Mapping[str, Any]) -> list[Any]:
    checked = validate_project(project)
    tracks = []
    for track in checked["tracks"]:
        clips = []
        for clip in track["clips"]:
            effects = [[effect["kind"], effect["value"]] for effect in clip["effects"]]
            clips.append([
                clip["id"], clip["kind"], clip["path"], clip["position"],
                clip["source_in"], clip["source_out"], clip["volume_db"],
                clip["fade_in"], clip["fade_out"], clip["title"], effects,
                clip["has_audio"], clip["has_video"],
            ])
        tracks.append([track["id"], track["kind"], track["name"], clips])
    profile = checked["render"]
    return [
        checked["schema"], checked["name"],
        checked["profile"]["width"], checked["profile"]["height"],
        checked["profile"]["fps"], tracks,
        [profile["container"], profile["video_codec"], profile["audio_codec"], profile["crf"], profile["preset"]],
    ]


def to_reaper_literal(value: Any) -> str:
    if value is None:
        raise RprBridgeError("Null values are not supported in the Reaper project bridge.")
    if value is True:
        return "true"
    if value is False:
        return "false"
    if isinstance(value, str):
        return json.dumps(value, ensure_ascii=False)
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, float):
        if not (value == value and abs(value) != float("inf")):
            raise RprBridgeError("Non-finite numbers are not permitted in project data.")
        return repr(value)
    if isinstance(value, (list, tuple)):
        return "[" + ", ".join(to_reaper_literal(item) for item in value) + "]"
    raise RprBridgeError(f"Unsupported project literal type: {type(value).__name__}")


def _find_repo_root(app_root: Path) -> Path:
    for parent in (app_root, *app_root.parents):
        if (parent / "projects" / "reaper" / "reaper" / "__main__.py").is_file():
            return parent
    raise RprBridgeError("Не найден Reaper runtime в составе DAK (projects/reaper).")


def validate_with_reaper(project: Mapping[str, Any], *, repo_root: str | os.PathLike[str] | None = None, timeout: float = 20.0) -> None:
    checked = validate_project(project)
    app_root = Path(__file__).resolve().parents[1]
    root = Path(repo_root).resolve() if repo_root is not None else _find_repo_root(app_root)
    reaper_root = root / "projects" / "reaper"
    contract = app_root / "core" / "project.rpr"
    if not contract.is_file():
        raise RprBridgeError("Не найден контракт DuckCut на Reaper.")

    with tempfile.TemporaryDirectory(prefix="duckcut-rpr-") as directory:
        wrapper_path = Path(directory) / "validate_project.rpr"
        module_specifier = os.path.relpath(contract, Path(directory)).replace(os.sep, "/")
        literal = to_reaper_literal(project_to_reaper_data(checked))
        wrapper = (
            f'import "{module_specifier}" as core\n'
            f"make project_data := {literal}\n"
            'when core["project_valid"](project_data) { emit "DUCKCUT_RPR_VALID" } '
            'otherwise { emit "DUCKCUT_RPR_INVALID" }\n'
        )
        wrapper_path.write_text(wrapper, encoding="utf-8")
        environment = os.environ.copy()
        existing = environment.get("PYTHONPATH", "")
        environment["PYTHONPATH"] = os.pathsep.join(part for part in (str(reaper_root), existing) if part)
        command = [sys.executable, "-m", "reaper", "--json", str(wrapper_path)]
        try:
            result = subprocess.run(
                command, cwd=root, env=environment, capture_output=True,
                text=True, encoding="utf-8", errors="replace", timeout=timeout, check=False,
            )
        except (OSError, subprocess.TimeoutExpired) as error:
            raise RprBridgeError(f"Не удалось выполнить проверку Reaper: {error}") from error
        if result.returncode != 0:
            detail = (result.stderr or result.stdout or "неизвестная ошибка").strip()[-1600:]
            raise RprBridgeError(f"Reaper отклонил проект:\n{detail}")
        try:
            payload = json.loads(result.stdout)
        except json.JSONDecodeError as error:
            raise RprBridgeError("Reaper вернул нераспознаваемый ответ.") from error
        if payload.get("ok") is not True or "DUCKCUT_RPR_VALID" not in payload.get("output", []):
            raise RprBridgeError("Проект не прошёл проверку контракта Reaper.")


def check_application_sources(*, repo_root: str | os.PathLike[str] | None = None, timeout: float = 20.0) -> None:
    app_root = Path(__file__).resolve().parents[1]
    root = Path(repo_root).resolve() if repo_root is not None else _find_repo_root(app_root)
    reaper_root = root / "projects" / "reaper"
    entry = app_root / "app" / "duckcut.rpr"
    environment = os.environ.copy()
    existing = environment.get("PYTHONPATH", "")
    environment["PYTHONPATH"] = os.pathsep.join(part for part in (str(reaper_root), existing) if part)
    try:
        result = subprocess.run(
            [sys.executable, "-m", "reaper", str(entry)], cwd=root,
            env=environment, capture_output=True, text=True, encoding="utf-8",
            errors="replace", timeout=timeout, check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise RprBridgeError(f"Не удалось проверить исходники DuckCut: {error}") from error
    if result.returncode != 0 or "DUCKCUT_V1:READY" not in result.stdout:
        detail = (result.stderr or result.stdout or "неизвестная ошибка").strip()[-1600:]
        raise RprBridgeError(f"Исходники DuckCut не прошли Reaper runtime:\n{detail}")
