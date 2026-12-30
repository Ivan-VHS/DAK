from __future__ import annotations

"""Unified, offline-first feature fabric for the Noi studio.

The four public builders are deliberately pure (apart from read-only FFmpeg
capability discovery). They turn one set of preferences and source metadata
into a consistent, inspectable plan for the four owning project domains.
"""

import math
import re
import shutil
import subprocess
from functools import lru_cache
from fractions import Fraction
from typing import Any, Iterable, Mapping, Sequence

from . import __version__
from .color_pipeline import color_properties
from .filters import PictureSettings, build_video_filters, make_focus_filter
from .hardware import collect_hardware_report
from .lookdev import (
    make_deinterlace_filter,
    make_lens_filters,
    make_lut_filter,
    lut_path,
    upscale_properties,
)
from .media_probe import MediaInfo, recommend_scaler


MAX_KEYFRAME = 10_000_000
MAX_SCOPE_SAMPLES = 2_000_000
_SCOPE_FILTERS = frozenset({"waveform", "vectorscope", "histogram"})


def _fps_value(value: Any) -> float | None:
    if value in (None, "", "—", "N/A"):
        return None
    try:
        if isinstance(value, str) and "/" in value:
            result = float(Fraction(value))
        else:
            result = float(value)
    except (ValueError, ZeroDivisionError, TypeError, OverflowError):
        return None
    return result if math.isfinite(result) and 0 < result <= 1000 else None


def format_timecode(seconds: float, fps: float | str, *, drop_frame: bool = False) -> str:
    """Return HH:MM:SS:FF SMPTE-style timecode (semicolon for drop-frame).

    Drop-frame is enabled only for the standard 30000/1001 and 60000/1001
    families. It skips labels, never media frames.
    """
    rate = _fps_value(fps)
    if rate is None:
        raise ValueError("fps must be a positive finite frame rate")
    value = float(seconds)
    if not math.isfinite(value) or value < 0:
        raise ValueError("seconds must be a non-negative finite value")
    nominal = int(round(rate))
    frame_position = value * rate
    if not math.isfinite(frame_position) or frame_position > 9_223_372_036_854_775_807:
        raise ValueError("timecode exceeds the supported frame range")
    frame_number = int(math.floor(frame_position + 0.5))
    separator = ":"
    if drop_frame and abs(rate - 30000 / 1001) < 0.01:
        drop_count = 2
        frames_per_10m = 17982
        separator = ";"
    elif drop_frame and abs(rate - 60000 / 1001) < 0.01:
        drop_count = 4
        frames_per_10m = 35964
        separator = ";"
    else:
        drop_count = 0
        frames_per_10m = 0
    if drop_count:
        blocks, remainder = divmod(frame_number, frames_per_10m)
        dropped = blocks * drop_count * 9
        minute_labels = remainder // (nominal * 60)
        dropped += drop_count * min(9, minute_labels)
        frame_number += dropped
    hours, remainder = divmod(frame_number, nominal * 3600)
    minutes, remainder = divmod(remainder, nominal * 60)
    secs, frames = divmod(remainder, nominal)
    return f"{hours:02d}:{minutes:02d}:{secs:02d}{separator}{frames:02d}"


def _interpolate(a: Any, b: Any, amount: float) -> Any:
    if isinstance(a, (int, float)) and isinstance(b, (int, float)):
        return float(a) + (float(b) - float(a)) * amount
    if isinstance(a, (list, tuple)) and isinstance(b, (list, tuple)) and len(a) == len(b):
        return type(a)(_interpolate(x, y, amount) for x, y in zip(a, b))
    raise ValueError("keyframe values must be numbers or matching numeric vectors")


def _valid_keyframe_value(value: Any) -> bool:
    if isinstance(value, (int, float)):
        return math.isfinite(float(value))
    if isinstance(value, (list, tuple)) and value:
        return all(_valid_keyframe_value(item) and isinstance(item, (int, float)) for item in value)
    return False


def snap_frame_to_cadence(frame: int, cadence: int = 1) -> int:
    """Return the first display frame in a 1/2/3-frame animation cadence block."""
    value = int(frame)
    step = int(cadence)
    if value < 0 or value > MAX_KEYFRAME or step not in {1, 2, 3}:
        raise ValueError("frame must be bounded and cadence must be 1, 2 or 3")
    return value - (value % step)


