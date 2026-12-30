#!/usr/bin/env python3
"""Validate Potreby move, atlas, presentation-layer and WAV source manifests."""
from __future__ import annotations
import argparse, hashlib, json, math, struct, sys, wave
from pathlib import Path
from typing import Any

def load_json(path: Path) -> dict[str, Any]:
    try: value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc: raise ValueError(f"{path}: cannot read JSON: {exc}") from exc
    if not isinstance(value, dict): raise ValueError(f"{path}: root must be a JSON object")
    return value

def require(condition: bool, message: str) -> None:
    if not condition: raise ValueError(message)

def validate_moveset(path: Path) -> int:
    data = load_json(path)
    require(data.get("schema") == "potreby.moveset.v1", "moveset: invalid schema identifier")
    require(data.get("version") == 1, "moveset: unsupported version")
    moves = data.get("moves")
    require(isinstance(moves, list) and moves, "moveset: moves must be a non-empty array")
    seen: set[str] = set()
    required = {"id", "startup_frames", "active_frames", "recovery_frames", "damage", "hitstun_frames", "blockstun_frames", "range_units", "pushback_units", "hitstop_frames", "hitbox"}
    for index, move in enumerate(moves):
        require(isinstance(move, dict), f"moveset: moves[{index}] must be an object")
        require(required <= move.keys(), f"moveset: moves[{index}] is missing required fields")
        move_id = move["id"]
        require(isinstance(move_id, str) and move_id, f"moveset: moves[{index}].id is empty")
        require(move_id not in seen, f"moveset: duplicate move id {move_id!r}")
        seen.add(move_id)
        for field in ("startup_frames", "active_frames", "recovery_frames", "hitstun_frames", "blockstun_frames"):
            require(isinstance(move[field], int) and move[field] > 0, f"moveset: moves[{index}].{field} must be a positive integer")
        require(isinstance(move["damage"], int) and move["damage"] >= 0, f"moveset: moves[{index}].damage must be non-negative")
        require(isinstance(move["hitstop_frames"], int) and move["hitstop_frames"] >= 0, f"moveset: moves[{index}].hitstop_frames must be non-negative")
        require(isinstance(move["range_units"], (int, float)) and move["range_units"] > 0, f"moveset: moves[{index}].range_units must be positive")
        require(isinstance(move["pushback_units"], (int, float)) and move["pushback_units"] >= 0, f"moveset: moves[{index}].pushback_units must be non-negative")
        hitbox = move["hitbox"]
        require(isinstance(hitbox, dict), f"moveset: moves[{index}].hitbox must be an object")
        for field in ("forward_offset_units", "vertical_offset_units", "width_units", "height_units", "active_offset_frames"):
            require(field in hitbox, f"moveset: moves[{index}].hitbox.{field} is missing")
        require(hitbox["forward_offset_units"] >= 0 and hitbox["width_units"] > 0 and hitbox["height_units"] > 0, f"moveset: moves[{index}] has invalid hitbox dimensions")
        require(0 <= hitbox["active_offset_frames"] < move["active_frames"], f"moveset: moves[{index}] active offset is outside active frames")
    print(f"moveset: {len(moves)} move(s) valid")
    return len(moves)

def validate_sprite_manifest(path: Path, asset_root: Path, strict_files: bool) -> tuple[int, int]:
    data = load_json(path)
    require(data.get("schema") == "potreby.sprite-atlas-manifest.v1", "sprite manifest: invalid schema")
    atlases = data.get("atlases")
    require(isinstance(atlases, list) and atlases, "sprite manifest: atlases must be non-empty")
    fighter_ids: set[int] = set()
    missing = 0
    for atlas_index, atlas in enumerate(atlases):
        grid, cell, dimensions, fighters = atlas.get("grid"), atlas.get("cell_size"), atlas.get("atlas_dimensions"), atlas.get("fighters")
        require(isinstance(grid, list) and len(grid) == 2 and all(isinstance(x, int) and x > 0 for x in grid), f"sprite manifest: atlas {atlas_index} has invalid grid")
        require(isinstance(cell, list) and len(cell) == 2 and all(isinstance(x, int) and x > 0 for x in cell), f"sprite manifest: atlas {atlas_index} has invalid cell_size")
        require(isinstance(dimensions, list) and len(dimensions) == 2, f"sprite manifest: atlas {atlas_index} has invalid atlas_dimensions")
        require(dimensions == [grid[0] * cell[0], grid[1] * cell[1]], f"sprite manifest: atlas {atlas_index} dimensions do not match grid x cell_size")
        require(isinstance(fighters, list) and len(fighters) == grid[0] * grid[1], f"sprite manifest: atlas {atlas_index} fighter count does not fill the grid")
        for fighter in fighters:
            fighter_id = fighter.get("id")
            require(isinstance(fighter_id, int) and fighter_id > 0, "sprite manifest: invalid fighter id")
            require(fighter_id not in fighter_ids, f"sprite manifest: duplicate fighter id {fighter_id}")
            fighter_ids.add(fighter_id)
            rect, sprite = fighter.get("atlas_rect", {}), fighter.get("sprite_rect", {})
            require(rect.get("width") == cell[0] and rect.get("height") == cell[1], f"sprite manifest: fighter {fighter_id} cell size mismatch")
            require(0 <= rect.get("x", -1) <= dimensions[0] - cell[0] and 0 <= rect.get("y", -1) <= dimensions[1] - cell[1], f"sprite manifest: fighter {fighter_id} cell is outside atlas")
            require(sprite.get("width", 0) > 0 and sprite.get("height", 0) > 0 and rect.get("x", 0) <= sprite.get("x", -1) and rect.get("y", 0) <= sprite.get("y", -1) and sprite.get("x", 0) + sprite.get("width", 0) <= rect.get("x", 0) + rect.get("width", 0) and sprite.get("y", 0) + sprite.get("height", 0) <= rect.get("y", 0) + rect.get("height", 0), f"sprite manifest: fighter {fighter_id} sprite rect escapes its cell")
        atlas_path = asset_root / "atlases" / str(atlas.get("atlas", ""))
        if not atlas_path.is_file():
            missing += 1
            if strict_files: raise ValueError(f"sprite atlas payload is missing: {atlas_path}")
            continue
        payload = atlas_path.read_bytes()
        expected_hash = atlas.get("atlas_sha256")
        if expected_hash: require(hashlib.sha256(payload).hexdigest() == expected_hash, f"sprite atlas hash mismatch: {atlas_path}")
        require(payload[:8] == b"\x89PNG\r\n\x1a\n", f"sprite atlas is not PNG: {atlas_path}")
        png_width, png_height = struct.unpack(">II", payload[16:24])
        require([png_width, png_height] == dimensions, f"sprite atlas dimensions mismatch: {atlas_path}")
    print(f"sprite manifest: {len(atlases)} atlas(es), {len(fighter_ids)} fighter IDs valid; {missing} payload(s) not present")
    return len(atlases), len(fighter_ids)

