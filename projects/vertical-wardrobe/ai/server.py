"""Loopback-only inference API for Moi.

The server never writes person or garment images to disk. Model weights are
installed separately after the operator reviews the upstream model licences.
"""
from __future__ import annotations

import argparse
import base64
import binascii
import io
import json
import os
import threading
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import urlsplit

MAX_BODY_BYTES = 48 * 1024 * 1024
MAX_PHOTO_BYTES = 20 * 1024 * 1024
MAX_GARMENT_BYTES = 12 * 1024 * 1024
MAX_IMAGE_SIDE = 8192
MAX_IMAGE_PIXELS = 32 * 1024 * 1024
MIN_PHOTO_WIDTH = 480
MIN_PHOTO_HEIGHT = 600
ALLOWED_CATEGORIES = {"tops", "bottoms", "one-pieces"}
ALLOWED_GARMENT_TYPES = {"flat-lay", "model"}
DEFAULT_ORIGINS = ("http://127.0.0.1:4173", "http://localhost:4173")


class MoiRequestError(ValueError):
    """A malformed or disallowed local inference request."""


class MoiPolicyError(PermissionError):
    """An inference request was made without the explicit licence gate."""


class MoiEngineUnavailable(RuntimeError):
    """The local model package or required model weights are unavailable."""


@dataclass(frozen=True)
class ImageAsset:
    image: Any
    mime_type: str
    byte_size: int


def allowed_origin(origin: str | None, configured: tuple[str, ...]) -> bool:
    """Require an exact configured browser origin; wildcard CORS is forbidden."""
    if not origin:
        return False
    try:
        parsed = urlsplit(origin)
    except ValueError:
        return False
    if parsed.scheme != "http" or parsed.username or parsed.password:
        return False
    if parsed.hostname not in {"127.0.0.1", "localhost"}:
        return False
    return origin.rstrip("/") in configured


def validate_request_consent(payload: dict[str, Any]) -> None:
    """Require explicit rights, adult-subject and local-processing confirmation."""
    if payload.get("local_consent") is not True:
        raise MoiRequestError("Подтверди локальную AI-обработку снимка.")
    if payload.get("adult_subject") is not True:
        raise MoiRequestError("Moi AI принимает только фотографии совершеннолетних людей.")
    if payload.get("photo_rights_confirmed") is not True:
        raise MoiRequestError("Подтверди, что фото твоё или у тебя есть разрешение на его использование.")


def decode_image_asset(encoded: Any, declared_mime: Any, *, is_person: bool) -> ImageAsset:
    """Decode a bounded image, validate its real format and strip metadata."""
    if not isinstance(encoded, str) or not encoded:
        raise MoiRequestError("Изображение не передано.")
    if declared_mime not in {"image/jpeg", "image/png", "image/webp"}:
        raise MoiRequestError("Поддерживаются только JPEG, PNG и WebP.")

    max_bytes = MAX_PHOTO_BYTES if is_person else MAX_GARMENT_BYTES
    try:
        raw = base64.b64decode(encoded, validate=True)
    except (binascii.Error, ValueError) as exc:
        raise MoiRequestError("Изображение имеет некорректное base64-представление.") from exc
    if not raw:
        raise MoiRequestError("Пустое изображение.")
    if len(raw) > max_bytes:
        limit = "20 МБ" if is_person else "12 МБ"
        raise MoiRequestError(f"Размер изображения превышает лимит {limit}.")

    signatures = {
        "image/jpeg": raw.startswith(b"\xff\xd8\xff"),
        "image/png": raw.startswith(b"\x89PNG\r\n\x1a\n"),
        "image/webp": len(raw) >= 12 and raw[:4] == b"RIFF" and raw[8:12] == b"WEBP",
    }
    if not signatures.get(declared_mime, False):
        raise MoiRequestError("Фактический формат файла не совпадает с MIME-типом.")

    try:
        from PIL import Image, ImageOps

        Image.MAX_IMAGE_PIXELS = MAX_IMAGE_PIXELS
        with Image.open(io.BytesIO(raw)) as source:
            source.verify()
        with Image.open(io.BytesIO(raw)) as source:
            image = ImageOps.exif_transpose(source).convert("RGB")
            width, height = image.size
    except Exception as exc:  # Pillow has multiple decoder-specific failures.
        raise MoiRequestError("Файл изображения повреждён или не поддерживается.") from exc

    if (width < 1 or height < 1 or width > MAX_IMAGE_SIDE or height > MAX_IMAGE_SIDE
            or width * height > MAX_IMAGE_PIXELS):
        raise MoiRequestError("Размер изображения ограничен 8192 px по стороне и 32 мегапикселями.")
    if is_person and (width < MIN_PHOTO_WIDTH or height < MIN_PHOTO_HEIGHT):
        raise MoiRequestError("Для анализа фигуры нужно фото не меньше 480×600 px.")
    return ImageAsset(image=image, mime_type=declared_mime, byte_size=len(raw))