def onion_skin_window(frame: int, *, before: int = 1, after: int = 1, frame_count: int | None = None) -> tuple[int, ...]:
    """Return neighboring frame indices for an onion-skin preview adapter."""
    current = int(frame)
    back = max(0, min(8, int(before)))
    forward = max(0, min(8, int(after)))
    if current < 0 or current > MAX_KEYFRAME:
        raise ValueError("frame is outside the supported range")
    if frame_count is not None and frame_count < 0:
        raise ValueError("frame_count cannot be negative")
    upper = min(MAX_KEYFRAME, frame_count - 1) if frame_count is not None and frame_count > 0 else MAX_KEYFRAME
    return tuple(index for index in range(max(0, current - back), min(upper, current + forward) + 1) if index != current)


def evaluate_keyframes(keyframes: Iterable[Mapping[str, Any]], frame: int, *, interpolation: str = "linear") -> Any:
    """Evaluate a deterministic, bounded numeric keyframe track at one frame."""
    target = int(frame)
    if target < 0 or target > MAX_KEYFRAME:
        raise ValueError(f"frame must be between 0 and {MAX_KEYFRAME}")
    by_frame: dict[int, Any] = {}
    modes: dict[int, str] = {}
    for item in keyframes:
        if not isinstance(item, Mapping):
            raise ValueError("each keyframe must be a mapping")
        at = int(item.get("frame", -1))
        if at < 0 or at > MAX_KEYFRAME:
            raise ValueError("keyframe frame is outside the supported range")
        value = item.get("value")
        if not _valid_keyframe_value(value):
            raise ValueError("keyframe value must contain finite numbers")
        by_frame[at] = value
        modes[at] = str(item.get("interpolation", interpolation)).lower()
    if not by_frame:
        raise ValueError("at least one keyframe is required")
    points = sorted(by_frame)
    if target <= points[0]:
        return by_frame[points[0]]
    if target >= points[-1]:
        return by_frame[points[-1]]
    left = max(at for at in points if at <= target)
    right = min(at for at in points if at >= target)
    if left == right:
        return by_frame[left]
    mode = modes.get(left, interpolation).lower().replace("_", "-")
    if mode in {"hold", "step", "on-twos", "on-threes"}:
        return by_frame[left]
    amount = (target - left) / (right - left)
    if mode in {"ease", "ease-in-out", "smooth", "s-curve"}:
        amount = amount * amount * (3.0 - 2.0 * amount)
    elif mode == "ease-in":
        amount = amount * amount
    elif mode == "ease-out":
        amount = 1.0 - (1.0 - amount) ** 2
    elif mode != "linear":
        raise ValueError(f"unsupported interpolation mode: {mode}")
    return _interpolate(by_frame[left], by_frame[right], amount)


