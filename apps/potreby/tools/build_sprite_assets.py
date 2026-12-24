#!/usr/bin/env python3
"""Potreby sprite importer, deterministic atlas packer and release gate.

The active app roster has no approved fighter art yet. A missing source is an
explicit blocked state, not permission to reuse retired concepts or draw stand-ins.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from PIL import Image

STATES = ("idle", "walk", "punch", "kick", "block", "hit", "fall", "special")
FIGHTERS = (("ivan", 1), ("mora", 2))
PAGE_SIZE = 2048
PADDING = 3


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_json(path: Path) -> dict[str, Any]:
    try:
        result = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"cannot read JSON {path}: {exc}") from exc
    if not isinstance(result, dict):
        raise ValueError(f"{path} must contain a JSON object")
    return result


def write_json(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def blocked_report(manifest: dict[str, Any], reasons: list[str]) -> dict[str, Any]:
    return {
        "schema": "potreby.sprite-pipeline-report.v1",
        "status": "blocked",
        "source_sha256": None,
        "fighter_count": len(manifest.get("fighter_roster", [])),
        "exported_frames": 0,
        "atlas_pages": 0,
        "asset_integrity": "not_run",
        "animation_validation": "blocked",
        "release_ready": False,
        "blockers": reasons,
    }


def premultiply(image: Image.Image) -> Image.Image:
    rgba = image.convert("RGBA")
    alpha = rgba.getchannel("A")
    rgb = rgba.convert("RGB")
    pixels = list(rgb.getdata())
    alphas = list(alpha.getdata())
    out = []
    for (red, green, blue), opacity in zip(pixels, alphas):
        out.append((
            (red * opacity + 127) // 255,
            (green * opacity + 127) // 255,
            (blue * opacity + 127) // 255,
            opacity,
        ))
    result = Image.new("RGBA", rgba.size)
    result.putdata(out)
    return result


def with_extrusion(image: Image.Image, padding: int = PADDING) -> Image.Image:
    source = image.convert("RGBA")
    width, height = source.size
    result = Image.new("RGBA", (width + padding * 2, height + padding * 2), (0, 0, 0, 0))
    result.paste(source, (padding, padding))
    # Duplicate the border texels into the gutter so linear taps cannot sample
    # transparent atlas neighbours. Mip levels remain disabled for this profile.
    result.paste(source.crop((0, 0, width, 1)).resize((width, padding)), (padding, 0))
    result.paste(source.crop((0, height - 1, width, height)).resize((width, padding)), (padding, padding + height))
    result.paste(source.crop((0, 0, 1, height)).resize((padding, height)), (0, padding))
    result.paste(source.crop((width - 1, 0, width, height)).resize((padding, height)), (padding + width, padding))
    result.putpixel((0, 0), source.getpixel((0, 0)))
    result.putpixel((width + padding * 2 - 1, 0), source.getpixel((width - 1, 0)))
    result.putpixel((0, height + padding * 2 - 1), source.getpixel((0, height - 1)))
    result.putpixel((width + padding * 2 - 1, height + padding * 2 - 1), source.getpixel((width - 1, height - 1)))
    return result


@dataclass
class Frame:
    fighter_id: str
    fighter_numeric_id: int
    state: str
    frame_index: int
    asset_id: str
    duration_ticks: int
    loop_mode: str
    pivot_x: int
    pivot_y: int
    image: Image.Image
    hitboxes: list[dict[str, int]]
    hurtboxes: list[dict[str, int]]


def validate_box(box: Any, field: str, frame_size: tuple[int, int]) -> dict[str, int]:
    if not isinstance(box, dict):
        raise ValueError(f"{field} must be an object")
    values = {key: box.get(key) for key in ("x", "y", "width", "height")}
    if any(isinstance(v, bool) or not isinstance(v, int) for v in values.values()):
        raise ValueError(f"{field} coordinates must be integers")
    x, y, width, height = values["x"], values["y"], values["width"], values["height"]
    if x < 0 or y < 0 or width <= 0 or height <= 0 or x + width > frame_size[0] or y + height > frame_size[1]:
        raise ValueError(f"{field} is outside its frame")
    return values


def collect_frames(manifest: dict[str, Any], atlas: Image.Image) -> list[Frame]:
    source_alpha_mode = manifest.get("source", {}).get("alpha_mode")
    if source_alpha_mode not in ("straight", "premultiplied"):
        raise ValueError("source alpha_mode must be straight or premultiplied")
    roster = manifest.get("fighter_roster")
    if not isinstance(roster, list) or len(roster) != 2:
        raise ValueError("the active roster must contain exactly Ivan and Mora")
    expected = dict(FIGHTERS)
    result: list[Frame] = []
    used_assets: set[str] = set()
    for fighter in roster:
        if not isinstance(fighter, dict):
            raise ValueError("fighter entry must be an object")
        fighter_id = fighter.get("id")
        numeric_id = fighter.get("fighter_id")
        if expected.get(fighter_id) != numeric_id:
            raise ValueError(f"unexpected or retired fighter binding: {fighter_id!r}/{numeric_id!r}")
        clips = fighter.get("clips")
        if not isinstance(clips, list):
            raise ValueError(f"{fighter_id}: clips must be an array")
        states_seen: set[str] = set()
        for clip in clips:
            if not isinstance(clip, dict):
                raise ValueError(f"{fighter_id}: clip must be an object")
            state = clip.get("state")
            if state not in STATES or state in states_seen:
                raise ValueError(f"{fighter_id}: unknown or duplicate animation state {state!r}")
            states_seen.add(state)
            loop_mode = clip.get("loop_mode", "loop" if state in ("idle", "walk", "block") else "once")
            if loop_mode not in ("loop", "once", "ping_pong"):
                raise ValueError(f"{fighter_id}/{state}: invalid loop_mode")
            frames = clip.get("frames")
            if not isinstance(frames, list) or not frames:
                raise ValueError(f"{fighter_id}/{state}: at least one authored frame is required")
            for index, record in enumerate(frames):
                if not isinstance(record, dict):
                    raise ValueError(f"{fighter_id}/{state}/{index}: frame must be an object")
                asset_id = record.get("asset_id")
                if not isinstance(asset_id, str) or not asset_id or asset_id in used_assets:
                    raise ValueError(f"{fighter_id}/{state}/{index}: asset_id must be unique and stable")
                used_assets.add(asset_id)
                rect = record.get("rect")
                if not isinstance(rect, dict):
                    raise ValueError(f"{asset_id}: rect is required")
                x, y, width, height = (rect.get(key) for key in ("x", "y", "width", "height"))
                if any(isinstance(v, bool) or not isinstance(v, int) for v in (x, y, width, height)):
                    raise ValueError(f"{asset_id}: rectangle coordinates must be integers")
                if min(x, y) < 0 or width <= 0 or height <= 0 or x + width > atlas.width or y + height > atlas.height:
                    raise ValueError(f"{asset_id}: rectangle is outside the source atlas")
                duration = record.get("duration_ticks")
                if isinstance(duration, bool) or not isinstance(duration, int) or duration < 1:
                    raise ValueError(f"{asset_id}: duration_ticks must be a positive 60 Hz tick count")
                pivot = record.get("pivot")
                if not isinstance(pivot, dict) or pivot.get("policy") != "root-center":
                    raise ValueError(f"{asset_id}: root-center pivot is required")
                pivot_x, pivot_y = pivot.get("x_px"), pivot.get("y_px")
                if any(isinstance(v, bool) or not isinstance(v, int) for v in (pivot_x, pivot_y)):
                    raise ValueError(f"{asset_id}: pivot coordinates must be integers")
                if not (0 <= pivot_x <= width and 0 <= pivot_y <= height):
                    raise ValueError(f"{asset_id}: pivot is outside the frame")
                phase = record.get("phase")
                if phase not in ("neutral", "anticipation", "startup", "active", "recovery", "settle"):
                    raise ValueError(f"{asset_id}: explicit animation phase is required")
                hitboxes = record.get("hitboxes")
                hurtboxes = record.get("hurtboxes")
                if not isinstance(hitboxes, list) or not isinstance(hurtboxes, list):
                    raise ValueError(f"{asset_id}: hitboxes and hurtboxes arrays are required")
                checked_hitboxes = [validate_box(box, f"{asset_id}.hitboxes", (width, height)) for box in hitboxes]
                checked_hurtboxes = [validate_box(box, f"{asset_id}.hurtboxes", (width, height)) for box in hurtboxes]
                if not checked_hurtboxes:
                    raise ValueError(f"{asset_id}: every visible fighter frame needs a hurtbox")
                if state in ("punch", "kick", "special") and phase == "active" and not checked_hitboxes:
                    raise ValueError(f"{asset_id}: active attack frame needs an authored hitbox")
                crop = atlas.crop((x, y, x + width, y + height))
                if crop.getchannel("A").getbbox() is None:
                    raise ValueError(f"{asset_id}: source frame is fully transparent")
                runtime_pixels = premultiply(crop) if source_alpha_mode == "straight" else crop.convert("RGBA")
                result.append(Frame(
                    fighter_id, numeric_id, state, index, asset_id, duration, loop_mode,
                    pivot_x, pivot_y, runtime_pixels, checked_hitboxes, checked_hurtboxes
                ))
        missing = sorted(set(STATES) - states_seen)
        if missing:
            raise ValueError(f"{fighter_id}: missing required animation states: {', '.join(missing)}")
    return result


def pack_frames(frames: list[Frame], output_dir: Path, max_size: int = PAGE_SIZE) -> dict[str, Any]:
    packed = []
    pages: list[Image.Image] = []
    page_index = 0
    x = PADDING
    y = PADDING
    row_height = 0
    page = Image.new("RGBA", (max_size, max_size), (0, 0, 0, 0))
    ordered = sorted(frames, key=lambda f: (-f.image.height, -f.image.width, f.fighter_numeric_id, f.state, f.frame_index))
    frame_exports = []
    for frame in ordered:
        frame_path = output_dir / "frames" / frame.fighter_id / frame.state / f"{frame.frame_index:04d}.png"
        frame_path.parent.mkdir(parents=True, exist_ok=True)
        frame.image.save(frame_path, format="PNG", optimize=True)
        frame_exports.append({"asset_id": frame.asset_id, "file": frame_path.relative_to(output_dir).as_posix(),
                              "sha256": sha256_file(frame_path)})
        padded = with_extrusion(frame.image)
        if padded.width > max_size or padded.height > max_size:
            raise ValueError(f"{frame.asset_id}: frame exceeds atlas page limit")
        if x + padded.width + PADDING > max_size:
            x = PADDING
            y += row_height + PADDING
            row_height = 0
        if y + padded.height + PADDING > max_size:
            pages.append(page)
            page_index += 1
            page = Image.new("RGBA", (max_size, max_size), (0, 0, 0, 0))
            x, y, row_height = PADDING, PADDING, 0
        page.paste(padded, (x, y))
        packed.append({
            "asset_id": frame.asset_id,
            "fighter_id": frame.fighter_id,
            "fighter_id_numeric": frame.fighter_numeric_id,
            "state": frame.state,
            "frame_index": frame.frame_index,
            "page_id": page_index + 1,
            "rect": {"x": x + PADDING, "y": y + PADDING, "width": frame.image.width, "height": frame.image.height},
            "pivot": {"policy": "root-center", "x_px": frame.pivot_x, "y_px": frame.pivot_y,
                      "x_q16": frame.pivot_x * 65536, "y_q16": frame.pivot_y * 65536},
            "duration_ticks": frame.duration_ticks,
            "hitboxes": frame.hitboxes,
            "hurtboxes": frame.hurtboxes,
            "sampler": "nearest",
            "alpha_mode": "premultiplied",
        })
        x += padded.width + PADDING
        row_height = max(row_height, padded.height)
    pages.append(page)

    page_records = []
    for index, page_image in enumerate(pages, start=1):
        name = f"atlas-page-{index:03d}.png"
        page_path = output_dir / name
        page_image.save(page_path, format="PNG", optimize=True)
        page_records.append({"page_id": index, "file": name, "width": max_size, "height": max_size,
                             "alpha_mode": "premultiplied", "format": "RGBA8", "mip_levels": 1,
                             "sha256": sha256_file(page_path)})
    return {"pages": page_records, "frames": packed, "frame_exports": frame_exports}


def run(manifest_path: Path, repo_root: Path, output_dir: Path) -> dict[str, Any]:
    manifest = read_json(manifest_path)
    if manifest.get("schema") != "potreby.sprite-source.v1":
        raise ValueError("unsupported sprite-source schema")
    if manifest.get("required_animation_states") != list(STATES):
        raise ValueError("required animation state list does not match the runtime contract")
    if manifest.get("pivot_policy") != "root-center":
        raise ValueError("sprite pivot policy must match apps/potreby/visual/profile.v1.json")
    roster = manifest.get("fighter_roster", [])
    if [(item.get("id"), item.get("fighter_id")) for item in roster] != list(FIGHTERS):
        raise ValueError("active roster mismatch; retired concepts must not be rebound")

    output_dir.mkdir(parents=True, exist_ok=True)
    source = manifest.get("source")
    if not isinstance(source, dict):
        report = {
            "schema": "potreby.sprite-pipeline-report.v1",
            "status": "blocked",
            "source_art": "missing",
            "exported_frames": 0,
            "atlas_pages": 0,
            "release_ready": False,
            "blockers": ["No approved source atlas is registered for the current Ivan/Mora roster."],
        }
        write_json(output_dir / "pipeline-report.v1.json", report)
        return report

    source_path = (repo_root / source["file"]).resolve()
    if not source_path.is_file():
        raise ValueError(f"registered source art does not exist: {source_path}")
    actual_hash = sha256_file(source_path)
    if actual_hash != source.get("sha256"):
        raise ValueError(f"source SHA-256 mismatch: expected {source.get('sha256')}, got {actual_hash}")
    image = Image.open(source_path).convert("RGBA")
    if image.size != (source.get("width"), source.get("height")):
        raise ValueError("source atlas dimensions do not match its manifest")
    if image.getchannel("A").getextrema() == (255, 255):
        raise ValueError("source atlas is opaque; explicit alpha cutouts are required")

    frames = collect_frames(manifest, image)
    packed = pack_frames(frames, output_dir)
    clips = []
    for fighter in manifest["fighter_roster"]:
        fighter_clips = []
        for state in STATES:
            state_frames = [frame for frame in packed["frames"] if frame["fighter_id"] == fighter["id"] and frame["state"] == state]
            state_frames.sort(key=lambda frame: frame["frame_index"])
            duration = sum(frame["duration_ticks"] for frame in state_frames)
            fighter_clips.append({"state": state, "loop_mode": next(f.loop_mode for f in frames if f.fighter_id == fighter["id"] and f.state == state),
                                  "total_duration_ticks": duration, "frames": [f["asset_id"] for f in state_frames]})
        clips.append({"fighter_id": fighter["id"], "states": fighter_clips})

    runtime = {
        "schema": "potreby.sprite-runtime.v1",
        "version": 1,
        "source_sha256": actual_hash,
        "logical_canvas": manifest["logical_canvas"],
        "sampling": {"filter": "nearest", "integer_scale": 3, "mip_levels": 1},
        "atlas": {"pages": packed["pages"], "padding_px": PADDING, "extrusion_px": PADDING,
                  "alpha_mode": "premultiplied", "format": "RGBA8"},
        "frames": packed["frames"],
        "frame_exports": packed["frame_exports"],
        "clips": clips,
    }
    write_json(output_dir / "sprite-runtime.v1.json", runtime)
    report = {
        "schema": "potreby.sprite-pipeline-report.v1",
        "status": "exported_pending_visual_review",
        "source_sha256": actual_hash,
        "exported_frames": len(frames),
        "atlas_pages": len(packed["pages"]),
        "asset_integrity": "pass",
        "animation_validation": "pass",
        "visual_regression": "pending",
        "rights_review": "pending",
        "release_ready": False,
        "blockers": ["Golden-frame visual regression and rights/art-direction review must pass before promotion."],
    }
    write_json(output_dir / "pipeline-report.v1.json", report)
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=Path("apps/potreby/visual/sprite-source.v1.json"))
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    parser.add_argument("--output", type=Path, default=Path("build/potreby-sprite-pipeline"))
    parser.add_argument("--strict-release", action="store_true")
    args = parser.parse_args()
    try:
        report = run(args.manifest, args.repo_root, args.output)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print(f"Potreby sprite pipeline error: {exc}", file=sys.stderr)
        return 2
    print(
        f"sprite_pipeline={report['status']} frames={report['exported_frames']} "
        f"pages={report['atlas_pages']} release_ready={report['release_ready']}"
    )
    if args.strict_release and not report["release_ready"]:
        print("RELEASE BLOCKED: required source art, authored animation and QA gates are incomplete.", file=sys.stderr)
        return 3
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
