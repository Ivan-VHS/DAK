"""Small, deterministic DIND project and timebase primitives."""

from __future__ import annotations

from fractions import Fraction
from typing import Any


def frames_to_seconds(frame: int, numerator: int, denominator: int = 1) -> Fraction:
    if frame < 0:
        raise ValueError("frame must be non-negative")
    if numerator <= 0 or denominator <= 0:
        raise ValueError("frame-rate numerator and denominator must be positive")
    return Fraction(frame * denominator, numerator)


def seconds_to_frames(seconds: Fraction | int | float | str, numerator: int, denominator: int = 1) -> int:
    if numerator <= 0 or denominator <= 0:
        raise ValueError("frame-rate numerator and denominator must be positive")
    value = Fraction(str(seconds)) if isinstance(seconds, float) else Fraction(seconds)
    if value < 0:
        raise ValueError("seconds must be non-negative")
    exact = value * Fraction(numerator, denominator)
    # Decimal timecodes are often serialized with a finite number of digits.
    # A sub-frame tolerance keeps a truncated half-frame (for example
    # 1/48 second written to 18 decimal places at 24 fps) from rounding down.
    half_frame_tolerance = Fraction(1, 10**17)
    adjusted = exact + half_frame_tolerance
    # Round half up without converting to a binary float.
    return (2 * adjusted.numerator + adjusted.denominator) // (2 * adjusted.denominator)


def validate_project(data: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["project document must be an object"]
    if data.get("schema") != "dind.project.v1":
        errors.append("schema must be dind.project.v1")
    if not isinstance(data.get("project"), dict):
        errors.append("project metadata is required")
        return errors

    meta = data["project"]
    for key in ("id", "name"):
        if not isinstance(meta.get(key), str) or not meta[key].strip():
            errors.append(f"project.{key} must be a non-empty string")

    width = meta.get("width")
    height = meta.get("height")
    if not isinstance(width, int) or width < 16 or width > 16384:
        errors.append("project.width must be an integer from 16 to 16384")
    if not isinstance(height, int) or height < 16 or height > 16384:
        errors.append("project.height must be an integer from 16 to 16384")

    fps = meta.get("fps")
    if not isinstance(fps, dict):
        errors.append("project.fps must be a rational frame-rate object")
    else:
        numerator = fps.get("numerator")
        denominator = fps.get("denominator")
        if not isinstance(numerator, int) or numerator <= 0:
            errors.append("project.fps.numerator must be a positive integer")
        if not isinstance(denominator, int) or denominator <= 0:
            errors.append("project.fps.denominator must be a positive integer")

    assets = data.get("assets")
    tracks = data.get("tracks")
    if not isinstance(assets, list):
        errors.append("assets must be an array")
        assets = []
    if not isinstance(tracks, list):
        errors.append("tracks must be an array")
        tracks = []

    asset_ids: set[str] = set()
    for index, asset in enumerate(assets):
        if not isinstance(asset, dict):
            errors.append(f"assets[{index}] must be an object")
            continue
        asset_id = asset.get("id")
        if not isinstance(asset_id, str) or not asset_id:
            errors.append(f"assets[{index}].id is required")
        elif asset_id in asset_ids:
            errors.append(f"duplicate asset id: {asset_id}")
        else:
            asset_ids.add(asset_id)
        if asset.get("kind") not in {"video", "image", "audio", "sequence"}:
            errors.append(f"assets[{index}].kind is unsupported")

    track_ids: set[str] = set()
    clip_ids: set[str] = set()
    for ti, track in enumerate(tracks):
        if not isinstance(track, dict):
            errors.append(f"tracks[{ti}] must be an object")
            continue
        track_id = track.get("id")
        if not isinstance(track_id, str) or not track_id:
            errors.append(f"tracks[{ti}].id is required")
        elif track_id in track_ids:
            errors.append(f"duplicate track id: {track_id}")
        else:
            track_ids.add(track_id)
        if track.get("kind") not in {"video", "audio", "animation", "effects"}:
            errors.append(f"tracks[{ti}].kind is unsupported")
        clips = track.get("clips", [])
        if not isinstance(clips, list):
            errors.append(f"tracks[{ti}].clips must be an array")
            continue
        for ci, clip in enumerate(clips):
            prefix = f"tracks[{ti}].clips[{ci}]"
            if not isinstance(clip, dict):
                errors.append(f"{prefix} must be an object")
                continue
            clip_id = clip.get("id")
            if not isinstance(clip_id, str) or not clip_id:
                errors.append(f"{prefix}.id is required")
            elif clip_id in clip_ids:
                errors.append(f"duplicate clip id: {clip_id}")
            else:
                clip_ids.add(clip_id)
            start = clip.get("start_frame")
            length = clip.get("duration_frames")
            if not isinstance(start, int) or start < 0:
                errors.append(f"{prefix}.start_frame must be a non-negative integer")
            if not isinstance(length, int) or length <= 0:
                errors.append(f"{prefix}.duration_frames must be a positive integer")
            media_id = clip.get("media_id")
            if media_id is not None and media_id not in asset_ids:
                errors.append(f"{prefix}.media_id references an unknown asset")
            keyframes = clip.get("keyframes", [])
            if not isinstance(keyframes, list):
                errors.append(f"{prefix}.keyframes must be an array")
                continue
            seen_frames: set[int] = set()
            for ki, keyframe in enumerate(keyframes):
                if not isinstance(keyframe, dict):
                    errors.append(f"{prefix}.keyframes[{ki}] must be an object")
                    continue
                frame = keyframe.get("frame")
                if not isinstance(frame, int) or frame < 0:
                    errors.append(f"{prefix}.keyframes[{ki}].frame must be non-negative")
                elif frame in seen_frames:
                    errors.append(f"{prefix} has duplicate keyframe frame {frame}")
                else:
                    seen_frames.add(frame)
                opacity = keyframe.get("opacity", 1)
                if not isinstance(opacity, (int, float)) or not 0 <= opacity <= 1:
                    errors.append(f"{prefix}.keyframes[{ki}].opacity must be between 0 and 1")
    return errors