def analyze_rgb_samples(
    pixels: Sequence[Sequence[int | float]], *, bins: int = 64, waveform_columns: int = 64, vectorscope_size: int = 32
) -> dict[str, Any]:
    """Build compact RGB/luma histogram, waveform envelope and UV density from samples.

    This is a genuine numerical scope helper for decoded RGB samples supplied by
    a frame adapter. It does not pretend to capture the currently playing SDL
    surface; a frame-grab/texture bridge must supply those samples.
    """
    if not pixels or len(pixels) > MAX_SCOPE_SAMPLES:
        raise ValueError(f"pixels must contain 1..{MAX_SCOPE_SAMPLES} RGB samples")
    for name, value, low, high in (
        ("bins", bins, 8, 256), ("waveform_columns", waveform_columns, 8, 512),
        ("vectorscope_size", vectorscope_size, 8, 128),
    ):
        if not isinstance(value, int) or not low <= value <= high:
            raise ValueError(f"{name} must be between {low} and {high}")

    histogram = {key: [0] * bins for key in ("r", "g", "b", "luma")}
    wave_min = [1.0] * waveform_columns
    wave_max = [0.0] * waveform_columns
    wave_count = [0] * waveform_columns
    vectorscope = [0] * (vectorscope_size * vectorscope_size)

    def unit(component: int | float) -> float:
        number = float(component)
        if not math.isfinite(number):
            raise ValueError("pixel channels must be finite")
        if number > 1.0:
            number /= 255.0
        return min(1.0, max(0.0, number))

    total = len(pixels)
    for index, pixel in enumerate(pixels):
        if len(pixel) < 3:
            raise ValueError("each pixel must have three channels")
        red, green, blue = (unit(pixel[0]), unit(pixel[1]), unit(pixel[2]))
        luma = 0.2126 * red + 0.7152 * green + 0.0722 * blue
        for key, value in (("r", red), ("g", green), ("b", blue), ("luma", luma)):
            histogram[key][min(bins - 1, int(value * bins))] += 1
        column = min(waveform_columns - 1, index * waveform_columns // total)
        wave_min[column] = min(wave_min[column], luma)
        wave_max[column] = max(wave_max[column], luma)
        wave_count[column] += 1
        u = min(1.0, max(0.0, 0.5 + (blue - luma) * 0.565))
        v = min(1.0, max(0.0, 0.5 + (red - luma) * 0.713))
        sx = min(vectorscope_size - 1, int(u * vectorscope_size))
        sy = min(vectorscope_size - 1, int(v * vectorscope_size))
        vectorscope[sy * vectorscope_size + sx] += 1

    waveform = [
        {"min": round(wave_min[i], 5), "max": round(wave_max[i], 5), "samples": wave_count[i]}
        for i in range(waveform_columns) if wave_count[i]
    ]
    return {
        "schema": "noi.scopes.v1",
        "samples": total,
        "histogram": histogram,
        "waveform": waveform,
        "vectorscope": {"size": vectorscope_size, "density": vectorscope},
    }


@lru_cache(maxsize=1)
def available_ffmpeg_filters() -> frozenset[str]:
    """Inspect the installed FFmpeg binary once; returns only actual filter names."""
    executable = shutil.which("ffmpeg")
    if not executable:
        return frozenset()
    try:
        result = subprocess.run(
            [executable, "-hide_banner", "-filters"], capture_output=True,
            text=True, timeout=3.0, check=False,
        )
    except (OSError, subprocess.TimeoutExpired):
        return frozenset()
    names: set[str] = set()
    for line in (result.stdout + "\n" + result.stderr).splitlines():
        match = re.match(r"^\s*[TSC.]{3}\s+([A-Za-z0-9_]+)\s+", line)
        if match:
            names.add(match.group(1))
    return frozenset(names)


def _safe_float(value: Any, default: float = 0.0) -> float:
    try:
        result = float(value)
    except (TypeError, ValueError, OverflowError):
        return default
    return result if math.isfinite(result) else default


def _safe_int(value: Any, default: int = 0) -> int:
    try:
        return int(value)
    except (TypeError, ValueError, OverflowError):
        return default


def _media_dict(media: MediaInfo | Mapping[str, Any] | None) -> dict[str, Any]:
    if media is None:
        return {}
    if isinstance(media, Mapping):
        return dict(media)
    return {
        "path": media.path, "container": media.container, "video_codec": media.video_codec,
        "profile": media.profile, "resolution": media.resolution, "fps": media.fps,
        "pixel_format": media.pixel_format, "bit_depth": media.bit_depth, "color": media.color,
        "hdr": media.hdr, "interlaced": media.interlaced, "bitrate": media.bitrate,
    }


def build_cinecore_function(
    media: MediaInfo | Mapping[str, Any] | None,
    preferences: Mapping[str, Any] | None = None,
    host: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Unified playback, decoder, transport, timecode and frame-clock function."""
    prefs = dict(preferences or {})
    source = _media_dict(media)
    fps = _fps_value(source.get("fps")) or _fps_value(prefs.get("fps"))
    features = [
        "local playback", "FFmpeg demux/decode", "FFplay presentation", "A/V sync delegated to FFplay",
        "queue and transport", "play/pause/seek", "frame step", "A/B loop markers",
        "frame-derived timecode", "stream selection", "external subtitle path", "source metadata probe",
        "speed/volume/mute", "fullscreen/PiP host capability", "chapter/review marker hooks",
        "AV1/ProRes conditional on FFmpeg build", "MKV/MP4/MOV/WebM/TS conditional on demuxer",
        "portable local playback profile", "offline-first operation", "bounded decoder diagnostics",
    ]
    return {
        "schema": "noi.cinecore-function.v1",
        "function": "CineCore Engine",
        "owner_project": "Reaper",
        "pipeline_authority": "Reaper .rpr",
        "backend": "FFplay + FFmpeg",
        "backend_ready": (bool((host or {}).get("ffplay") and (host or {}).get("ffmpeg")) if host is not None else None),
        "media": source,
        "frame_rate": fps,
        "frame_duration_ms": round(1000.0 / fps, 4) if fps else None,
        "timecode": format_timecode(max(0.0, _safe_float(prefs.get("position_seconds", 0.0))), fps, drop_frame=bool(prefs.get("drop_frame", False))) if fps else None,
        "transport": {
            "position_seconds": max(0.0, _safe_float(prefs.get("position_seconds", 0.0))),
            "seek_step_seconds": max(0.1, min(3600.0, _safe_float(prefs.get("seek_step_seconds", 5.0), 5.0))),
            "frame_step": 1,
            "ab_loop": {"enabled": bool(prefs.get("ab_loop_enabled", False)), "a": prefs.get("ab_a"), "b": prefs.get("ab_b")},
        },
        "host_accelerators": list((host or {}).get("ffmpeg_hwaccels", [])),
        "gpu_metrics": {"utilization_pct": None, "vram_bytes": None, "fps": None, "frame_time_ms": None},
        "features": features,
        "truth": "GPU/VRAM/FPS/frametime are never fabricated; only a real host or renderer metric adapter may populate them.",
    }


def _picture_settings(value: Any) -> PictureSettings:
    if isinstance(value, PictureSettings):
        return value
    if isinstance(value, Mapping):
        allowed = {"contrast", "brightness", "saturation", "sharpen", "denoise", "deband"}
        return PictureSettings(**{key: value[key] for key in allowed if key in value})
    return PictureSettings()


def build_visual_lab_function(
    media: MediaInfo | Mapping[str, Any] | None,
    preferences: Mapping[str, Any] | None = None,
    *,
    mod_filters: Iterable[str] = (),
    detected_filters: Iterable[str] | None = None,
) -> dict[str, Any]:
    """Build one ordered FFmpeg visual graph plus truthful color/GPU capability status."""
    prefs = dict(preferences or {})
    source = _media_dict(media)
    available = set(detected_filters) if detected_filters is not None else set(available_ffmpeg_filters())
    filters: list[str] = []
    warnings: list[str] = []
    backend_available = bool(available)
    if not backend_available:
        warnings.append("No local FFmpeg filter inventory is available; graph is a configuration plan only")

    deinterlace = str(prefs.get("deinterlace_profile", "Off / Auto"))
    if deinterlace == "Off / Auto" and source.get("interlaced"):
        deinterlace = "Studio Motion Adaptive (BWDIF)"
    filters.extend(make_deinterlace_filter(deinterlace))
    filters.extend(build_video_filters(_picture_settings(prefs.get("picture_settings"))))

    for spec in list(mod_filters)[:12]:
        if isinstance(spec, str) and spec.startswith("lavfi=[") and len(spec) <= 4096 and "\n" not in spec and "\r" not in spec:
            filters.append(spec)
        else:
            warnings.append("Ignored an invalid or oversized custom filter stage")

    filters.extend(make_lens_filters(str(prefs.get("lens_profile", "Off / Original"))))
    if bool(prefs.get("lut_enabled", False)):
        try:
            filters.append(make_lut_filter(lut_path(
                str(prefs.get("lut_category", "Majestic")), str(prefs.get("lut_name", "Crown"))
            )))
        except (ValueError, FileNotFoundError) as exc:
            warnings.append(f"Selected LUT was not applied: {exc}")
    focus_mode = str(prefs.get("focus_assist", "Off"))
    focus_filters = make_focus_filter(focus_mode, media)
    filters.extend(focus_filters)

    for filter_spec in filters:
        names = re.findall(r"\b([a-z][a-z0-9_]*)\s*=", filter_spec)
        unsupported = [name for name in names if name not in available] if available else []
        if unsupported:
            warnings.append(f"FFmpeg build does not advertise filter(s): {', '.join(sorted(set(unsupported)))}")

    scaler_name = str(prefs.get("upscale_profile", "Kalipso-Ult Auto"))
    if scaler_name == "Kalipso-Ult Auto" and isinstance(media, MediaInfo):
        scaler_name = recommend_scaler(media)
    return {
        "schema": "noi.visual-lab-function.v1",
        "function": "Visual Lab",
        "owner_project": "OPlague",
        "execution_backend": "FFmpeg/libavfilter",
        "backend_available": backend_available,
        "filter_graph": filters,
        "filter_count": len(filters),
        "deinterlace_profile": deinterlace,
        "scaler_profile": scaler_name,
        "scaler_properties": upscale_properties(scaler_name),
        "color_properties": color_properties(str(prefs.get("color_mode", "Native / Automatic"))),
        "source_hdr_metadata": bool(source.get("hdr", False)),
        "dolby_vision": "metadata-dependent; no Dolby Vision rendering claim",
        "scopes": {
            "numerical_frame_analyzer": "available via analyze_rgb_samples",
            "ffmpeg_filters": sorted(available & _SCOPE_FILTERS),
            "requires_frame_bridge": True,
        },
        "gpu_pipeline": {
            "ffmpeg_hwaccels": [],
            "native_gpu_compositor": "not active in FFplay adapter",
            "glsl_assets": "catalog-only; FFplay does not expose MPV GLSL/FBO hooks",
            "zero_copy": "not claimed without a negotiated decoder/renderer surface",
        },
        "warnings": warnings,
        "features": [
            "15-category 150-LUT library", "3D .cube LUT application", "FFmpeg denoise/deblock/sharpen",
            "BWDIF/YADIF deinterlacing", "optics and lens-character recipes", "HDR source metadata inspection",
            "deterministic software scaling", "focus peaking", "safe data-only filter mods",
            "RGB/luma histogram", "waveform envelope", "vectorscope density",
            "Rec.709 luma sampling", "GPU adapter negotiation contract", "GLSL/HLSL/SPIR-V resource catalog",
            "AI scale provider contract (optional local backend)",
        ],
    }


def build_motion_review_function(
    media: MediaInfo | Mapping[str, Any] | None,
    preferences: Mapping[str, Any] | None = None,
    *,
    detected_filters: Iterable[str] | None = None,
) -> dict[str, Any]:
    """Unified frame-accurate review, keyframe timing and animation utility function."""
    prefs = dict(preferences or {})
    source = _media_dict(media)
    available = set(detected_filters) if detected_filters is not None else set(available_ffmpeg_filters())
    fps = _fps_value(source.get("fps")) or _fps_value(prefs.get("fps"))
    frame = max(0, _safe_int(prefs.get("frame", 0)))
    cadence = _safe_int(prefs.get("cadence", 2 if prefs.get("on_twos") else 3 if prefs.get("on_threes") else 1), 1)
    display_frame = snap_frame_to_cadence(frame, cadence)
    track_value = prefs.get("keyframes", [])
    track = list(track_value) if isinstance(track_value, (list, tuple)) else []
    evaluated = evaluate_keyframes(track, frame, interpolation=str(prefs.get("interpolation", "linear"))) if track else None
    return {
        "schema": "noi.motion-review-function.v1",
        "function": "Motion & Frame Review",
        "owner_project": "Reaper",
        "timebase": {"fps": fps, "frame": frame, "display_frame": display_frame, "timecode": format_timecode(frame / fps, fps) if fps else None},
        "keyframe_track": {"count": len(track), "evaluated_value": evaluated, "interpolation": str(prefs.get("interpolation", "linear"))},
        "animation": {
            "cadence": cadence, "on_twos_step": 2, "on_threes_step": 3,
            "onion_skin": bool(prefs.get("onion_skin", False)),
            "onion_skin_frames": list(onion_skin_window(display_frame, before=1, after=1)) if prefs.get("onion_skin", False) else [],
            "keyframe_interpolation": ["hold", "linear", "ease-in", "ease-out", "ease-in-out"],
            "frame_accurate_evaluation": True,
        },
        "review": {"markers": "local StudyMarkerStore", "ab_compare": True, "frame_step": 1, "split_review": True},
        "subtitles": {"formats": ["SRT", "ASS/SSA", "WebVTT", "PGS", "TTML"], "timing": "stream offsets via playback host"},
        "features": [
            "frame-accurate review timing", "onion-skin timing model", "keyframe evaluation",
            "on-twos/on-threes cadence", "hold/linear/eased interpolation", "markers and bookmarks",
            "A/B comparison", "split review", "subtitle format inventory", "subtitle timing offsets",
            "frame stepping", "timecode conversion", "shot review notes", "local marker export",
            "rational-frame-rate support", "drop-frame timecode labels", "bounded keyframe evaluation",
        ],
    }


def build_studio_control_function(
    host: Mapping[str, Any] | None = None,
    *,
    adapter_states: Mapping[str, str] | None = None,
) -> dict[str, Any]:
    """Unify offline policy, host inventory, safe diagnostics and project adapters."""
    report = dict(host) if host is not None else collect_hardware_report().as_dict()
    states = dict(adapter_states or {})
    defaults = {
        "Pytyliki": "LOCAL_FALLBACK",
        "OPlague": "LOCAL_FALLBACK",
        "VentuSample": "EXTERNAL_OWNER_ONLY",
        "Reaper": "RPR_SOURCE_OF_TRUTH",
    }
    defaults.update(states)
    return {
        "schema": "noi.studio-control-function.v1",
        "function": "Studio Control",
        "owner_project": "Pytyliki",
        "privacy": {"offline_first": True, "telemetry": False, "network_required": False, "remote_inference": False},
        "host": report,
        "observed_metrics": {"cpu_threads": report.get("cpu_threads"), "gpu_utilization_pct": None, "vram_bytes": None, "thermal_c": None, "ecc_errors": None, "frame_time_ms": None},
        "adapters": defaults,
        "safety": {
            "bounded_subprocesses": True, "shell_execution": False, "plugin_scripts": False,
            "custom_mods": "data-only allow-listed recipes", "settings": "local JSON + atomic replace",
            "snapshot_rollback": "local-file contract", "checksums": "SHA-256 supported",
        },
        "features": [
            "host inventory", "FFmpeg decoder capability report", "hardware-accelerator discovery",
            "GPU utility detection", "CPU/RAM/NVMe/PCIe inventory boundary", "thermal/ECC metrics only when provided",
            "FPS/frame-time telemetry only when provided", "bounded diagnostics", "zero telemetry",
            "offline operation", "portable local settings", "atomic configuration writes", "profile export/import",
            "snapshot/rollback", "checksum verification", "sandboxed data-only mods", "command palette contract",
            "hotkey registry contract", "local IPC adapter boundary", "docking/workspace state contract",
            "portable/reproducible packaging", "build/release evidence", "signed/encrypted packaging hooks",
        ],
        "limits": [
            "No native GPU compositor is included in the FFplay process.",
            "GPU/VRAM/temperature/ECC/FP8/INT4 model metrics remain unknown unless measured by an installed adapter.",
            "External project adapters are contracts, not claims that separate repositories are installed or modified.",
        ],
    }


def build_noi_studio_plan(
    media: MediaInfo | Mapping[str, Any] | None = None,
    preferences: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Assemble the four functional groups into one deterministic studio report."""
    prefs = dict(preferences or {})
    filters = available_ffmpeg_filters()
    host = collect_hardware_report().as_dict()
    return {
        "schema": "noi.studio-plan.v1",
        "product": "Noi",
        "version": __version__,
        "functions": [
            build_cinecore_function(media, prefs, host),
            build_visual_lab_function(media, prefs, detected_filters=filters),
            build_motion_review_function(media, prefs, detected_filters=filters),
            build_studio_control_function(host),
        ],
        "privacy": "offline-first; telemetry disabled",
    }
