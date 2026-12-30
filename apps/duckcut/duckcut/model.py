"""Bounded project and timeline model shared by the DuckCut host adapter."""
from __future__ import annotations

from copy import deepcopy
from math import isfinite
from typing import Any, Mapping

PROJECT_SCHEMA = "duckcut.project.v1"
PROJECT_VERSION = 1
MAX_TRACKS = 8
MAX_CLIPS_PER_TRACK = 256
MAX_TIMELINE_SECONDS = 24 * 60 * 60
MAX_TITLE_CHARS = 500
ALLOWED_FPS = {24, 25, 30, 48, 50, 60}
ALLOWED_CONTAINERS = {"mp4", "mkv", "mov"}
ALLOWED_VIDEO_CODECS = {"h264", "h265", "av1"}
ALLOWED_AUDIO_CODECS = {"aac", "opus", "pcm_s16le"}
ALLOWED_PRESETS = {"ultrafast", "superfast", "veryfast", "faster", "fast", "medium", "slow"}
ALLOWED_EFFECTS = {"brightness", "contrast", "saturation", "blur", "sharpen", "grayscale", "vignette"}

DEFAULT_PROJECT: dict[str, Any] = {
    "schema": PROJECT_SCHEMA,
    "version": PROJECT_VERSION,
    "name": "Без названия",
    "profile": {"width": 1920, "height": 1080, "fps": 30},
    "tracks": [
        {"id": "video-1", "kind": "video", "name": "Видео 1", "clips": []},
        {"id": "video-2", "kind": "video", "name": "Видео 2", "clips": []},
        {"id": "audio-1", "kind": "audio", "name": "Звук 1", "clips": []},
        {"id": "audio-2", "kind": "audio", "name": "Звук 2", "clips": []},
    ],
    "render": {"container": "mp4", "video_codec": "h264", "audio_codec": "aac", "crf": 20, "preset": "medium"},
}


class ProjectError(ValueError):
    """The project or timeline violates a documented DuckCut invariant."""


