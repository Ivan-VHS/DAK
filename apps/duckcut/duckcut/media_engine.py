"""FFmpeg/ffprobe adapter for DuckCut.

The editor never uses a shell command string. File paths and process arguments
are passed as separate argv items, and all filter parameters are validated
before a renderer is started.
"""
from __future__ import annotations

import json
import math
import os
import shutil
import subprocess
import threading
import time
from pathlib import Path
from typing import Any, Callable, Mapping

from .model import ProjectError, timeline_duration, validate_project

MAX_PROBE_OUTPUT = 256 * 1024
PROBE_TIMEOUT_SECONDS = 20
RENDER_TAIL_LINES = 30


class MediaEngineError(RuntimeError):
    """The external media tool or selected media could not be processed."""


def discover_tools() -> tuple[str | None, str | None]:
    """Find FFmpeg tools without guessing a non-existent bundled binary."""
    return shutil.which("ffmpeg"), shutil.which("ffprobe")


def probe_media(path: str, ffprobe: str | None = None) -> dict[str, Any]:
    source = Path(path).expanduser()
    if not source.is_file():
        raise MediaEngineError(f"Медиафайл не найден: {source}")
    probe_binary = ffprobe or shutil.which("ffprobe")
    if not probe_binary:
        raise MediaEngineError("Не найден ffprobe. Установи FFmpeg и добавь его в PATH.")
    command = [
        probe_binary, "-v", "error", "-show_entries",
        "stream=codec_type,width,height,sample_rate,channels,duration:format=duration,format_name,size",
        "-of", "json", str(source.resolve()),
    ]
    try:
        result = subprocess.run(
            command, capture_output=True, text=True, encoding="utf-8", errors="replace",
            timeout=PROBE_TIMEOUT_SECONDS, check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise MediaEngineError(f"Не удалось проверить медиафайл: {error}") from error
    if result.returncode != 0:
        detail = (result.stderr or "неизвестная ошибка").strip()[-1200:]
        raise MediaEngineError(f"ffprobe не смог прочитать файл: {detail}")
    if len(result.stdout.encode("utf-8", errors="replace")) > MAX_PROBE_OUTPUT:
        raise MediaEngineError("Ответ ffprobe превышает безопасный лимит.")
    try:
        payload = json.loads(result.stdout)
    except json.JSONDecodeError as error:
        raise MediaEngineError("ffprobe вернул некорректный JSON.") from error
    streams = payload.get("streams")
    format_info = payload.get("format")
    if not isinstance(streams, list) or not isinstance(format_info, dict):
        raise MediaEngineError("В ответе ffprobe отсутствует описание потоков.")
    video = next((item for item in streams if isinstance(item, dict) and item.get("codec_type") == "video"), None)
    audio = next((item for item in streams if isinstance(item, dict) and item.get("codec_type") == "audio"), None)
    duration_value = format_info.get("duration")
    if duration_value is None:
        duration_value = next((item.get("duration") for item in streams if isinstance(item, dict) and item.get("duration") is not None), None)
    try:
        duration = float(duration_value)
    except (TypeError, ValueError):
        duration = 0.0
    is_still_image = source.suffix.lower() in {".png", ".jpg", ".jpeg", ".webp", ".bmp"}
    if is_still_image and (not math.isfinite(duration) or duration <= 0):
        duration = 5.0
    if not math.isfinite(duration) or duration <= 0:
        raise MediaEngineError("У медиафайла неизвестная или нулевая длительность.")
    return {
        "path": str(source.resolve()),
        "duration": duration,
        "has_video": video is not None or is_still_image,
        "has_audio": audio is not None,
        "width": int(video.get("width", 0)) if video else 0,
        "height": int(video.get("height", 0)) if video else 0,
        "sample_rate": int(audio.get("sample_rate", 0)) if audio and str(audio.get("sample_rate", "0")).isdigit() else 0,
        "channels": int(audio.get("channels", 0)) if audio else 0,
        "format_name": str(format_info.get("format_name", "unknown")),
        "size": int(format_info.get("size", source.stat().st_size)) if str(format_info.get("size", source.stat().st_size)).isdigit() else source.stat().st_size,
    }


def escape_drawtext(value: str) -> str:
    """Escape a title for FFmpeg's drawtext parser, not for a shell."""
    escaped = value.replace("\\", "\\\\")
    escaped = escaped.replace("'", "\\'")
    escaped = escaped.replace(":", "\\:")
    escaped = escaped.replace(",", "\\,")
    escaped = escaped.replace("[", "\\[").replace("]", "\\]")
    escaped = escaped.replace(";", "\\;")
    escaped = escaped.replace("\r", "").replace("\n", "\\n")
    return escaped


def _fmt(number: float) -> str:
    return f"{number:.6f}".rstrip("0").rstrip(".") or "0"


def _effect_filters(clip: Mapping[str, Any]) -> list[str]:
    brightness: float | None = None
    contrast: float | None = None
    saturation: float | None = None
    filters: list[str] = []
    for effect in clip["effects"]:
        kind = effect["kind"]
        value = float(effect["value"])
        if kind == "brightness":
            brightness = value if brightness is None else max(-1.0, min(1.0, brightness + value))
        elif kind == "contrast":
            contrast = value if contrast is None else max(0.0, min(2.0, contrast * value))
        elif kind == "saturation":
            saturation = value if saturation is None else max(0.0, min(3.0, saturation * value))
        elif kind == "blur" and value > 0:
            filters.append(f"boxblur={_fmt(value)}")
        elif kind == "sharpen" and value > 0:
            filters.append(f"unsharp=5:5:{_fmt(value)}:5:5:0")
        elif kind == "grayscale" and value > 0:
            filters.append(f"hue=s={_fmt(1.0 - value)}")
        elif kind == "vignette" and value > 0:
            angle = _fmt(PI_OVER_FOUR * value)
            filters.append(f"vignette=angle={angle}")
    if brightness is not None or contrast is not None or saturation is not None:
        values = []
        if brightness is not None:
            values.append(f"brightness={_fmt(brightness)}")
        if contrast is not None:
            values.append(f"contrast={_fmt(contrast)}")
        if saturation is not None:
            values.append(f"saturation={_fmt(saturation)}")
        filters.append("eq=" + ":".join(values))
    return filters


PI_OVER_FOUR = math.pi / 4.0


def build_ffmpeg_command(
    project: Mapping[str, Any],
    ffmpeg: str,
    output_path: str,
    media_info: Mapping[str, Mapping[str, Any]],
) -> list[str]:
    """Build a complete multi-track FFmpeg render argv without invoking a shell."""
    checked = validate_project(project)
    duration = timeline_duration(checked)
    if duration <= 0:
        raise MediaEngineError("На таймлайне пока нет клипов.")
    if not isinstance(media_info, Mapping):
        raise MediaEngineError("Не переданы метаданные исходных файлов.")
    output = Path(output_path).expanduser()
    if not output.name or output.suffix.lower() != "." + checked["render"]["container"]:
        raise MediaEngineError("Расширение выходного файла не совпадает с выбранным контейнером.")
    output.parent.mkdir(parents=True, exist_ok=True)

    width = checked["profile"]["width"]
    height = checked["profile"]["height"]
    fps = checked["profile"]["fps"]
    args = [ffmpeg, "-hide_banner", "-y", "-progress", "pipe:1", "-nostats"]
    args += ["-f", "lavfi", "-i", f"color=c=black:s={width}x{height}:r={fps}:d={_fmt(duration)}"]
    args += ["-f", "lavfi", "-i", "anullsrc=channel_layout=stereo:sample_rate=48000"]
    next_input = 2
    graph: list[str] = ["[0:v]format=yuv420p[base0]", f"[1:a]atrim=duration={_fmt(duration)},asetpts=PTS-STARTPTS[abase]"]
    current_video = "base0"
    audio_labels = ["abase"]

    video_clips: list[tuple[int, dict[str, Any]]] = []
    audio_clips: list[tuple[int, dict[str, Any]]] = []
    for track_index, track in enumerate(checked["tracks"]):
        for clip in track["clips"]:
            if not Path(clip["path"]).is_file():
                raise MediaEngineError(f"Исходный файл не найден: {clip['path']}")
            info = media_info.get(clip["id"])
            if not isinstance(info, Mapping):
                raise MediaEngineError(f"Не проверен медиафайл клипа {clip['id']}.")
            source_duration = clip["source_out"] - clip["source_in"]
            if clip["kind"] == "image":
                args += ["-loop", "1", "-framerate", str(fps), "-t", _fmt(source_duration), "-i", clip["path"]]
            else:
                args += ["-ss", _fmt(clip["source_in"]), "-t", _fmt(source_duration), "-i", clip["path"]]
            input_index = next_input
            next_input += 1
            if track["kind"] == "video":
                if info.get("has_video") is not True:
                    raise MediaEngineError(f"У видео-клипа {clip['id']} отсутствует видеопоток.")
                video_clips.append((track_index, {**clip, "_input": input_index}))
                if info.get("has_audio") is True:
                    audio_clips.append((track_index, {**clip, "_input": input_index}))
            else:
                if info.get("has_audio") is not True:
                    raise MediaEngineError(f"У аудиоклипа {clip['id']} отсутствует аудиопоток.")
                audio_clips.append((track_index, {**clip, "_input": input_index}))

    video_clips.sort(key=lambda item: (item[0], item[1]["position"], item[1]["id"]))
    for index, (_track_index, clip) in enumerate(video_clips, start=1):
        label = f"clipv{index}"
        clip_duration = clip["source_out"] - clip["source_in"]
        filters = [
            f"trim=duration={_fmt(clip_duration)}",
            "setpts=PTS-STARTPTS",
            f"scale={width}:{height}:force_original_aspect_ratio=decrease",
            f"pad={width}:{height}:(ow-iw)/2:(oh-ih)/2:color=black",
            "setsar=1", f"fps={fps}", "format=yuv420p",
        ]
        filters.extend(_effect_filters(clip))
        if clip["fade_in"] > 0:
            filters.append(f"fade=t=in:st=0:d={_fmt(clip['fade_in'])}")
        if clip["fade_out"] > 0:
            fade_start = max(0.0, clip_duration - clip["fade_out"])
            filters.append(f"fade=t=out:st={_fmt(fade_start)}:d={_fmt(clip['fade_out'])}")
        if clip["title"]:
            title = escape_drawtext(clip["title"])
            filters.append(
                "drawtext=text='" + title + "':expansion=none:fontcolor=white:fontsize=h/18:"
                "x=(w-text_w)/2:y=h*0.80:box=1:boxcolor=black@0.55:boxborderw=14"
            )
        filters.append(f"setpts=PTS-STARTPTS+{_fmt(clip['position'])}/TB")
        graph.append(f"[{clip['_input']}:v:0]{','.join(filters)}[{label}]")
        end = clip["position"] + clip_duration
        graph.append(
            f"[{current_video}][{label}]overlay=eof_action=pass:repeatlast=0:"
            f"shortest=0:enable='between(t\\,{_fmt(clip['position'])}\\,{_fmt(end)})'[base{index}]"
        )
        current_video = f"base{index}"

    audio_clips.sort(key=lambda item: (item[0], item[1]["position"], item[1]["id"]))
    for index, (_track_index, clip) in enumerate(audio_clips, start=1):
        label = f"clipa{index}"
        clip_duration = clip["source_out"] - clip["source_in"]
        linear_gain = math.pow(10.0, clip["volume_db"] / 20.0)
        filters = [
            "aresample=48000", "asetpts=PTS-STARTPTS",
            f"atrim=duration={_fmt(clip_duration)}",
            f"volume={_fmt(linear_gain)}",
        ]
        if clip["fade_in"] > 0:
            filters.append(f"afade=t=in:st=0:d={_fmt(clip['fade_in'])}")
        if clip["fade_out"] > 0:
            fade_start = max(0.0, clip_duration - clip["fade_out"])
            filters.append(f"afade=t=out:st={_fmt(fade_start)}:d={_fmt(clip['fade_out'])}")
        delay_ms = round(clip["position"] * 1000)
        filters.append(f"adelay=delays={delay_ms}|{delay_ms}:all=1")
        graph.append(f"[{clip['_input']}:a:0]{','.join(filters)}[{label}]")
        audio_labels.append(label)

    graph.append(
        "".join(f"[{label}]" for label in audio_labels)
        + f"amix=inputs={len(audio_labels)}:duration=longest:dropout_transition=0:normalize=0,"
          "alimiter=limit=0.95[aout]"
    )
    graph.append(f"[{current_video}]null[vout]")

    profile = checked["render"]
    video_codec = {"h264": "libx264", "h265": "libx265", "av1": "libaom-av1"}[profile["video_codec"]]
    audio_codec = {"aac": "aac", "opus": "libopus", "pcm_s16le": "pcm_s16le"}[profile["audio_codec"]]
    args += ["-filter_complex", ";".join(graph), "-map", "[vout]", "-map", "[aout]", "-t", _fmt(duration)]
    args += ["-c:v", video_codec, "-pix_fmt", "yuv420p", "-crf", str(profile["crf"])]
    if profile["video_codec"] == "av1":
        args += ["-cpu-used", "6"]
    else:
        args += ["-preset", profile["preset"]]
    args += ["-c:a", audio_codec]
    if profile["audio_codec"] == "aac":
        args += ["-b:a", "192k"]
    if profile["container"] in {"mp4", "mov"}:
        args += ["-movflags", "+faststart"]
    args.append(str(output.resolve()))
    return args


def _remove_partial_output(path: Path) -> None:
    try:
        if path.is_file():
            path.unlink()
    except OSError:
        pass


def render_project(
    project: Mapping[str, Any],
    output_path: str,
    *,
    ffmpeg: str | None = None,
    ffprobe: str | None = None,
    progress: Callable[[float, str], None] | None = None,
    cancel: threading.Event | None = None,
) -> Path:
    checked = validate_project(project)
    ffmpeg_binary = ffmpeg or shutil.which("ffmpeg")
    if not ffmpeg_binary:
        raise MediaEngineError("Не найден FFmpeg. Установи его и добавь в PATH.")
    infos: dict[str, Mapping[str, Any]] = {}
    for track in checked["tracks"]:
        for clip in track["clips"]:
            info = probe_media(clip["path"], ffprobe)
            infos[clip["id"]] = info
            if clip["source_out"] > info["duration"] + 0.05:
                raise MediaEngineError(f"Клип {clip['id']} выходит за длительность исходного файла.")
            if progress:
                progress(0.0, f"Проверен файл: {Path(clip['path']).name}")
    command = build_ffmpeg_command(checked, ffmpeg_binary, output_path, infos)
    total_duration = timeline_duration(checked)
    output = Path(output_path).expanduser().resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    try:
        process = subprocess.Popen(
            command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, encoding="utf-8", errors="replace", bufsize=1,
            creationflags=getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0),
            start_new_session=(os.name != "nt"),
        )
    except OSError as error:
        raise MediaEngineError(f"Не удалось запустить FFmpeg: {error}") from error

    tail: list[str] = []
    last_update = 0.0
    try:
        assert process.stdout is not None
        with process.stdout:
            for line in process.stdout:
                if cancel is not None and cancel.is_set():
                    process.terminate()
                    try:
                        process.wait(timeout=4)
                    except subprocess.TimeoutExpired:
                        process.kill()
                        process.wait(timeout=4)
                    raise MediaEngineError("Экспорт отменён пользователем.")
                text = line.strip()
                if text:
                    tail.append(text)
                    if len(tail) > RENDER_TAIL_LINES:
                        tail.pop(0)
                if text.startswith("out_time_ms=") and progress:
                    try:
                        elapsed = int(text.split("=", 1)[1]) / 1_000_000
                        ratio = min(0.99, max(0.0, elapsed / total_duration))
                        now = time.monotonic()
                        if now - last_update > 0.2:
                            progress(ratio, "Рендеринг видео…")
                            last_update = now
                    except ValueError:
                        pass
        return_code = process.wait()
    except MediaEngineError:
        _remove_partial_output(output)
        raise
    except OSError as error:
        process.kill()
        process.wait()
        _remove_partial_output(output)
        raise MediaEngineError(f"Ошибка чтения вывода FFmpeg: {error}") from error
    if return_code != 0:
        _remove_partial_output(output)
        raise MediaEngineError("FFmpeg завершился с ошибкой:\n" + "\n".join(tail[-12:]))
    if not output.is_file() or output.stat().st_size <= 0:
        _remove_partial_output(output)
        raise MediaEngineError("FFmpeg завершился без ошибки, но выходной файл не создан.")
    if progress:
        progress(1.0, f"Экспорт завершён: {output.name}")
    return output