def validate_try_on_options(payload: dict[str, Any]) -> tuple[str, str, int, int, str]:
    category = payload.get("category")
    garment_type = payload.get("garment_photo_type", "flat-lay")
    steps = payload.get("num_timesteps", 20)
    seed = payload.get("seed", 42)
    if category not in ALLOWED_CATEGORIES:
        raise MoiRequestError("Категория должна быть tops, bottoms или one-pieces.")
    if garment_type not in ALLOWED_GARMENT_TYPES:
        raise MoiRequestError("Тип фото одежды должен быть flat-lay или model.")
    if isinstance(steps, bool) or not isinstance(steps, int) or steps not in {20, 30, 50}:
        raise MoiRequestError("Количество шагов модели должно быть 20, 30 или 50.")
    if isinstance(seed, bool) or not isinstance(seed, int) or not 0 <= seed <= 2**31 - 1:
        raise MoiRequestError("Seed должен быть целым числом от 0 до 2147483647.")
    garment_source = payload.get("garment_source", "photograph")
    if garment_source not in {"photograph", "catalog_svg_reference"}:
        raise MoiRequestError("Источник одежды должен быть photograph или catalog_svg_reference.")
    return category, garment_type, steps, seed, garment_source


class FashnLocalEngine:
    """Lazy adapter for FASHN VTON 1.5; all inference remains on this host."""

    def __init__(self, weights_dir: Path, research_evaluation_allowed: bool, allow_cpu: bool = False):
        self.weights_dir = weights_dir.expanduser().resolve()
        self.research_evaluation_allowed = research_evaluation_allowed
        self.allow_cpu = allow_cpu
        self.pipeline: Any | None = None
        self._load_lock = threading.Lock()

    def _require_policy(self) -> None:
        if not self.research_evaluation_allowed:
            raise MoiPolicyError(
                "FASHN Human Parser наследует NVIDIA SegFormer License и ограничен research/evaluation use. "
                "Проверь лицензию и перезапусти сервис с --allow-research-evaluation только при допустимом сценарии."
            )

    def status(self) -> dict[str, Any]:
        required = (
            self.weights_dir / "model.safetensors",
            self.weights_dir / "dwpose" / "yolox_l.onnx",
            self.weights_dir / "dwpose" / "dw-ll_ucoco_384.onnx",
        )
        missing = [str(path) for path in required if not path.is_file()]
        try:
            import importlib.util
            packages_ready = importlib.util.find_spec("fashn_vton") is not None
        except (ImportError, ValueError):
            packages_ready = False
        parser_cache = self._parser_cache_available()
        can_infer = self.research_evaluation_allowed and packages_ready and not missing and parser_cache
        loaded = self.pipeline is not None
        if not self.research_evaluation_allowed:
            runtime_state = "license_blocked"
        elif not packages_ready:
            runtime_state = "runtime_missing"
        elif missing or not parser_cache:
            runtime_state = "weights_missing"
        elif loaded:
            runtime_state = "loaded"
        else:
            runtime_state = "ready_to_load"
        return {
            "provider": "FASHN VTON 1.5",
            "provider_id": "fashn-ai/fashn-vton-1.5",
            "model_profile": "experimental-research-evaluation",
            "license_scope": "non-commercial research/evaluation only",
            "runtime_state": runtime_state,
            "local_only": True,
            "research_evaluation_allowed": self.research_evaluation_allowed,
            "license_gate_required": not self.research_evaluation_allowed,
            "package_available": packages_ready,
            "weights_available": not missing,
            "missing_weights": missing,
            "loaded": loaded,
            "parser_cache_available": parser_cache,
            "can_infer": can_infer,
            "ready": loaded and can_infer,
            "weights_dir": str(self.weights_dir),
            "device": str(getattr(self.pipeline, "device", None)) if self.pipeline else None,
            "remote_inference": False,
            "photo_persistence": False,
        }

    def _parser_cache_available(self) -> bool:
        hf_home = Path(os.environ.get("HF_HOME", Path.home() / ".cache" / "dak" / "moi" / "huggingface"))
        snapshots = hf_home / "hub" / "models--fashn-ai--fashn-human-parser" / "snapshots"
        if not snapshots.is_dir():
            return False
        return any(path.is_dir() and any(path.iterdir()) for path in snapshots.iterdir())

    def _load(self) -> Any:
        self._require_policy()
        if self.pipeline is not None:
            return self.pipeline
        with self._load_lock:
            if self.pipeline is not None:
                return self.pipeline
            status = self.status()
            if status["missing_weights"]:
                raise MoiEngineUnavailable(
                    "Не найдены локальные веса AI-модели. Сначала выполни ai/download_models.py."
                )
            if not status["parser_cache_available"]:
                raise MoiEngineUnavailable(
                    "В локальном кеше отсутствуют веса Human Parser. Выполни ai/download_models.py после проверки лицензии."
                )
            hf_home = Path(os.environ.get(
                "HF_HOME", Path.home() / ".cache" / "dak" / "moi" / "huggingface"
            ))
            os.environ.setdefault("HF_HOME", str(hf_home))
            os.environ.setdefault("HF_HUB_OFFLINE", "1")
            try:
                import torch
                from fashn_vton import TryOnPipeline
            except ImportError as exc:
                raise MoiEngineUnavailable(
                    "Локальный AI runtime не установлен. См. ai/README.md и ai/requirements-fashn-research.txt."
                ) from exc
            if not torch.cuda.is_available() and not self.allow_cpu:
                raise MoiEngineUnavailable(
                    "CUDA GPU не обнаружен. Для медленного CPU-режима перезапусти сервис с --allow-cpu."
                )
            try:
                self.pipeline = TryOnPipeline(weights_dir=str(self.weights_dir))
            except Exception as exc:
                self.pipeline = None
                raise MoiEngineUnavailable(
                    "Не удалось загрузить локальную модель. Проверь веса, зависимости и локальный Hugging Face cache."
                ) from exc
            return self.pipeline

    def analyze(self, person_image: Any) -> dict[str, str]:
        pipeline = self._load()
        try:
            import numpy as np
            from PIL import Image
            from fashn_vton.dwpose.dwpose import draw_pose

            rgb = np.asarray(person_image.convert("RGB"), dtype=np.uint8)
            segmentation = np.asarray(pipeline.hp_model.predict(rgb))
            if segmentation.shape != rgb.shape[:2] or segmentation.min() < 0 or segmentation.max() > 17:
                raise MoiEngineUnavailable("Parser вернул неподдерживаемую карту классов.")
            pose = pipeline.pose_model(rgb[..., ::-1])
            pose_canvas = draw_pose(pose, rgb.shape[0], rgb.shape[1], grayscale=False)
            palette = np.asarray(
                [
                    (14, 16, 18), (255, 215, 0), (181, 181, 181), (255, 78, 145),
                    (235, 188, 130), (255, 150, 90), (108, 180, 255), (255, 215, 0),
                    (120, 190, 150), (210, 170, 255), (110, 220, 220), (235, 235, 235),
                    (245, 125, 125), (255, 180, 120), (110, 150, 225), (170, 170, 170),
                    (210, 210, 210), (245, 225, 130),
                ], dtype=np.uint8
            )
            mask = palette[segmentation.astype(np.int64)]
            overlay = (rgb.astype(np.float32) * 0.42 + mask.astype(np.float32) * 0.58).clip(0, 255).astype(np.uint8)
            return {
                "segmentation_preview": image_to_base64(Image.fromarray(overlay, "RGB")),
                "pose_preview": image_to_base64(Image.fromarray(pose_canvas.astype(np.uint8), "RGB")),
            }
        except MoiEngineUnavailable:
            raise
        except Exception as exc:
            raise MoiEngineUnavailable("Не удалось выполнить сегментацию тела и оценку позы.") from exc

    def try_on(self, person_image: Any, garment_image: Any, category: str,
               garment_photo_type: str, num_timesteps: int, seed: int) -> str:
        pipeline = self._load()
        try:
            result = pipeline(
                person_image=person_image,
                garment_image=garment_image,
                category=category,
                garment_photo_type=garment_photo_type,
                num_samples=1,
                num_timesteps=num_timesteps,
                seed=seed,
                segmentation_free=True,
            )
            if not result.images:
                raise MoiEngineUnavailable("AI-модель не вернула изображение.")
            return image_to_base64(result.images[0].convert("RGB"))
        except MoiEngineUnavailable:
            raise
        except Exception as exc:
            raise MoiEngineUnavailable("Локальная AI-примерка завершилась ошибкой.") from exc


