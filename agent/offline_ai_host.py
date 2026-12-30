#!/usr/bin/env python3
"""DAK Offline AI Host: local GGUF inference over a loopback-only API."""
from __future__ import annotations

import argparse
import hashlib
import http.server
import ipaddress
import json
import os
import re
import threading
import time
import uuid
from pathlib import Path, PurePosixPath
from typing import Any

CATALOG_SCHEMA = "dak.offline-ai-catalog.v1"
MAX_CATALOG_BYTES = 1_048_576
MAX_MODEL_BYTES = 128 * 1024**3
MAX_REQUEST_BYTES = 1_048_576
MAX_MESSAGES = 128
MODEL_ID = re.compile(r"^[a-z0-9][a-z0-9._-]{0,63}$")
DIGEST = re.compile(r"^[0-9a-fA-F]{64}$")


class OfflineAIError(ValueError):
    """Invalid local model, request or runtime configuration."""


def set_offline_environment() -> None:
    values = {
        "HF_HUB_OFFLINE": "1",
        "TRANSFORMERS_OFFLINE": "1",
        "DIFFUSERS_OFFLINE": "1",
        "HF_HUB_DISABLE_TELEMETRY": "1",
        "WANDB_DISABLED": "true",
        "COMET_DISABLE_AUTO_LOGGING": "1",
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
    }
    os.environ.update(values)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def load_model_spec(catalog_path: Path, model_root: Path, model_id: str) -> dict[str, Any]:
    if catalog_path.is_symlink() or not catalog_path.is_file():
        raise OfflineAIError("model catalog must be a regular local file")
    if catalog_path.stat().st_size > MAX_CATALOG_BYTES:
        raise OfflineAIError("model catalog exceeds 1 MiB")
    if model_root.is_symlink() or not model_root.is_dir():
        raise OfflineAIError("model root must be an existing regular directory")
    root = model_root.resolve(strict=True)
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    if not isinstance(catalog, dict) or catalog.get("schema") != CATALOG_SCHEMA:
        raise OfflineAIError("unsupported local model catalog schema")
    entries = catalog.get("models")
    if not isinstance(entries, list) or not 1 <= len(entries) <= 128:
        raise OfflineAIError("catalog must contain 1..128 models")
    selected = None
    seen: set[str] = set()
    allowed = {"id", "path", "sha256", "context_size", "max_output_tokens", "license", "license_accepted"}
    for entry in entries:
        if not isinstance(entry, dict) or set(entry) != allowed:
            raise OfflineAIError("model catalog entry has an invalid field set")
        current_id = entry["id"]
        if not isinstance(current_id, str) or not MODEL_ID.fullmatch(current_id) or current_id in seen:
            raise OfflineAIError("model id is invalid or duplicated")
        seen.add(current_id)
        if current_id == model_id:
            selected = entry
    if selected is None:
        raise OfflineAIError("model id is not registered in the local catalog")
    if selected["license_accepted"] is not True or not isinstance(selected["license"], str) or not selected["license"].strip():
        raise OfflineAIError("model licence must be reviewed and explicitly accepted")
    if not isinstance(selected["sha256"], str) or not DIGEST.fullmatch(selected["sha256"]):
        raise OfflineAIError("model SHA-256 is missing or invalid")
    context = selected["context_size"]
    output = selected["max_output_tokens"]
    if isinstance(context, bool) or not isinstance(context, int) or not 256 <= context <= 131072:
        raise OfflineAIError("context_size must be in 256..131072")
    if isinstance(output, bool) or not isinstance(output, int) or not 1 <= output <= min(context, 8192):
        raise OfflineAIError("max_output_tokens is outside the supported range")
    relative = selected["path"]
    if not isinstance(relative, str) or not relative.strip():
        raise OfflineAIError("model path must be relative")
    parsed = PurePosixPath(relative.replace("\\", "/"))
    if parsed.is_absolute() or any(part in {"", ".", ".."} for part in parsed.parts):
        raise OfflineAIError("model path must remain beneath the model root")
    candidate = root
    for part in parsed.parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise OfflineAIError("model path must not traverse symlinks")
    path = candidate.resolve(strict=True)
    try:
        path.relative_to(root)
    except ValueError as exc:
        raise OfflineAIError("model path escapes the configured model root") from exc
    if not path.is_file() or path.suffix.lower() != ".gguf":
        raise OfflineAIError("model must be a regular local GGUF file")
    size = path.stat().st_size
    if not 0 < size <= MAX_MODEL_BYTES:
        raise OfflineAIError("model file size is outside the supported range")
    actual = sha256_file(path)
    if actual.lower() != selected["sha256"].lower():
        raise OfflineAIError("model SHA-256 mismatch")
    return {
        "id": model_id,
        "path": path,
        "sha256": actual,
        "context_size": context,
        "max_output_tokens": output,
        "license": selected["license"],
    }


