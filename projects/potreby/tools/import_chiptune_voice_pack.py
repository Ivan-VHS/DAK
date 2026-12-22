#!/usr/bin/env python3
"""Import the Potreby Chiptune Voice Pack v2 into the DAK/Potreby source tree."""

from __future__ import annotations

import argparse
import io
import json
import re
import sys
import wave
import zipfile
from pathlib import Path, PurePosixPath

PROJECT_ROOT = Path(__file__).resolve().parents[1]

SLOT_MAP = [
    ("C01", "ivan", "IRON", "low", 12),
    ("C02", "mora", "RAZOR", "low", 12),
    ("C03", "kurt", "BEAST", "low", 12),
    ("C04", "vita", "PIXEL", "low", 12),
    ("C05", "r01", "RUSH", "low", 12),
    ("C06", "blop", "BOLT", "low", 12),
    ("C07", "shadow", "BRAWL", "low", 12),
    ("C08", "skech", "ECHO", "low", 11),
    ("C09", "vera", "SPARK", "high", 10),
    ("C10", "leya", "VOLT", "high", 9),
    ("C11", "marta", "NOVA", "high", 9),
    ("C12", "nika", "FROST", "high", 9),
    ("C13", "boris", "KATANA", "high", 9),
    ("C14", "max", "GLITCH", "high", 9),
    ("C15", "shcherbaty", "PRISM", "high", 9),
]


def game_ready_members(archive: zipfile.ZipFile, slot: str) -> list[str]:
    selected: list[str] = []
    for name in archive.namelist():
        path = PurePosixPath(name)
        if path.suffix.lower() != ".wav" or len(path.parts) < 2:
            continue
        if path.parts[-2] != slot:
            continue
        if "masters_24bit" in path.parts or "previews" in path.parts:
            continue
        if "game_ready_16bit" in path.parts or len(path.parts) == 3:
            selected.append(name)
    return sorted(selected)


def validate_wav(data: bytes, member_name: str) -> None:
    try:
        with wave.open(io.BytesIO(data), "rb") as handle:
            actual = (
                handle.getnchannels(),
                handle.getsampwidth(),
                handle.getframerate(),
                handle.getcomptype(),
                handle.getnframes(),
            )
    except (wave.Error, EOFError) as exc:
        raise ValueError(f"{member_name}: invalid WAV: {exc}") from exc

    channels, sample_width, sample_rate, compression, frames = actual
    if (channels, sample_width, sample_rate, compression) != (1, 2, 44100, "NONE"):
        raise ValueError(
            f"{member_name}: expected mono PCM-16/44.1 kHz, got "
            f"{channels}ch/{sample_width * 8}-bit/{sample_rate}Hz/{compression}"
        )
    if frames <= 0:
        raise ValueError(f"{member_name}: empty WAV")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", required=True, type=Path, help="Game-ready or full v2 ZIP")
    parser.add_argument(
        "--project-root",
        type=Path,
        default=PROJECT_ROOT,
        help="Potreby project root (default: detected from this script)",
    )
    parser.add_argument("--dry-run", action="store_true", help="Validate only; do not write files")
    args = parser.parse_args()

    pack_path = args.pack.expanduser().resolve()
    project_root = args.project_root.expanduser().resolve()
    if not pack_path.is_file():
        parser.error(f"voice pack does not exist: {pack_path}")
    if not (project_root / "CMakeLists.txt").is_file():
        parser.error(f"not a Potreby project root: {project_root}")

    audio_root = project_root / "assets" / "audio" / "voices"
    report_path = project_root / "data" / "audio.v2.import-report.json"
    report = {
        "schema": "potreby.audio-import-report.v2",
        "source_pack": pack_path.name,
        "root": "assets/audio/voices",
        "format": {
            "container": "WAV",
            "encoding": "PCM_16_LE",
            "sample_rate_hz": 44100,
            "channels": 1,
            "channel_layout": "mono_center",
        },
        "fighters": [],
        "clip_count": 0,
    }

    imported = 0
    with zipfile.ZipFile(pack_path, "r") as archive:
        bad_member = archive.testzip()
        if bad_member:
            raise ValueError(f"ZIP CRC failed for {bad_member}")

        for slot, fighter_id, preset, register, expected_count in SLOT_MAP:
            members = game_ready_members(archive, slot)
            if len(members) != expected_count:
                raise ValueError(
                    f"{slot}: expected {expected_count} clips, found {len(members)}"
                )

            output_names: list[str] = []
            for member in members:
                source_name = PurePosixPath(member).name
                match = re.fullmatch(r"C\d+_vocal_(\d+)\.wav", source_name, re.IGNORECASE)
                if not match:
                    raise ValueError(f"unexpected clip filename: {member}")
                clip_number = int(match.group(1))
                if clip_number < 1 or clip_number > 99:
                    raise ValueError(f"invalid clip index in {member}")
                data = archive.read(member)
                validate_wav(data, member)

                output_name = f"{fighter_id}_vocal_{clip_number:02d}.wav"
                output_names.append(output_name)
                imported += 1
                if not args.dry_run:
                    target_dir = audio_root / fighter_id
                    target_dir.mkdir(parents=True, exist_ok=True)
                    (target_dir / output_name).write_bytes(data)

            report["fighters"].append(
                {
                    "slot": slot,
                    "fighter_id": fighter_id,
                    "voice_key": f"potreby.audio.{fighter_id}",
                    "preset": preset,
                    "register_profile": register,
                    "clip_count": len(output_names),
                    "clips": output_names,
                }
            )

    if imported != 159:
        raise ValueError(f"expected 159 clips, imported {imported}")
    report["clip_count"] = imported

    if not args.dry_run:
        report_path.parent.mkdir(parents=True, exist_ok=True)
        report_path.write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )

    action = "Validated" if args.dry_run else "Imported"
    print(f"{action} {imported} Chiptune one-shots for {len(SLOT_MAP)} fighters.")
    if not args.dry_run:
        print(f"Voice directory: {audio_root}")
        print(f"Import report: {report_path}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"voice-pack import failed: {exc}", file=sys.stderr)
        raise SystemExit(2)