def image_to_base64(image: Any) -> str:
    buffer = io.BytesIO()
    image.save(buffer, format="PNG", optimize=True)
    return base64.b64encode(buffer.getvalue()).decode("ascii")


@dataclass
class ServiceConfig:
    engine: FashnLocalEngine
    allowed_origins: tuple[str, ...]
    port: int


class MoiRequestHandler(BaseHTTPRequestHandler):
    server_version = "MoiLocalAI/1.0"
    sys_version = ""

    @property
    def config(self) -> ServiceConfig:
        return self.server.moi_config  # type: ignore[attr-defined]

    def log_message(self, fmt: str, *args: Any) -> None:
        # No request bodies, filenames, photo content or remote addresses are logged.
        print("[Moi AI] " + (fmt % args))

    def _send_json(self, status: int, payload: dict[str, Any]) -> None:
        raw = json.dumps(payload, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(raw)))
        self.send_header("Cache-Control", "no-store, max-age=0")
        self.send_header("Pragma", "no-cache")
        self.send_header("X-Content-Type-Options", "nosniff")
        self._set_cors_headers()
        self.end_headers()
        self.wfile.write(raw)

    def _set_cors_headers(self) -> None:
        origin = self.headers.get("Origin")
        if allowed_origin(origin, self.config.allowed_origins):
            self.send_header("Access-Control-Allow-Origin", origin)
            self.send_header("Vary", "Origin")
            self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Content-Type, X-Moi-Consent")
            self.send_header("Access-Control-Max-Age", "300")

    def _check_local_boundary(self, *, require_origin: bool) -> None:
        host = (self.headers.get("Host") or "").lower()
        expected_hosts = {f"127.0.0.1:{self.config.port}", f"localhost:{self.config.port}"}
        if host not in expected_hosts:
            raise MoiRequestError("Moi AI принимает соединения только через локальный loopback host.")
        origin = self.headers.get("Origin")
        if require_origin and not allowed_origin(origin, self.config.allowed_origins):
            raise MoiRequestError("Источник запроса не входит в список разрешённых локальных DAK/Mora origins.")
        if origin and not allowed_origin(origin, self.config.allowed_origins):
            raise MoiRequestError("Недоверенный browser origin.")

    def do_OPTIONS(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        try:
            self._check_local_boundary(require_origin=True)
        except MoiRequestError:
            self._send_json(403, {"error": "origin_rejected", "message": "Browser origin is not allowed."})
            return
        self.send_response(204)
        self._set_cors_headers()
        self.send_header("Content-Length", "0")
        self.end_headers()

    def do_GET(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        try:
            self._check_local_boundary(require_origin=False)
        except MoiRequestError:
            self._send_json(403, {"error": "local_boundary", "message": "Local-only endpoint."})
            return
        if self.path != "/v1/health":
            self._send_json(404, {"error": "not_found", "message": "Unknown Moi API endpoint."})
            return
        status = self.config.engine.status()
        status["api_version"] = "1.1.0"
        status["allowed_origins"] = list(self.config.allowed_origins)
        self._send_json(200, status)

    def do_POST(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        try:
            self._check_local_boundary(require_origin=True)
        except MoiRequestError as exc:
            self._send_json(403, {"error": "origin_rejected", "message": str(exc)})
            return
        if self.headers.get("X-Moi-Consent") != "true":
            self._send_json(403, {"error": "consent_required", "message": "Explicit user consent is required."})
            return
        if self.headers.get("Transfer-Encoding"):
            self._send_json(400, {"error": "transfer_encoding", "message": "Chunked request bodies are not accepted."})
            return
        try:
            body_size = int(self.headers.get("Content-Length", "-1"))
        except ValueError:
            body_size = -1
        if body_size < 0 or body_size > MAX_BODY_BYTES:
            self._send_json(413, {"error": "request_size", "message": "Request exceeds the 48 MiB limit."})
            return
        if self.headers.get_content_type() != "application/json":
            self._send_json(415, {"error": "content_type", "message": "Send application/json."})
            return
        raw = self.rfile.read(body_size)
        try:
            payload = json.loads(raw.decode("utf-8"))
            if not isinstance(payload, dict):
                raise MoiRequestError("JSON body must be an object.")
            validate_request_consent(payload)
            person = decode_image_asset(payload.get("person_image"), payload.get("person_mime"), is_person=True)
            if self.path == "/v1/analyze":
                self._run_analysis(person.image)
            elif self.path == "/v1/try-on":
                self._run_try_on(payload, person.image)
            else:
                self._send_json(404, {"error": "not_found", "message": "Unknown Moi API endpoint."})
        except MoiRequestError as exc:
            self._send_json(400, {"error": "invalid_request", "message": str(exc)})
        except MoiPolicyError as exc:
            self._send_json(403, {"error": "license_ack_required", "message": str(exc)})
        except MoiEngineUnavailable as exc:
            self._send_json(503, {"error": "model_unavailable", "message": str(exc)})
        except (UnicodeDecodeError, json.JSONDecodeError):
            self._send_json(400, {"error": "invalid_json", "message": "Malformed JSON request."})
        except Exception:
            self._send_json(500, {"error": "inference_failed", "message": "Local inference failed. No image was saved."})

    def _run_analysis(self, person_image: Any) -> None:
        if not self.config.engine.status()["can_infer"]:
            self._send_json(503, {"error": "model_unavailable", "message": "Local AI model cannot infer yet. Check dependencies, model weights and licence acknowledgement."})
            return
        if not self.server.inference_lock.acquire(blocking=False):  # type: ignore[attr-defined]
            self._send_json(409, {"error": "busy", "message": "Moi AI is already processing another image."})
            return
        try:
            previews = self.config.engine.analyze(person_image)
            self._send_json(200, {"status": "ok", "provider": "FASHN VTON 1.5", "local_only": True, **previews})
        finally:
            self.server.inference_lock.release()  # type: ignore[attr-defined]

    def _run_try_on(self, payload: dict[str, Any], person_image: Any) -> None:
        category, garment_type, steps, seed, garment_source = validate_try_on_options(payload)
        garment = decode_image_asset(payload.get("garment_image"), payload.get("garment_mime"), is_person=False)
        if not self.config.engine.status()["can_infer"]:
            self._send_json(503, {"error": "model_unavailable", "message": "Local AI model cannot infer yet. Check dependencies, model weights and licence acknowledgement."})
            return
        if not self.server.inference_lock.acquire(blocking=False):  # type: ignore[attr-defined]
            self._send_json(409, {"error": "busy", "message": "Moi AI is already processing another image."})
            return
        try:
            output = self.config.engine.try_on(person_image, garment.image, category, garment_type, steps, seed)
            self._send_json(200, {
                "status": "ok", "provider": "FASHN VTON 1.5", "local_only": True,
                "mime_type": "image/png", "image": output, "category": category,
                "num_timesteps": steps, "seed": seed, "garment_source": garment_source,
            })
        finally:
            self.server.inference_lock.release()  # type: ignore[attr-defined]


class MoiHTTPServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, address: tuple[str, int], config: ServiceConfig):
        super().__init__(address, MoiRequestHandler)
        self.moi_config = config
        self.inference_lock = threading.Lock()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Moi local-only AI try-on inference service")
    parser.add_argument("--host", default="127.0.0.1", choices=["127.0.0.1"], help="Loopback only; remote binding is prohibited.")
    parser.add_argument("--port", default=8765, type=int)
    parser.add_argument("--weights-dir", default=os.environ.get("MOI_WEIGHTS_DIR", str(Path.home() / ".cache" / "dak" / "moi" / "weights")))
    parser.add_argument("--origin", action="append", default=[], help="Allowed DAK/Mora browser origin; can be specified more than once.")
    parser.add_argument("--allow-research-evaluation", action="store_true", help="Acknowledge the FASHN Human Parser research/evaluation-only licence boundary.")
    parser.add_argument("--allow-cpu", action="store_true", help="Allow slower CPU inference when CUDA is unavailable.")
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("--port must be between 1024 and 65535")
    return args


def main() -> int:
    args = parse_args()
    origins = tuple(args.origin or DEFAULT_ORIGINS)
    if not origins or any(not allowed_origin(origin, (origin,)) for origin in origins):
        raise SystemExit("Every --origin must be an explicit http://127.0.0.1 or http://localhost origin.")
    engine = FashnLocalEngine(Path(args.weights_dir), args.allow_research_evaluation, args.allow_cpu)
    config = ServiceConfig(engine=engine, allowed_origins=origins, port=args.port)
    server = MoiHTTPServer((args.host, args.port), config)
    print(f"Moi AI listening on http://127.0.0.1:{args.port} (loopback only)")
    print("Image inference is local; inputs and outputs are kept in memory and are not written to disk.")
    if not args.allow_research_evaluation:
        print("AI inference is disabled: review upstream licences before using --allow-research-evaluation.")
    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        print("\nMoi AI stopped.")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