def validate_request(payload: Any, spec: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(payload, dict):
        raise OfflineAIError("request must be a JSON object")
    allowed = {"model", "messages", "max_tokens", "temperature", "top_p", "seed", "stream", "n", "response_format"}
    if set(payload) - allowed:
        raise OfflineAIError("unknown or unsupported request fields")
    if payload.get("model", spec["id"]) != spec["id"]:
        raise OfflineAIError("requested model does not match the loaded local model")
    if payload.get("stream", False) is not False or payload.get("n", 1) != 1:
        raise OfflineAIError("streaming and multiple completions are disabled")
    messages = payload.get("messages")
    if not isinstance(messages, list) or not 1 <= len(messages) <= MAX_MESSAGES:
        raise OfflineAIError("messages must contain 1..128 entries")
    checked = []
    total = 0
    for message in messages:
        if not isinstance(message, dict) or set(message) != {"role", "content"}:
            raise OfflineAIError("message fields must be exactly role and content")
        role, content = message["role"], message["content"]
        if role not in {"system", "user", "assistant"}:
            raise OfflineAIError("unsupported message role")
        if not isinstance(content, str) or not content.strip():
            raise OfflineAIError("message content must be non-empty text")
        size = len(content.encode("utf-8"))
        if size > 262144:
            raise OfflineAIError("one message exceeds 256 KiB")
        total += size
        checked.append({"role": role, "content": content})
    if total > 786432:
        raise OfflineAIError("combined prompt exceeds 768 KiB")
    tokens = payload.get("max_tokens", min(512, spec["max_output_tokens"]))
    if isinstance(tokens, bool) or not isinstance(tokens, int) or not 1 <= tokens <= spec["max_output_tokens"]:
        raise OfflineAIError("max_tokens exceeds the local model budget")
    temperature = payload.get("temperature", 0.7)
    top_p = payload.get("top_p", 0.95)
    if isinstance(temperature, bool) or not isinstance(temperature, (int, float)) or not 0 <= temperature <= 2:
        raise OfflineAIError("temperature must be in 0..2")
    if isinstance(top_p, bool) or not isinstance(top_p, (int, float)) or not 0 < top_p <= 1:
        raise OfflineAIError("top_p must be in (0, 1]")
    seed = payload.get("seed", -1)
    if isinstance(seed, bool) or not isinstance(seed, int) or not -(2**31) <= seed < 2**31:
        raise OfflineAIError("seed must be a signed 32-bit integer")
    result = {
        "messages": checked,
        "max_tokens": tokens,
        "temperature": float(temperature),
        "top_p": float(top_p),
        "seed": seed,
    }
    response_format = payload.get("response_format")
    if response_format is not None:
        if response_format != {"type": "json_object"}:
            raise OfflineAIError("only JSON-object response format is supported")
        result["response_format"] = response_format
    return result


class OfflineAIHTTPServer(http.server.ThreadingHTTPServer):
    daemon_threads = True
    request_queue_size = 16

    def __init__(self, spec: dict[str, Any], backend: Any, port: int) -> None:
        self.spec = spec
        self.backend = backend
        self.inference_lock = threading.Lock()
        super().__init__(("127.0.0.1", port), self._handler())

    def verify_request(self, request: Any, client_address: tuple[str, int]) -> bool:
        try:
            return ipaddress.ip_address(client_address[0]).is_loopback
        except ValueError:
            return False

    def _handler(self):
        server = self

        class Handler(http.server.BaseHTTPRequestHandler):
            server_version = "DAK-Offline-AI/1.0"
            sys_version = ""

            def log_message(self, _format: str, *_args: Any) -> None:
                return

            def send_json(self, status: int, value: dict[str, Any]) -> None:
                data = json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
                self.send_response(status)
                self.send_header("Content-Type", "application/json; charset=utf-8")
                self.send_header("Content-Length", str(len(data)))
                self.send_header("Cache-Control", "no-store")
                self.send_header("X-Content-Type-Options", "nosniff")
                self.end_headers()
                self.wfile.write(data)

            def do_GET(self) -> None:
                if self.path == "/health":
                    self.send_json(200, {
                        "status": "ready",
                        "offline": True,
                        "network_policy": "numeric_loopback_only",
                        "model": server.spec["id"],
                        "model_sha256": server.spec["sha256"],
                        "backend": "llama.cpp",
                    })
                elif self.path == "/v1/models":
                    self.send_json(200, {
                        "object": "list",
                        "data": [{"id": server.spec["id"], "object": "model", "owned_by": "local"}],
                    })
                else:
                    self.send_json(404, {"error": {"message": "route not found"}})

            def do_POST(self) -> None:
                if self.path != "/v1/chat/completions":
                    self.send_json(404, {"error": {"message": "route not found"}})
                    return
                if self.headers.get("Authorization"):
                    self.send_json(400, {"error": {"message": "API keys are not accepted by the local host"}})
                    return
                content_type = self.headers.get("Content-Type", "").split(";", 1)[0].strip().lower()
                if content_type != "application/json":
                    self.send_json(415, {"error": {"message": "Content-Type must be application/json"}})
                    return
                try:
                    length = int(self.headers.get("Content-Length", "0"))
                except ValueError:
                    length = 0
                if length <= 0 or length > MAX_REQUEST_BYTES:
                    self.send_json(413, {"error": {"message": "request body is empty or too large"}})
                    return
                raw = self.rfile.read(length)
                if len(raw) != length:
                    self.send_json(400, {"error": {"message": "incomplete request body"}})
                    return
                try:
                    request = validate_request(json.loads(raw.decode("utf-8")), server.spec)
                    with server.inference_lock:
                        result = server.backend.create_chat_completion(**request, stream=False)
                    choices = result.get("choices") if isinstance(result, dict) else None
                    if not isinstance(choices, list) or not choices:
                        raise OfflineAIError("local model returned no completion")
                    message = choices[0].get("message")
                    if not isinstance(message, dict) or not isinstance(message.get("content"), str):
                        raise OfflineAIError("local model returned an invalid completion")
                    if len(message["content"].encode("utf-8")) > MAX_REQUEST_BYTES:
                        raise OfflineAIError("local model response exceeds 1 MiB")
                    self.send_json(200, {
                        "id": str(result.get("id") or ("chatcmpl-" + uuid.uuid4().hex)),
                        "object": "chat.completion",
                        "created": int(result.get("created") or time.time()),
                        "model": server.spec["id"],
                        "choices": [{
                            "index": 0,
                            "message": {"role": "assistant", "content": message["content"]},
                            "finish_reason": choices[0].get("finish_reason", "stop"),
                        }],
                        "usage": result.get("usage", {}),
                    })
                except (UnicodeError, json.JSONDecodeError, OfflineAIError) as exc:
                    self.send_json(400, {"error": {"message": str(exc)}})
                except Exception:
                    self.send_json(500, {"error": {"message": "local inference failed"}})

        return Handler


def main() -> int:
    parser = argparse.ArgumentParser(description="DAK local GGUF inference host")
    parser.add_argument("command", choices=("doctor", "serve"))
    parser.add_argument("--catalog", type=Path, default=Path("agent/models/catalog.local.json"))
    parser.add_argument("--model-root", type=Path, default=Path.home() / ".local/share/dak/models")
    parser.add_argument("--model", default="")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--threads", type=int, default=max(1, (os.cpu_count() or 2) // 2))
    parser.add_argument("--gpu-layers", type=int, default=0)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535 or not 1 <= args.threads <= 256 or not 0 <= args.gpu_layers <= 256:
        parser.error("port, thread or accelerator layer count is outside its supported range")
    set_offline_environment()
    try:
        if args.command == "doctor":
            if args.model:
                spec = load_model_spec(args.catalog, args.model_root, args.model)
                print(json.dumps({"offline": True, "model": args.model, "sha256": spec["sha256"]}, indent=2))
            else:
                print(json.dumps({"offline": True, "catalog_exists": args.catalog.is_file(), "model_root_exists": args.model_root.is_dir()}, indent=2))
            return 0
        if not args.model:
            parser.error("--model is required for serve")
        spec = load_model_spec(args.catalog, args.model_root, args.model)
        try:
            from llama_cpp import Llama
        except ImportError as exc:
            raise OfflineAIError("llama-cpp-python is not installed; install from an offline wheelhouse") from exc
        backend = Llama(
            model_path=str(spec["path"]),
            n_ctx=spec["context_size"],
            n_threads=args.threads,
            n_gpu_layers=args.gpu_layers,
            use_mmap=True,
            verbose=False,
        )
        if sha256_file(spec["path"]) != spec["sha256"]:
            backend.close()
            raise OfflineAIError("model weights changed while the runtime was loading")
        server = OfflineAIHTTPServer(spec, backend, args.port)
        print(f"DAK Offline AI ready at http://127.0.0.1:{args.port} for {args.model}")
        print("No outbound provider requests, model downloads or API keys are used.")
        print("Apply an OS firewall rule or network namespace for machine-wide network denial.")
        try:
            server.serve_forever(poll_interval=0.25)
        finally:
            server.server_close()
            backend.close()
        return 0
    except (OSError, OfflineAIError, json.JSONDecodeError) as exc:
        parser.exit(2, f"offline-ai: {exc}\n")


if __name__ == "__main__":
    raise SystemExit(main())
