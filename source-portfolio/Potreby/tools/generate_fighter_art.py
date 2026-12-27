#!/usr/bin/env python3
"""Generate Potreby fighter artwork through the local Reaper ImageForge service."""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
import time
import uuid
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.parse import urlparse
from urllib.request import Request, urlopen


def request_json(
    url: str,
    payload: dict | None = None,
    timeout: float = 20.0,
    extra_headers: dict[str, str] | None = None,
) -> dict:
    body = None if payload is None else json.dumps(payload).encode("utf-8")
    headers = {"Accept": "application/json"}
    if body is not None:
        headers["Content-Type"] = "application/json"
    if extra_headers:
        headers.update(extra_headers)
    req = Request(url, data=body, headers=headers, method="POST" if body is not None else "GET")
    try:
        with urlopen(req, timeout=timeout) as response:
            value = json.loads(response.read().decode("utf-8"))
    except (HTTPError, URLError, TimeoutError, OSError, json.JSONDecodeError) as exc:
        raise RuntimeError(f"ImageForge API request failed: {exc}") from exc
    if not isinstance(value, dict):
        raise RuntimeError("ImageForge returned an invalid response")
    if "error" in value:
        raise RuntimeError(str(value["error"]))
    return value


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fighter", required=True, help="Stable Potreby fighter id or display name")
    parser.add_argument("--model", required=True, help="Local ImageForge model id")
    parser.add_argument("--prompt", required=True, help="Character-art prompt")
    parser.add_argument("--negative-prompt", default="low quality, malformed anatomy, extra limbs, watermark, text")
    parser.add_argument("--task", choices=("text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet"), default="text2img")
    parser.add_argument("--image", help="Source image for image editing tasks")
    parser.add_argument("--mask", help="Mask for inpainting")
    parser.add_argument("--control-image", help="Conditioning image for ControlNet")
    parser.add_argument("--width", type=int, default=1024)
    parser.add_argument("--height", type=int, default=1024)
    parser.add_argument("--steps", type=int, default=32)
    parser.add_argument("--seed", type=int, default=-1)
    parser.add_argument("--images", type=int, default=1)
    parser.add_argument("--strength", type=float, default=0.65)
    parser.add_argument("--api", default="http://127.0.0.1:8765")
    parser.add_argument("--output-dir", default="build/generated/fighters")
    parser.add_argument("--timeout", type=int, default=3600)
    parser.add_argument(
        "--idempotency-key",
        help="Stable key for safe retries; generated automatically when omitted",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    parsed = urlparse(args.api)
    if parsed.scheme != "http" or parsed.hostname not in {"127.0.0.1", "localhost", "::1"}:
        print("Only a loopback HTTP ImageForge endpoint is allowed.", file=sys.stderr)
        return 2
    fighter = re.sub(r"[^A-Za-z0-9_-]+", "-", args.fighter).strip("-").lower()
    if not fighter:
        print("Invalid fighter id.", file=sys.stderr)
        return 2
    payload = {
        "model": args.model, "task": args.task, "prompt": args.prompt,
        "negative_prompt": args.negative_prompt, "width": args.width, "height": args.height,
        "steps": args.steps, "seed": args.seed, "num_images": args.images, "strength": args.strength,
    }
    if args.image:
        payload["image"] = str(Path(args.image).resolve())
    if args.mask:
        payload["mask"] = str(Path(args.mask).resolve())
    if args.control_image:
        payload["control_image"] = str(Path(args.control_image).resolve())

    base = args.api.rstrip("/")
    idempotency_key = args.idempotency_key or f"potreby:{fighter}:{uuid.uuid4().hex}"
    created = request_json(
        base + "/v1/generations",
        payload,
        extra_headers={"Idempotency-Key": idempotency_key},
    )
    job_id = created.get("id")
    if not job_id:
        raise RuntimeError("ImageForge did not return a generation id")
    deadline = time.monotonic() + max(30, args.timeout)
    while time.monotonic() < deadline:
        job = request_json(base + "/v1/generations/" + str(job_id))
        status = job.get("status")
        print(f"ImageForge {job_id}: {status}", flush=True)
        if status == "completed":
            result = job.get("result") or {}
            paths = result.get("image_paths") or [result.get("image_path")]
            output = Path(args.output_dir) / fighter
            output.mkdir(parents=True, exist_ok=True)
            copied = []
            for index, source in enumerate(paths, start=1):
                if not source or not Path(source).is_file():
                    raise RuntimeError(f"Generated file is missing: {source}")
                target = output / f"{fighter}_{result.get('seed', args.seed)}_{str(job_id)[:8]}_{index:02d}.png"
                shutil.copy2(source, target)
                copied.append(str(target))
            metadata = output / f"{fighter}_{result.get('seed', args.seed)}_{str(job_id)[:8]}.imageforge.json"
            metadata.write_text(json.dumps({"fighter": args.fighter, "prompt": args.prompt,
                "model": args.model, "seed": result.get("seed"),
                "idempotency_key": idempotency_key, "images": copied,
                "source_result": result}, ensure_ascii=False, indent=2), encoding="utf-8")
            print("\n".join(copied))
            return 0
        if status == "failed":
            raise RuntimeError(job.get("error", "Image generation failed"))
        time.sleep(2)
    raise RuntimeError(f"ImageForge job timed out after {args.timeout} seconds")


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except RuntimeError as exc:
        print(f"potreby-imageforge: {exc}", file=sys.stderr)
        raise SystemExit(2)
