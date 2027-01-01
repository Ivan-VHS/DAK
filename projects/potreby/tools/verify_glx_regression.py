#!/usr/bin/env python3
"""Independent pixel and frame-pacing assertions for the Xvfb GLX smoke frame."""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path


def parse_ppm(data: bytes):
    cursor = 0
    tokens = []
    while len(tokens) < 4:
        while cursor < len(data) and data[cursor] in b" \t\r\n":
            cursor += 1
        if cursor < len(data) and data[cursor] == ord("#"):
            end = data.find(b"\n", cursor)
            if end < 0:
                raise ValueError("unterminated PPM comment")
            cursor = end + 1
            continue
        end = cursor
        while end < len(data) and data[end] not in b" \t\r\n":
            end += 1
        if end == cursor:
            raise ValueError("truncated PPM header")
        tokens.append(data[cursor:end])
        cursor = end
    if cursor >= len(data) or data[cursor] not in b" \t\r\n":
        raise ValueError("PPM header lacks pixel separator")
    cursor += 2 if data[cursor:cursor + 2] == b"\r\n" else 1
    return tokens, cursor


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("ppm", type=Path)
    parser.add_argument("metrics", type=Path)
    args = parser.parse_args()

    data = args.ppm.read_bytes()
    tokens, offset = parse_ppm(data)
    if tokens[0] != b"P6":
        raise SystemExit("expected binary P6 PPM")
    width, height, maximum = (int(value) for value in tokens[1:])
    if (width, height, maximum) != (64, 64, 255):
        raise SystemExit(f"unexpected screenshot geometry: {width}x{height}, max={maximum}")
    pixels = data[offset:]
    if len(pixels) != width * height * 3:
        raise SystemExit("PPM payload does not match width*height*3")

    def rgb(x: int, y: int):
        offset = (y * width + x) * 3
        return tuple(pixels[offset:offset + 3])

    center = rgb(32, 32)
    corner = rgb(1, 1)
    if any(abs(a - b) > 3 for a, b in zip(center, (127, 128, 0))):
        raise SystemExit(f"premultiplied overlay mismatch at center: {center}")
    if any(abs(a - b) > 3 for a, b in zip(corner, (255, 0, 0))):
        raise SystemExit(f"stage corner was unexpectedly covered: {corner}")

    metrics = json.loads(args.metrics.read_text(encoding="utf-8"))
    if metrics.get("schema") != "potreby.x11-frame-pacing.v1":
        raise SystemExit("unknown frame-pacing metrics schema")
    frames = int(metrics.get("frames_rendered", 0))
    percentiles = [float(metrics.get(key, 0.0)) for key in
                   ("p50_frame_ms", "p95_frame_ms", "p99_frame_ms")]
    if frames < 120 or not all(math.isfinite(value) and value > 0.0 for value in percentiles):
        raise SystemExit(f"invalid frame-pacing sample: frames={frames}, percentiles={percentiles}")

    print(json.dumps({
        "schema": "potreby.glx-visual-regression.v1",
        "status": "PASS",
        "center_rgb": center,
        "corner_rgb": corner,
        "frames_rendered": frames,
        "p50_frame_ms": percentiles[0],
        "p95_frame_ms": percentiles[1],
        "p99_frame_ms": percentiles[2],
    }, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
