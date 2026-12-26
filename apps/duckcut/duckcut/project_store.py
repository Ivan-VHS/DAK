"""Safe DuckCut .rpr project reader/writer.

A project file is a data-only Reaper source file containing exactly one JSON
string declaration. The host never executes a project supplied by the user.
"""
from __future__ import annotations

import json
import os
import re
import tempfile
from pathlib import Path
from typing import Any, Mapping

from .model import ProjectError, validate_project

MAX_PROJECT_BYTES = 16 * 1024 * 1024
_DECLARATION = re.compile(r'^make DUCKCUT_PROJECT_JSON := ("(?:\\.|[^"\\])*")$', re.MULTILINE)


def encode_project_source(project: Mapping[str, Any]) -> str:
    checked = validate_project(project)
    payload = json.dumps(checked, ensure_ascii=False, separators=(",", ":"), allow_nan=False)
    encoded = json.dumps(payload, ensure_ascii=False)
    source = "# DuckCut project v1 — data only; do not add executable statements.\n"
    source += f"make DUCKCUT_PROJECT_JSON := {encoded}\n"
    if len(source.encode("utf-8")) > MAX_PROJECT_BYTES:
        raise ProjectError("Проект превышает лимит 16 МиБ.")
    return source


def save_project(path: str | os.PathLike[str], project: Mapping[str, Any]) -> None:
    destination = Path(path).expanduser()
    if destination.suffix.lower() != ".rpr":
        raise ProjectError("Проект DuckCut должен иметь расширение .rpr.")
    destination.parent.mkdir(parents=True, exist_ok=True)
    source = encode_project_source(project)
    data = source.encode("utf-8")
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile("wb", dir=destination.parent, prefix=".duckcut-", suffix=".tmp", delete=False) as temporary:
            temporary_name = temporary.name
            temporary.write(data)
            temporary.flush()
            os.fsync(temporary.fileno())
        os.replace(temporary_name, destination)
    except OSError as error:
        if temporary_name:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
        raise ProjectError(f"Не удалось безопасно сохранить проект: {error}") from error


def load_project(path: str | os.PathLike[str]) -> dict[str, Any]:
    source_path = Path(path).expanduser()
    try:
        size = source_path.stat().st_size
        if size > MAX_PROJECT_BYTES:
            raise ProjectError("Проект превышает лимит 16 МиБ.")
        source = source_path.read_text(encoding="utf-8")
    except ProjectError:
        raise
    except (OSError, UnicodeError) as error:
        raise ProjectError(f"Не удалось прочитать проект: {error}") from error

    meaningful = [line for line in source.splitlines() if line.strip() and not line.lstrip().startswith("#")]
    if len(meaningful) != 1:
        raise ProjectError("Файл проекта должен содержать ровно одну декларацию данных DuckCut.")
    match = _DECLARATION.fullmatch(meaningful[0].strip())
    if not match:
        raise ProjectError("Файл не является безопасным data-only проектом DuckCut.")
    try:
        payload_text = json.loads(match.group(1))
        if not isinstance(payload_text, str):
            raise ValueError("project payload is not a string")
        payload = json.loads(payload_text)
    except (json.JSONDecodeError, ValueError, TypeError) as error:
        raise ProjectError("Данные проекта повреждены или имеют неверный формат.") from error
    return validate_project(payload)
