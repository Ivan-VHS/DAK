#!/usr/bin/env python3
"""Offline-first ASR, TTS and OCR adapters using only preinstalled local assets."""
from __future__ import annotations

import argparse
import importlib
import json
import os
import shutil
import subprocess
from pathlib import Path
from typing import Any

from offline_ai_host import OfflineAIError

MAX_AUDIO_BYTES = 2 * 1024**3
MAX_IMAGE_BYTES = 128 * 1024**2
MAX_TEXT_CHARS = 100_000


def offline_environment() -> dict[str, str]:
    env = os.environ.copy()
    env.update({
        "HF_HUB_OFFLINE": "1",
        "TRANSFORMERS_OFFLINE": "1",
        "HF_HUB_DISABLE_TELEMETRY": "1",
        "WANDB_DISABLED": "true",
        "DO_NOT_TRACK": "1",
        "DISABLE_TELEMETRY": "1",
        "NO_PROXY": "*",
        "no_proxy": "*",
        "HTTP_PROXY": "",
        "HTTPS_PROXY": "",
        "ALL_PROXY": "",
        "http_proxy": "",
        "https_proxy": "",
        "all_proxy": "",
    })
    return env


def require_local_file(path: Path, *, extensions: set[str], maximum_bytes: int) -> Path:
    if path.is_symlink() or not path.is_file():
        raise OfflineAIError("input must be an existing regular local file, not a symlink")
    resolved = path.resolve(strict=True)
    if resolved.suffix.lower() not in extensions:
        raise OfflineAIError("input file extension is not supported by this offline tool")
    size = resolved.stat().st_size
    if not 0 < size <= maximum_bytes:
        raise OfflineAIError("input file is empty or exceeds the offline tool size limit")
    return resolved


def require_local_model_directory(path: Path) -> Path:
    if path.is_symlink() or not path.is_dir():
        raise OfflineAIError("ASR model must be an existing local non-symlink directory")
    model_dir = path.resolve(strict=True)
    required = (model_dir / "model.bin", model_dir / "config.json")
    if any(item.is_symlink() or not item.is_file() for item in required):
        raise OfflineAIError("local Whisper model must contain regular model.bin and config.json files")
    tokenizer_files = (model_dir / "tokenizer.json", model_dir / "vocabulary.json")
    if not any(item.is_file() and not item.is_symlink() for item in tokenizer_files):
        raise OfflineAIError("local Whisper model must contain tokenizer.json or vocabulary.json")
    return model_dir


def prepare_output(path: Path, *, overwrite: bool = False) -> Path:
    if path.is_symlink():
        raise OfflineAIError("output path must not be a symlink")
    if path.exists() and not overwrite:
        raise OfflineAIError("output file already exists; pass --overwrite to replace it")
    path.parent.mkdir(parents=True, exist_ok=True)
    return path.parent.resolve(strict=True) / path.name


def transcribe_audio(
    audio_path: Path,
    model_dir: Path,
    *,
    device: str = "cpu",
    compute_type: str = "int8",
    language: str | None = None,
    beam_size: int = 5,
    vad_filter: bool = True,
) -> dict[str, Any]:
    audio = require_local_file(
        audio_path,
        extensions={".wav", ".mp3", ".m4a", ".flac", ".ogg", ".opus", ".aac"},
        maximum_bytes=MAX_AUDIO_BYTES,
    )
    model = require_local_model_directory(model_dir)
    if device not in {"cpu", "cuda"}:
        raise OfflineAIError("ASR device must be cpu or cuda")
    if compute_type not in {"int8", "int8_float16", "float16", "float32"}:
        raise OfflineAIError("unsupported local ASR compute type")
    if isinstance(beam_size, bool) or not 1 <= beam_size <= 10:
        raise OfflineAIError("ASR beam size must be in 1..10")
    if language is not None and (not language.isalpha() or len(language) not in {2, 3}):
        raise OfflineAIError("language must be a two- or three-letter language code")

    os.environ.update(offline_environment())
    try:
        module = importlib.import_module("faster_whisper")
    except ImportError as error:
        raise OfflineAIError("faster-whisper is not installed; install it from an offline wheelhouse") from error

    try:
        engine = module.WhisperModel(
            str(model),
            device=device,
            compute_type=compute_type,
            local_files_only=True,
        )
        segments, info = engine.transcribe(
            str(audio),
            language=language,
            beam_size=beam_size,
            vad_filter=vad_filter,
        )
        results = []
        full_text = []
        for segment in segments:
            text = str(segment.text).strip()
            if text:
                full_text.append(text)
            results.append({
                "start": float(segment.start),
                "end": float(segment.end),
                "text": text,
            })
        return {
            "text": " ".join(full_text),
            "segments": results,
            "language": getattr(info, "language", None),
            "language_probability": getattr(info, "language_probability", None),
            "model": str(model),
            "device": device,
            "network_access_performed": False,
        }
    except OfflineAIError:
        raise
    except Exception as error:
        raise OfflineAIError(f"local ASR inference failed: {error}") from error