def validate_audio_manifest(path: Path, asset_root: Path, strict_files: bool) -> tuple[int, int]:
    data = load_json(path)
    require(data.get("schema") == "potreby.audio-source-library.v1", "audio manifest: invalid schema")
    records = data.get("records")
    require(isinstance(records, list), "audio manifest: records must be an array")
    wav_records = [r for r in records if str(r.get("format", "")).upper().startswith("WAV")]
    require(data.get("wav_count") == len(wav_records), "audio manifest: wav_count does not match WAV records")
    missing = 0
    for index, record in enumerate(records):
        relative = Path(str(record.get("path", "")))
        require(relative.parts and ".." not in relative.parts, f"audio manifest: unsafe path at record {index}")
        digest = record.get("sha256", "")
        require(isinstance(digest, str) and len(digest) == 64 and all(c in "0123456789abcdef" for c in digest.lower()), f"audio manifest: invalid SHA-256 at record {index}")
        require(record.get("channels", 0) > 0 and record.get("sample_rate_hz", 0) > 0, f"audio manifest: invalid audio format metadata at record {index}")
        media_path = asset_root / relative
        if not media_path.is_file():
            missing += 1
            if strict_files: raise ValueError(f"audio payload is missing: {media_path}")
            continue
        payload = media_path.read_bytes()
        require(hashlib.sha256(payload).hexdigest() == digest, f"audio SHA-256 mismatch: {media_path}")
        if relative.suffix.lower() == ".wav":
            with wave.open(str(media_path), "rb") as wav_file:
                require(wav_file.getnchannels() == record["channels"], f"WAV channel mismatch: {media_path}")
                require(wav_file.getframerate() == record["sample_rate_hz"], f"WAV sample rate mismatch: {media_path}")
                require(wav_file.getsampwidth() * 8 == record["bits_per_sample"], f"WAV bit-depth mismatch: {media_path}")
                duration = wav_file.getnframes() / wav_file.getframerate()
                require(math.isclose(duration, record["duration_seconds"], abs_tol=0.02), f"WAV duration mismatch: {media_path}")
    print(f"audio manifest: {len(records)} source record(s), {len(wav_records)} WAV; {missing} payload(s) not present")
    return len(records), missing

def validate_layers(path: Path) -> int:
    data = load_json(path)
    require(data.get("schema") == "potreby.presentation-layers.v1" and data.get("version") == 1, "presentation layers: unsupported schema/version")
    require(data.get("optical_pass", {}).get("enabled_by_default") is False, "presentation layers: optical pass must remain disabled by default")
    layers = data.get("layers")
    require(isinstance(layers, list), "presentation layers: layers must be an array")
    ids = {layer.get("id") for layer in layers}
    require(ids == {"helios_44m", "industar_50"}, "presentation layers: expected helios_44m and industar_50")
    print("presentation layers: Helios 44M and Industar 50 valid; optical pass off by default")
    return len(layers)

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sprite-manifest", type=Path, required=True)
    parser.add_argument("--audio-manifest", type=Path, required=True)
    parser.add_argument("--layer-manifest", type=Path, required=True)
    parser.add_argument("--moveset", type=Path, required=True)
    parser.add_argument("--asset-root", type=Path, default=Path.cwd())
    parser.add_argument("--strict-files", action="store_true")
    args = parser.parse_args()
    try:
        validate_moveset(args.moveset)
        validate_sprite_manifest(args.sprite_manifest, args.asset_root, args.strict_files)
        validate_audio_manifest(args.audio_manifest, args.asset_root, args.strict_files)
        validate_layers(args.layer_manifest)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print(f"asset validation failed: {exc}", file=sys.stderr)
        return 1
    print("Potreby resource validation passed.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
