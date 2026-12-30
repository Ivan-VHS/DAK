from __future__ import annotations

import json
import shutil
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Any


@dataclass(frozen=True)
class MediaInfo:
    path: str
    container: str = "—"
    video_codec: str = "—"
    profile: str = "—"
    resolution: str = "—"
    fps: str = "—"
    pixel_format: str = "—"
    bit_depth: str = "—"
    color: str = "—"
    hdr: bool = False
    interlaced: bool = False
    bitrate: str = "—"
    display_aspect: float | None = None


def _ratio(value: str | None) -> float | None:
    if not value or value in {"0/0", "0:0", "N/A"}:
        return None
    try:
        separator = "/" if "/" in value else ":"
        numerator, denominator = value.split(separator, 1)
        return float(numerator) / float(denominator) if float(denominator) else None
    except (ValueError, ZeroDivisionError):
        return None


def probe_media(path: str, timeout: float = 8.0) -> MediaInfo:
    """Read local stream metadata with ffprobe. Never decodes or modifies the file."""
    executable = shutil.which("ffprobe")
    if not executable or path.startswith(("http://", "https://", "rtsp://", "rtmp://")):
        return MediaInfo(path=path)
    command = [
        executable, "-v", "error", "-show_format", "-show_streams", "-of", "json", path
    ]
    try:
        result = subprocess.run(command, capture_output=True, text=True, timeout=timeout, check=False)
        if result.returncode != 0:
            return MediaInfo(path=path)
        payload: Any = json.loads(result.stdout)
    except (OSError, subprocess.TimeoutExpired, json.JSONDecodeError):
        return MediaInfo(path=path)
    streams = payload.get("streams", []) if isinstance(payload, dict) else []
    video = next((item for item in streams if item.get("codec_type") == "video"), {})
    fmt = payload.get("format", {}) if isinstance(payload, dict) else {}
    if not video:
        return MediaInfo(path=path, container=str(fmt.get("format_name", "—")))
    width, height = video.get("width"), video.get("height")
    pix_fmt = str(video.get("pix_fmt", "—"))
    depth = video.get("bits_per_raw_sample") or video.get("bits_per_sample")
    if not depth:
        depth = 10 if any(token in pix_fmt for token in ("10", "p010", "p210")) else 12 if "12" in pix_fmt else 8
    fps = _ratio(video.get("avg_frame_rate")) or _ratio(video.get("r_frame_rate"))
    display_aspect = _ratio(video.get("display_aspect_ratio"))
    if display_aspect is None and width and height:
        sample_aspect = _ratio(video.get("sample_aspect_ratio")) or 1.0
        display_aspect = (float(width) / float(height)) * sample_aspect
    color_parts = [video.get("color_primaries"), video.get("color_transfer"), video.get("color_space")]
    color = " / ".join(str(item) for item in color_parts if item and item != "unknown") or "Unspecified"
    transfer = str(video.get("color_transfer", "")).lower()
    primaries = str(video.get("color_primaries", "")).lower()
    hdr = transfer in {"smpte2084", "arib-std-b67"} or primaries == "bt2020"
    field_order = str(video.get("field_order", "progressive")).lower()
    bitrate = fmt.get("bit_rate") or video.get("bit_rate")
    return MediaInfo(
        path=path,
        container=str(fmt.get("format_name", "—")),
        video_codec=str(video.get("codec_name", "—")),
        profile=str(video.get("profile", "—")),
        resolution=f"{width} × {height}" if width and height else "—",
        fps=f"{fps:.3f}" if fps else "—",
        pixel_format=pix_fmt,
        bit_depth=f"{depth}-bit" if depth else "—",
        color=color,
        hdr=hdr,
        interlaced=field_order not in {"progressive", "unknown"},
        bitrate=f"{int(bitrate) / 1_000_000:.2f} Mb/s" if str(bitrate).isdigit() else "—",
        display_aspect=display_aspect,
    )


def recommend_scaler(info: MediaInfo) -> str:
    """Small, deterministic policy used by Kalipso-Ult Auto; it is not AI inference."""
    if info.video_codec in {"mjpeg", "mpeg1video", "mpeg2video"} or info.interlaced:
        return "Spline36 Cinema"
    if info.pixel_format not in {"—", "yuv420p", "yuvj420p", "nv12"} and info.bit_depth not in {"8-bit", "—"}:
        return "Smart Edge Adaptive"
    return "Smart Edge Adaptive"