def synthesize_speech(
    text: str,
    model_path: Path,
    output_path: Path,
    *,
    piper_binary: str = "piper",
    overwrite: bool = False,
    timeout_seconds: int = 120,
) -> Path:
    if not isinstance(text, str) or not text.strip() or len(text) > MAX_TEXT_CHARS:
        raise OfflineAIError("TTS text must be non-empty and at most 100000 characters")
    if model_path.is_symlink() or not model_path.is_file() or model_path.suffix.lower() != ".onnx":
        raise OfflineAIError("Piper voice must be an existing local ONNX model file")
    model = model_path.resolve(strict=True)
    sidecar = model.with_suffix(model.suffix + ".json")
    if sidecar.is_symlink() or not sidecar.is_file():
        raise OfflineAIError("Piper voice requires its local .onnx.json configuration sidecar")
    binary = shutil.which(piper_binary)
    if binary is None:
        raise OfflineAIError("Piper executable is unavailable; install it locally without a package download")
    if not 1 <= timeout_seconds <= 600:
        raise OfflineAIError("TTS timeout must be in 1..600 seconds")
    output = prepare_output(output_path, overwrite=overwrite)
    try:
        result = subprocess.run(
            [binary, "--model", str(model), "--output_file", str(output)],
            input=text,
            text=True,
            capture_output=True,
            timeout=timeout_seconds,
            check=False,
            shell=False,
            env=offline_environment(),
        )
    except subprocess.TimeoutExpired as error:
        raise OfflineAIError("local TTS process timed out") from error
    except OSError as error:
        raise OfflineAIError(f"local TTS process could not start: {error}") from error
    if result.returncode != 0:
        raise OfflineAIError("local TTS process failed: " + result.stderr[-2000:])
    if not output.is_file() or output.stat().st_size <= 44:
        raise OfflineAIError("local TTS process did not produce a valid WAV output")
    return output


def recognize_image_text(
    image_path: Path,
    *,
    languages: str = "eng",
    tesseract_binary: str = "tesseract",
    page_segmentation_mode: int = 6,
    timeout_seconds: int = 120,
) -> dict[str, Any]:
    image = require_local_file(
        image_path,
        extensions={".png", ".jpg", ".jpeg", ".webp", ".tif", ".tiff", ".bmp"},
        maximum_bytes=MAX_IMAGE_BYTES,
    )
    if not languages or len(languages) > 64 or any(not (char.isalnum() or char in {"+", "_", "-"}) for char in languages):
        raise OfflineAIError("OCR language list is invalid")
    if not 0 <= page_segmentation_mode <= 13:
        raise OfflineAIError("OCR page segmentation mode must be in 0..13")
    if not 1 <= timeout_seconds <= 600:
        raise OfflineAIError("OCR timeout must be in 1..600 seconds")
    binary = shutil.which(tesseract_binary)
    if binary is None:
        raise OfflineAIError("Tesseract is unavailable; install it locally with offline language data")
    try:
        result = subprocess.run(
            [binary, str(image), "stdout", "-l", languages, "--psm", str(page_segmentation_mode)],
            capture_output=True,
            text=True,
            timeout=timeout_seconds,
            check=False,
            shell=False,
            env=offline_environment(),
        )
    except subprocess.TimeoutExpired as error:
        raise OfflineAIError("local OCR process timed out") from error
    except OSError as error:
        raise OfflineAIError(f"local OCR process could not start: {error}") from error
    if result.returncode != 0:
        raise OfflineAIError("local OCR process failed: " + result.stderr[-2000:])
    return {
        "text": result.stdout.strip(),
        "language_data": languages,
        "image": str(image),
        "engine": "tesseract-local",
        "network_access_performed": False,
    }


def _write_json(path: Path, document: dict[str, Any], *, overwrite: bool = False) -> None:
    output = prepare_output(path, overwrite=overwrite)
    output.write_text(json.dumps(document, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Offline ASR, TTS and OCR using preinstalled local models")
    commands = parser.add_subparsers(dest="command", required=True)

    asr = commands.add_parser("asr", help="transcribe audio with an existing local faster-whisper model")
    asr.add_argument("--audio", type=Path, required=True)
    asr.add_argument("--model-dir", type=Path, required=True)
    asr.add_argument("--device", choices=("cpu", "cuda"), default="cpu")
    asr.add_argument("--compute-type", choices=("int8", "int8_float16", "float16", "float32"), default="int8")
    asr.add_argument("--language", default=None)
    asr.add_argument("--output", type=Path, default=None)
    asr.add_argument("--overwrite", action="store_true")

    tts = commands.add_parser("tts", help="synthesize speech with a local Piper voice")
    tts.add_argument("--text", required=True)
    tts.add_argument("--model", type=Path, required=True)
    tts.add_argument("--output", type=Path, required=True)
    tts.add_argument("--overwrite", action="store_true")
    tts.add_argument("--timeout", type=int, default=120)

    ocr = commands.add_parser("ocr", help="recognize text in a local image with Tesseract")
    ocr.add_argument("--image", type=Path, required=True)
    ocr.add_argument("--languages", default="eng")
    ocr.add_argument("--output", type=Path, default=None)
    ocr.add_argument("--overwrite", action="store_true")
    ocr.add_argument("--timeout", type=int, default=120)

    args = parser.parse_args(argv)
    try:
        if args.command == "asr":
            result = transcribe_audio(
                args.audio, args.model_dir, device=args.device,
                compute_type=args.compute_type, language=args.language,
            )
            if args.output:
                _write_json(args.output, result, overwrite=args.overwrite)
            print(json.dumps(result, ensure_ascii=False, indent=2))
            return 0
        if args.command == "tts":
            output = synthesize_speech(args.text, args.model, args.output, overwrite=args.overwrite, timeout_seconds=args.timeout)
            print(json.dumps({"output": str(output), "network_access_performed": False}, ensure_ascii=False))
            return 0
        result = recognize_image_text(args.image, languages=args.languages, timeout_seconds=args.timeout)
        if args.output:
            _write_json(args.output, result, overwrite=args.overwrite)
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    except (OfflineAIError, OSError, json.JSONDecodeError) as error:
        parser.exit(2, f"offline-media-tools: {error}\n")


if __name__ == "__main__":
    raise SystemExit(main())