def _number(value: Any, label: str, minimum: float, maximum: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ProjectError(f"{label} должен быть числом.")
    number = float(value)
    if not isfinite(number) or number < minimum or number > maximum:
        raise ProjectError(f"{label} должен быть в диапазоне {minimum}–{maximum}.")
    return number


def _integer(value: Any, label: str, minimum: int, maximum: int) -> int:
    number = _number(value, label, minimum, maximum)
    if not number.is_integer():
        raise ProjectError(f"{label} должен быть целым числом.")
    return int(number)


def _text(value: Any, label: str, maximum: int, *, allow_empty: bool = False) -> str:
    if not isinstance(value, str):
        raise ProjectError(f"{label} должен быть текстом.")
    result = value.strip()
    if len(result) > maximum or (not allow_empty and not result):
        qualifier = "не должен превышать" if allow_empty else "должен содержать 1–"
        raise ProjectError(f"{label} {qualifier} {maximum} символов.")
    if any(ord(char) < 32 and char not in "\n\t" for char in result):
        raise ProjectError(f"{label} содержит управляющие символы.")
    return result


def _clip_duration(clip: Mapping[str, Any]) -> float:
    return float(clip["source_out"]) - float(clip["source_in"])


def validate_project(value: Mapping[str, Any]) -> dict[str, Any]:
    """Return a detached, normalized project or raise ProjectError."""
    if not isinstance(value, Mapping) or value.get("schema") != PROJECT_SCHEMA:
        raise ProjectError("Неизвестный формат проекта DuckCut.")
    if value.get("version") != PROJECT_VERSION:
        raise ProjectError("Эта версия проекта DuckCut не поддерживается.")

    name = _text(value.get("name"), "Название проекта", 80)
    profile = value.get("profile")
    if not isinstance(profile, Mapping):
        raise ProjectError("В проекте отсутствует профиль видео.")
    width = _integer(profile.get("width"), "Ширина кадра", 320, 7680)
    height = _integer(profile.get("height"), "Высота кадра", 240, 4320)
    if width % 2 or height % 2:
        raise ProjectError("Ширина и высота должны быть чётными.")
    if width * height > 33_177_600:
        raise ProjectError("Слишком большое разрешение кадра.")
    fps = _integer(profile.get("fps"), "Частота кадров", 24, 60)
    if fps not in ALLOWED_FPS:
        raise ProjectError("Поддерживаются 24, 25, 30, 48, 50 или 60 кадров/с.")

    raw_tracks = value.get("tracks")
    if not isinstance(raw_tracks, list) or not 1 <= len(raw_tracks) <= MAX_TRACKS:
        raise ProjectError(f"Количество дорожек должно быть от 1 до {MAX_TRACKS}.")

    tracks: list[dict[str, Any]] = []
    track_ids: set[str] = set()
    clip_ids: set[str] = set()
    for track_index, raw_track in enumerate(raw_tracks):
        if not isinstance(raw_track, Mapping):
            raise ProjectError(f"Дорожка {track_index + 1} имеет неверный формат.")
        track_id = _text(raw_track.get("id"), "ID дорожки", 64)
        if track_id in track_ids:
            raise ProjectError("ID дорожек должны быть уникальными.")
        track_ids.add(track_id)
        kind = raw_track.get("kind")
        if kind not in {"video", "audio"}:
            raise ProjectError("Тип дорожки должен быть video или audio.")
        track_name = _text(raw_track.get("name"), "Название дорожки", 64)
        raw_clips = raw_track.get("clips")
        if not isinstance(raw_clips, list) or len(raw_clips) > MAX_CLIPS_PER_TRACK:
            raise ProjectError(f"На одной дорожке допускается не более {MAX_CLIPS_PER_TRACK} клипов.")

        clips: list[dict[str, Any]] = []
        for clip_index, raw_clip in enumerate(raw_clips):
            if not isinstance(raw_clip, Mapping):
                raise ProjectError("Клип имеет неверный формат.")
            clip_id = _text(raw_clip.get("id"), "ID клипа", 64)
            if clip_id in clip_ids:
                raise ProjectError("ID клипов должны быть уникальными во всём проекте.")
            clip_ids.add(clip_id)
            clip_kind = raw_clip.get("kind")
            allowed_kinds = {"video", "image"} if kind == "video" else {"audio"}
            if clip_kind not in allowed_kinds:
                raise ProjectError(f"Тип клипа не подходит для дорожки {track_name}.")
            path = _text(raw_clip.get("path"), "Путь к медиафайлу", 4096)
            position = _number(raw_clip.get("position"), "Позиция клипа", 0, MAX_TIMELINE_SECONDS)
            source_in = _number(raw_clip.get("source_in"), "Начало исходного фрагмента", 0, MAX_TIMELINE_SECONDS)
            source_out = _number(raw_clip.get("source_out"), "Конец исходного фрагмента", 0, MAX_TIMELINE_SECONDS)
            duration = source_out - source_in
            if duration <= 0 or position + duration > MAX_TIMELINE_SECONDS:
                raise ProjectError("У клипа должна быть положительная длительность, а таймлайн не может превышать 24 часа.")
            volume_db = _number(raw_clip.get("volume_db", 0), "Громкость", -60, 12)
            fade_in = _number(raw_clip.get("fade_in", 0), "Плавное появление", 0, duration)
            fade_out = _number(raw_clip.get("fade_out", 0), "Плавное затухание", 0, duration)
            if fade_in + fade_out > duration + 1e-9:
                raise ProjectError("Сумма плавного появления и затухания не может превышать длительность клипа.")
            title = _text(raw_clip.get("title", ""), "Титр", MAX_TITLE_CHARS, allow_empty=True)
            effects_value = raw_clip.get("effects", [])
            if not isinstance(effects_value, list) or len(effects_value) > 8:
                raise ProjectError("У клипа может быть не более 8 эффектов.")
            effects: list[dict[str, Any]] = []
            for effect in effects_value:
                if not isinstance(effect, Mapping) or effect.get("kind") not in ALLOWED_EFFECTS:
                    raise ProjectError("Неизвестный видеоэффект.")
                effect_kind = str(effect["kind"])
                minimum, maximum = {
                    "brightness": (-1.0, 1.0), "contrast": (0.0, 2.0),
                    "saturation": (0.0, 3.0), "blur": (0.0, 20.0),
                    "sharpen": (0.0, 5.0), "grayscale": (0.0, 1.0),
                    "vignette": (0.0, 1.0),
                }[effect_kind]
                effects.append({"kind": effect_kind, "value": _number(effect.get("value", 0), f"Параметр эффекта {effect_kind}", minimum, maximum)})
            has_audio = raw_clip.get("has_audio", clip_kind == "audio")
            has_video = raw_clip.get("has_video", clip_kind in {"video", "image"})
            if not isinstance(has_audio, bool) or not isinstance(has_video, bool):
                raise ProjectError("Флаги аудио- и видеопотоков должны быть логическими.")
            if clip_kind in {"video", "image"} and not has_video:
                raise ProjectError("Видео- или графический клип должен содержать видеопоток.")
            if clip_kind == "audio" and not has_audio:
                raise ProjectError("Аудиоклип должен содержать аудиопоток.")
            clips.append({
                "id": clip_id, "kind": clip_kind, "path": path,
                "position": position, "source_in": source_in, "source_out": source_out,
                "volume_db": volume_db, "fade_in": fade_in, "fade_out": fade_out,
                "title": title, "effects": effects,
                "has_audio": has_audio, "has_video": has_video,
            })

        clips.sort(key=lambda clip: (clip["position"], clip["id"]))
        tracks.append({"id": track_id, "kind": kind, "name": track_name, "clips": clips})

    render = value.get("render")
    if not isinstance(render, Mapping):
        raise ProjectError("В проекте отсутствуют настройки экспорта.")
    container = render.get("container", "mp4")
    video_codec = render.get("video_codec", "h264")
    audio_codec = render.get("audio_codec", "aac")
    preset = render.get("preset", "medium")
    crf = _integer(render.get("crf", 20), "Качество CRF", 0, 51)
    if container not in ALLOWED_CONTAINERS:
        raise ProjectError("Контейнер должен быть MP4, MKV или MOV.")
    if video_codec not in ALLOWED_VIDEO_CODECS or audio_codec not in ALLOWED_AUDIO_CODECS:
        raise ProjectError("Выбран неподдерживаемый кодек.")
    if preset not in ALLOWED_PRESETS:
        raise ProjectError("Неизвестный профиль скорости экспорта.")
    if container in {"mp4", "mov"} and audio_codec == "opus":
        raise ProjectError("Opus можно использовать с контейнером MKV.")

    return {
        "schema": PROJECT_SCHEMA, "version": PROJECT_VERSION, "name": name,
        "profile": {"width": width, "height": height, "fps": fps},
        "tracks": tracks,
        "render": {"container": container, "video_codec": video_codec, "audio_codec": audio_codec, "crf": crf, "preset": preset},
    }


def new_project(name: str = "Без названия") -> dict[str, Any]:
    project = deepcopy(DEFAULT_PROJECT)
    project["name"] = name
    return validate_project(project)


def add_track(project: Mapping[str, Any], kind: str, name: str | None = None) -> dict[str, Any]:
    """Append a bounded video/audio track with a stable, Reaper-compatible ID."""
    checked = validate_project(project)
    if kind not in {"video", "audio"}:
        raise ProjectError("Можно добавить только видео- или аудиодорожку.")
    if len(checked["tracks"]) >= MAX_TRACKS:
        raise ProjectError(f"В одном проекте допускается не более {MAX_TRACKS} дорожек.")
    used_ids = {track["id"] for track in checked["tracks"]}
    serial = 1
    while f"{kind}-{serial}" in used_ids:
        serial += 1
    track_name = name.strip() if isinstance(name, str) else ""
    if not track_name:
        track_name = ("Видео " if kind == "video" else "Звук ") + str(serial)
    result = deepcopy(checked)
    result["tracks"].append({"id": f"{kind}-{serial}", "kind": kind, "name": _text(track_name, "Название дорожки", 64), "clips": []})
    return validate_project(result)


def timeline_duration(project: Mapping[str, Any]) -> float:
    checked = validate_project(project)
    return max((clip["position"] + _clip_duration(clip) for track in checked["tracks"] for clip in track["clips"]), default=0.0)


def split_clip(project: Mapping[str, Any], track_id: str, clip_id: str, timeline_time: float) -> dict[str, Any]:
    checked = validate_project(project)
    at = _number(timeline_time, "Точка разреза", 0, MAX_TIMELINE_SECONDS)
    result = deepcopy(checked)
    for track in result["tracks"]:
        if track["id"] != track_id:
            continue
        for index, clip in enumerate(track["clips"]):
            if clip["id"] != clip_id:
                continue
            relative = at - clip["position"]
            duration = _clip_duration(clip)
            if relative <= 0 or relative >= duration:
                raise ProjectError("Точка разреза должна находиться внутри выбранного клипа.")
            split_source = clip["source_in"] + relative
            first = deepcopy(clip)
            second = deepcopy(clip)
            first["source_out"] = split_source
            first["fade_out"] = min(first["fade_out"], relative)
            second["id"] = f"{clip_id}-part-2"
            used_ids = {item["id"] for other in result["tracks"] for item in other["clips"]}
            if second["id"] in used_ids:
                raise ProjectError("ID второй части клипа уже существует в Reaper-проекте.")
            second["position"] = at
            second["source_in"] = split_source
            second["fade_in"] = min(second["fade_in"], duration - relative)
            track["clips"][index:index + 1] = [first, second]
            return validate_project(result)
    raise ProjectError("Выбранный клип не найден.")


def remove_clip(project: Mapping[str, Any], track_id: str, clip_id: str) -> dict[str, Any]:
    result = deepcopy(validate_project(project))
    for track in result["tracks"]:
        if track["id"] == track_id:
            original = len(track["clips"])
            track["clips"] = [clip for clip in track["clips"] if clip["id"] != clip_id]
            if len(track["clips"]) == original:
                raise ProjectError("Выбранный клип не найден.")
            return validate_project(result)
    raise ProjectError("Дорожка не найдена.")


def move_clip(project: Mapping[str, Any], track_id: str, clip_id: str, new_position: float) -> dict[str, Any]:
    result = deepcopy(validate_project(project))
    position = _number(new_position, "Новая позиция", 0, MAX_TIMELINE_SECONDS)
    for track in result["tracks"]:
        if track["id"] == track_id:
            for clip in track["clips"]:
                if clip["id"] == clip_id:
                    clip["position"] = position
                    return validate_project(result)
            raise ProjectError("Выбранный клип не найден.")
    raise ProjectError("Дорожка не найдена.")
