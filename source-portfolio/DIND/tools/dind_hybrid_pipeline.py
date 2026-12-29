#!/usr/bin/env python3
"""Execute the DIND Image-First Hybrid Anime pipeline on an approved local host.

Reaper owns the creative request. This module is infrastructure only: it submits
explicitly configured ComfyUI API graphs, stages returned media, uses FFmpeg for
temporal finishing/compositing/audio/muxing, and writes provenance evidence.
"""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid
from pathlib import Path
from typing import Any


class PipelineError(RuntimeError):
    pass


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise PipelineError(f"Cannot read JSON file {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise PipelineError(f"Expected a JSON object in {path}")
    return value


def write_json(path: Path, value: Any) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def safe_child(root: Path, value: str | Path, *, must_exist: bool = False) -> Path:
    candidate = (root / value).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError as exc:
        raise PipelineError(f"Path escapes the configured project root: {value}") from exc
    if must_exist and not candidate.is_file():
        raise PipelineError(f"Required file does not exist: {candidate}")
    return candidate


def require_text(value: Any, field: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise PipelineError(f"Missing required text field: {field}")
    return value.strip()


def validate_manifest(manifest: dict[str, Any]) -> None:
    if manifest.get("schema") != "dind.hybrid_anime_request.v1":
        raise PipelineError("Unsupported manifest schema; expected dind.hybrid_anime_request.v1")
    project = manifest.get("project")
    characters = manifest.get("characters")
    shots = manifest.get("shots")
    if not isinstance(project, dict) or not isinstance(characters, list) or not characters:
        raise PipelineError("Manifest must contain project and at least one character")
    if not isinstance(shots, list) or not shots:
        raise PipelineError("Manifest must contain at least one shot")
    require_text(project.get("project_id"), "project.project_id")
    require_text(project.get("title"), "project.title")
    fps = int(project.get("fps", 0))
    width = int(project.get("width", 0))
    height = int(project.get("height", 0))
    if fps < 1 or width < 64 or height < 64:
        raise PipelineError("Project fps/width/height are outside supported bounds")

    character_ids: set[str] = set()
    for character in characters:
        if not isinstance(character, dict):
            raise PipelineError("Each character entry must be an object")
        cid = require_text(character.get("id"), "characters[].id")
        if cid in character_ids:
            raise PipelineError(f"Duplicate character id: {cid}")
        character_ids.add(cid)
        require_text(character.get("identity_prompt"), f"characters[{cid}].identity_prompt")
        for invariant in character.get("invariants", []):
            require_text(invariant, f"characters[{cid}].invariants[]")

    seen_shots: set[str] = set()
    for shot in shots:
        if not isinstance(shot, dict):
            raise PipelineError("Each shot entry must be an object")
        sid = require_text(shot.get("id"), "shots[].id")
        if sid in seen_shots:
            raise PipelineError(f"Duplicate shot id: {sid}")
        seen_shots.add(sid)
        if shot.get("render_mode") not in {"cinema_video", "handdrawn_keyframes"}:
            raise PipelineError(f"{sid}: render_mode must be cinema_video or handdrawn_keyframes")
        frames = int(shot.get("duration_frames", 0))
        if frames < 2:
            raise PipelineError(f"{sid}: duration_frames must be at least 2")
        refs = shot.get("character_ids")
        if not isinstance(refs, list) or not refs:
            raise PipelineError(f"{sid}: character_ids must reference at least one character")
        unknown = set(refs) - character_ids
        if unknown:
            raise PipelineError(f"{sid}: unknown character ids: {sorted(unknown)}")
        keyframes = shot.get("keyframes")
        if not isinstance(keyframes, list) or len(keyframes) < 2:
            raise PipelineError(f"{sid}: at least first and last keyframes are required")
        if keyframes[0].get("id") != "first" or keyframes[-1].get("id") != "last":
            raise PipelineError(f"{sid}: keyframes must include both first and last IDs in order (id=first at start, id=last at end)")
        for keyframe in keyframes:
            require_text(keyframe.get("id"), f"{sid}.keyframes[].id")
            require_text(keyframe.get("prompt"), f"{sid}.keyframes[{keyframe.get('id')}].prompt")
    audio = manifest.get("audio", {})
    if not isinstance(audio, dict):
        raise PipelineError("audio must be an object")


def _host_url(config: dict[str, Any]) -> str:
    settings = config.get("comfyui", {})
    base = require_text(settings.get("base_url"), "comfyui.base_url").rstrip("/")
    parsed = urllib.parse.urlparse(base)
    if parsed.scheme not in {"http", "https"} or not parsed.hostname:
        raise PipelineError("comfyui.base_url must be an HTTP(S) URL")
    local_hosts = {"localhost", "127.0.0.1", "::1"}
    if parsed.hostname not in local_hosts and not settings.get("allow_remote_http", False):
        raise PipelineError("Remote ComfyUI is disabled; set allow_remote_http explicitly on a trusted network")
    return base


class ComfyClient:
    def __init__(self, config: dict[str, Any], project_root: Path, timeout: int) -> None:
        self.base_url = _host_url(config)
        self.project_root = project_root
        self.timeout = timeout
        self.poll_interval = float(config.get("comfyui", {}).get("poll_interval_seconds", 2))
        self.job_timeout = int(config.get("comfyui", {}).get("job_timeout_seconds", 10800))
        self.client_id = str(uuid.uuid4())

    def _request(self, path: str, *, data: bytes | None = None, headers: dict[str, str] | None = None) -> bytes:
        request = urllib.request.Request(self.base_url + path, data=data, headers=headers or {})
        try:
            with urllib.request.urlopen(request, timeout=self.timeout) as response:
                return response.read()
        except (urllib.error.URLError, TimeoutError) as exc:
            raise PipelineError(f"ComfyUI request failed at {path}: {exc}") from exc

    def health_check(self) -> None:
        self._request("/system_stats")

    def upload_image(self, path: Path) -> str:
        boundary = "----DINDHybrid" + uuid.uuid4().hex
        filename = path.name.replace('"', "")
        mime = "image/png" if path.suffix.lower() == ".png" else "image/jpeg"
        payload = path.read_bytes()
        body = (
            f"--{boundary}\r\n"
            f'Content-Disposition: form-data; name="image"; filename="{filename}"\r\n'
            f"Content-Type: {mime}\r\n\r\n"
        ).encode("utf-8") + payload + f"\r\n--{boundary}--\r\n".encode("utf-8")
        response = self._request(
            "/upload/image",
            data=body,
            headers={"Content-Type": f"multipart/form-data; boundary={boundary}"},
        )
        try:
            result = json.loads(response.decode("utf-8"))
            name = result.get("name")
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise PipelineError("ComfyUI returned an invalid image-upload response") from exc
        if not isinstance(name, str) or not name:
            raise PipelineError("ComfyUI upload response did not include the staged image name")
        return name

    def _workflow(self, operation: dict[str, Any]) -> dict[str, Any]:
        workflow_path = safe_child(self.project_root, require_text(operation.get("file"), "workflow.file"), must_exist=True)
        graph = read_json(workflow_path)
        if not graph:
            raise PipelineError(f"Workflow graph is empty: {workflow_path}")
        return graph

    def _bind(self, graph: dict[str, Any], operation: dict[str, Any], context: dict[str, Any]) -> dict[str, Any]:
        graph = copy.deepcopy(graph)
        bindings = operation.get("bindings", {})
        if not isinstance(bindings, dict):
            raise PipelineError("Workflow bindings must be an object")
        for name, binding in bindings.items():
            if not isinstance(binding, dict):
                raise PipelineError(f"Workflow binding {name} must be an object")
            node_id = str(binding.get("node", ""))
            input_name = require_text(binding.get("input"), f"bindings.{name}.input")
            source = require_text(binding.get("source"), f"bindings.{name}.source")
            if source not in context:
                if binding.get("required", True):
                    raise PipelineError(f"Workflow binding {name} references missing context value: {source}")
                continue
            value = context[source]
            if value is None:
                if binding.get("required", True):
                    raise PipelineError(f"Workflow binding {name} requires a non-null value")
                continue
            if source in {"reference_image", "first_frame", "last_frame"}:
                local_path = Path(str(value))
                value = self.upload_image(local_path)
            cast = binding.get("cast")
            if cast == "int":
                value = int(value)
            elif cast == "float":
                value = float(value)
            elif cast == "str":
                value = str(value)
            if node_id not in graph or not isinstance(graph[node_id], dict):
                if not binding.get("required", True):
                    continue
                raise PipelineError(f"Workflow {operation.get('file')} has no node {node_id} for binding {name}")
            inputs = graph[node_id].get("inputs")
            if not isinstance(inputs, dict) or input_name not in inputs:
                if not binding.get("required", True):
                    continue
                raise PipelineError(f"Workflow node {node_id} has no input {input_name} for binding {name}")
            inputs[input_name] = value
        return graph

    def _poll(self, prompt_id: str) -> dict[str, Any]:
        deadline = time.monotonic() + self.job_timeout
        while time.monotonic() < deadline:
            raw = self._request("/history/" + urllib.parse.quote(prompt_id, safe=""))
            try:
                history = json.loads(raw.decode("utf-8"))
            except (UnicodeDecodeError, json.JSONDecodeError) as exc:
                raise PipelineError("ComfyUI returned invalid history JSON") from exc
            item = history.get(prompt_id)
            if item and isinstance(item, dict) and item.get("outputs"):
                status = item.get("status", {})
                if isinstance(status, dict) and status.get("status_str") == "error":
                    raise PipelineError(f"ComfyUI job {prompt_id} failed: {status}")
                return item
            time.sleep(self.poll_interval)
        raise PipelineError(f"ComfyUI job {prompt_id} exceeded {self.job_timeout}s timeout")

    def run_operation(self, operation_name: str, context: dict[str, Any], output_dir: Path) -> list[Path]:
        operations = getattr(self, "operations", {})
        operation = operations.get(operation_name)
        if not isinstance(operation, dict):
            raise PipelineError(f"Missing configured ComfyUI operation: {operation_name}")
        graph = self._bind(self._workflow(operation), operation, context)
        payload = json.dumps({"prompt": graph, "client_id": self.client_id}).encode("utf-8")
        raw = self._request("/prompt", data=payload, headers={"Content-Type": "application/json"})
        try:
            submitted = json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise PipelineError("ComfyUI returned an invalid submit response") from exc
        prompt_id = submitted.get("prompt_id")
        if not isinstance(prompt_id, str) or not prompt_id:
            raise PipelineError(f"ComfyUI did not accept operation {operation_name}: {submitted}")
        item = self._poll(prompt_id)
        outputs = item.get("outputs", {})
        node_ids = [str(value) for value in operation.get("output_nodes", [])]
        selected = [(node_id, outputs[node_id]) for node_id in node_ids if node_id in outputs]
        if not selected:
            selected = list(outputs.items())
        output_dir.mkdir(parents=True, exist_ok=True)
        saved: list[Path] = []
        index = 0
        for node_id, node_output in selected:
            if not isinstance(node_output, dict):
                continue
            for output_type in ("images", "gifs", "videos"):
                for entry in node_output.get(output_type, []):
                    if not isinstance(entry, dict):
                        continue
                    filename = Path(str(entry.get("filename", ""))).name
                    if not filename:
                        continue
                    query = urllib.parse.urlencode({
                        "filename": filename,
                        "subfolder": str(entry.get("subfolder", "")),
                        "type": str(entry.get("type", "output")),
                    })
                    data = self._request("/view?" + query)
                    suffix = Path(filename).suffix or (".png" if output_type == "images" else ".mp4")
                    target = output_dir / f"{index:04d}_{node_id}{suffix}"
                    target.write_bytes(data)
                    saved.append(target)
                    index += 1
        if not saved:
            raise PipelineError(f"ComfyUI operation {operation_name} returned no downloadable outputs")
        return saved

    def set_operations(self, operations: dict[str, Any]) -> None:
        self.operations = operations


def run_command(command: list[str], *, label: str) -> None:
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        tail = (result.stderr or result.stdout)[-5000:]
        raise PipelineError(f"{label} failed with exit code {result.returncode}:\n{tail}")


def probe_media(ffprobe: str, path: Path) -> dict[str, Any]:
    command = [
        ffprobe, "-v", "error", "-count_frames", "-show_streams", "-show_format",
        "-of", "json", str(path),
    ]
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        raise PipelineError(f"ffprobe failed for {path}: {result.stderr[-2000:]}")
    try:
        return json.loads(result.stdout)
    except json.JSONDecodeError as exc:
        raise PipelineError(f"ffprobe returned malformed JSON for {path}") from exc


def require_binary(name: str) -> str:
    binary = shutil.which(name)
    if not binary:
        raise PipelineError(f"Required executable not found in PATH: {name}")
    return binary


def image_outputs(paths: list[Path]) -> list[Path]:
    return sorted(path for path in paths if path.suffix.lower() in {".png", ".jpg", ".jpeg", ".webp"})


def video_outputs(paths: list[Path]) -> list[Path]:
    return sorted(path for path in paths if path.suffix.lower() in {".mp4", ".mkv", ".mov", ".webm", ".gif"})


def make_mp4_from_frames(ffmpeg: str, frames: list[Path], destination: Path, fps: int) -> Path:
    frames = sorted(frames)
    if len(frames) < 2:
        raise PipelineError("A frame-animation workflow must return at least two ordered images")
    frame_dir = destination.parent / (destination.stem + "_frames")
    frame_dir.mkdir(parents=True, exist_ok=True)
    for index, frame in enumerate(frames):
        target = frame_dir / f"frame_{index:06d}{frame.suffix.lower()}"
        if frame.resolve() != target.resolve():
            shutil.copy2(frame, target)
    suffix = frames[0].suffix.lower()
    pattern = str(frame_dir / f"frame_%06d{suffix}")
    command = [
        ffmpeg, "-hide_banner", "-y", "-framerate", str(fps),
        "-i", pattern, "-vf", f"fps={fps}", "-an",
        "-c:v", "libx264", "-pix_fmt", "yuv420p", str(destination),
    ]
    run_command(command, label="Frame sequence assembly")
    return destination


def prepare_character_anchors(
    manifest: dict[str, Any], client: ComfyClient, project_root: Path, run_root: Path,
    project_look: str, size: tuple[int, int], fps: int,
) -> dict[str, Path]:
    anchors: dict[str, Path] = {}
    for character in manifest["characters"]:
        cid = character["id"]
        target_dir = run_root / "identity" / cid
        prompt = (
            "Create one clean production character model sheet, not a collage of unrelated people. "
            "Show consistent front, side and back turnaround views plus a neutral face close-up. "
            "Preserve identical anatomy, face, hair, outfit, silhouette and palette in all views. "
            + character["identity_prompt"] + " VISUAL BIBLE: " + project_look
        )
        context = {
            "prompt": prompt,
            "negative_prompt": character.get("negative_prompt", manifest.get("negative_prompt", "")),
            "seed": int(character.get("seed", manifest["project"].get("seed", 1))),
            "width": size[0],
            "height": size[1],
            "fps": fps,
            "frame_count": 1,
            "reference_image": None,
            "first_frame": None,
            "last_frame": None,
        }
        outputs = client.run_operation("character_sheet", context, target_dir / "provider")
        images = image_outputs(outputs)
        if not images:
            raise PipelineError(f"Character sheet workflow for {cid} did not return an image")
        target_dir.mkdir(parents=True, exist_ok=True)
        anchor = target_dir / f"character_model_sheet{images[0].suffix.lower()}"
        shutil.copy2(images[0], anchor)
        anchors[cid] = anchor
    return anchors


def prepare_shot_keyframes(
    shot: dict[str, Any], character_anchors: dict[str, Path], client: ComfyClient,
    manifest: dict[str, Any], run_root: Path, size: tuple[int, int], fps: int,
) -> dict[str, Path]:
    shot_dir = run_root / "shots" / shot["id"]
    anchor = character_anchors[shot["character_ids"][0]]
    anchors_text = " ".join(
        next(character["identity_prompt"] for character in manifest["characters"] if character["id"] == cid)
        for cid in shot["character_ids"]
    )
    positive_base = "PROJECT LOOK: " + manifest["project"].get("visual_bible", "") + ". CHARACTER LOCK: " + anchors_text
    negative = shot.get("negative_prompt", manifest.get("negative_prompt", ""))
    result: dict[str, Path] = {}
    for index, keyframe in enumerate(shot["keyframes"]):
        prompt = (
            positive_base + ". SCENE: " + shot.get("scene_prompt", "") +
            ". SHOT: " + shot.get("prompt", "") +
            ". KEYFRAME PHASE: " + keyframe["id"] + " / " + keyframe["prompt"] +
            ". CAMERA: " + shot.get("camera_prompt", "") +
            ". LIGHT: " + shot.get("lighting_prompt", "") +
            ". Preserve exact character identity, costume and screen direction."
        )
        context = {
            "prompt": prompt,
            "negative_prompt": negative,
            "seed": int(shot.get("seed", manifest["project"].get("seed", 1))) + index,
            "width": size[0],
            "height": size[1],
            "fps": fps,
            "frame_count": 1,
            "reference_image": str(anchor),
            "first_frame": None,
            "last_frame": None,
        }
        outputs = client.run_operation("keyframe", context, shot_dir / "keyframes" / keyframe["id"] / "provider")
        images = image_outputs(outputs)
        if not images:
            raise PipelineError(f"{shot['id']}/{keyframe['id']} returned no keyframe image")
        target = shot_dir / "keyframes" / f"{keyframe['id']}{images[0].suffix.lower()}"
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(images[0], target)
        result[keyframe["id"]] = target
    return result


def generate_shot_media(
    shot: dict[str, Any], keyframes: dict[str, Path], character_anchors: dict[str, Path],
    client: ComfyClient, manifest: dict[str, Any], run_root: Path, size: tuple[int, int], fps: int,
    ffmpeg: str,
) -> Path:
    shot_dir = run_root / "shots" / shot["id"]
    anchor = character_anchors[shot["character_ids"][0]]
    operation = "animation" if shot["render_mode"] == "handdrawn_keyframes" else "video_i2v"
    context = {
        "prompt": (
            manifest["project"].get("visual_bible", "") + ". " +
            shot.get("prompt", "") + ". Maintain the attached character identity and exact first/last poses. " +
            shot.get("motion_prompt", "")
        ),
        "negative_prompt": shot.get("negative_prompt", manifest.get("negative_prompt", "")),
        "seed": int(shot.get("seed", manifest["project"].get("seed", 1))),
        "width": size[0],
        "height": size[1],
        "fps": 12 if shot["render_mode"] == "handdrawn_keyframes" else fps,
        "frame_count": max(2, round(int(shot["duration_frames"]) * (12 / fps))) if shot["render_mode"] == "handdrawn_keyframes" else int(shot["duration_frames"]),
        "reference_image": str(anchor),
        "first_frame": str(keyframes["first"]),
        "last_frame": str(keyframes["last"]),
    }
    intermediate = [entry["id"] for entry in shot["keyframes"] if entry["id"] not in {"first", "last"}]
    for index, keyframe_id in enumerate(intermediate, start=1):
        context[f"phase_frame_{index}"] = str(keyframes[keyframe_id])
    outputs = client.run_operation(operation, context, shot_dir / "motion" / "provider")
    videos = video_outputs(outputs)
    destination = shot_dir / "raw_motion.mp4"
    if videos:
        source = videos[0]
        if source.suffix.lower() == ".mp4":
            shutil.copy2(source, destination)
        else:
            run_command([ffmpeg, "-hide_banner", "-y", "-i", str(source), "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p", str(destination)], label=f"Convert {shot['id']} provider clip")
        return destination
    frames = image_outputs(outputs)
    if frames:
        return make_mp4_from_frames(ffmpeg, frames, destination, 12 if shot["render_mode"] == "handdrawn_keyframes" else fps)
    raise PipelineError(f"{shot['id']} motion workflow returned neither a video nor a frame sequence")


def _video_filter(config: dict[str, Any], lut_path: Path | None, fps: int, width: int, height: int) -> str:
    filters = [
        f"scale={width}:{height}:force_original_aspect_ratio=decrease",
        f"pad={width}:{height}:(ow-iw)/2:(oh-ih)/2",
        "setsar=1",
    ]
    finishing = config.get("finishing", {})
    if finishing.get("deflicker", True):
        filters.append(f"deflicker=mode=pm:size={int(finishing.get('deflicker_size', 5))}")
    if finishing.get("minterpolate", False):
        filters.append(f"minterpolate=fps={fps}:mi_mode=mci:mc_mode=aobmc:me_mode=bidir:vsbmc=1")
    else:
        filters.append(f"fps={fps}")
    if lut_path:
        filters.append(f"lut3d=file='{str(lut_path).replace(chr(39), chr(92) + chr(39))}'")
    if finishing.get("eq"):
        eq = finishing["eq"]
        filters.append(
            "eq=contrast={}:saturation={}:brightness={}".format(
                float(eq.get("contrast", 1.0)), float(eq.get("saturation", 1.0)), float(eq.get("brightness", 0.0))
            )
        )
    if finishing.get("vignette", False):
        filters.append("vignette=PI/5")
    if finishing.get("grain", False):
        filters.append("noise=alls=2:allf=t")
    return ",".join(filters)


def composite_and_normalize_shot(
    ffmpeg: str, source: Path, destination: Path, shot: dict[str, Any],
    config: dict[str, Any], project_root: Path, fps: int, width: int, height: int,
    lut_path: Path | None,
) -> Path:
    overlays = shot.get("overlays", [])
    target_frames = int(shot["duration_frames"])
    conform = f",trim=end_frame={target_frames},setpts=PTS-STARTPTS"
    command = [ffmpeg, "-hide_banner", "-y", "-i", str(source)]
    graph: list[str] = []
    base = "[0:v]"
    if overlays:
        current = "base0"
        graph.append(base + _video_filter(config, lut_path, fps, width, height) + f"[{current}]")
        for index, overlay in enumerate(overlays, start=1):
            image_path = safe_child(project_root, require_text(overlay.get("path"), "overlay.path"), must_exist=True)
            x, y = int(overlay.get("x", 0)), int(overlay.get("y", 0))
            command.extend(["-loop", "1", "-framerate", str(fps), "-i", str(image_path)])
            next_label = f"base{index}"
            graph.append(f"[{index}:v]format=rgba[ov{index}]")
            graph.append(f"[{current}][ov{index}]overlay={x}:{y}:format=auto:shortest=1[{next_label}]")
            current = next_label
        graph.append(f"[{current}]{conform}[conformed]")
        command.extend(["-filter_complex", ";".join(graph), "-map", "[conformed]"])
    else:
        command.extend(["-vf", _video_filter(config, lut_path, fps, width, height) + conform, "-map", "0:v:0"])
    command.extend([
        "-an", "-c:v", "libx264", "-preset", str(config.get("ffmpeg", {}).get("preset", "medium")),
        "-crf", str(int(config.get("ffmpeg", {}).get("crf", 18))),
        "-pix_fmt", "yuv420p", "-r", str(fps), "-frames:v", str(target_frames),
        "-movflags", "+faststart", str(destination),
    ])
    destination.parent.mkdir(parents=True, exist_ok=True)
    run_command(command, label=f"Temporal finishing/composite for {shot['id']}")
    return destination


def mix_audio(ffmpeg: str, sources: list[tuple[Path, float, int]], destination: Path) -> Path:
    if not sources:
        raise PipelineError("No audio source supplied; DIND will not invent a silent soundtrack")
    command = [ffmpeg, "-hide_banner", "-y"]
    for path, _, _ in sources:
        command.extend(["-i", str(path)])
    if len(sources) == 1:
        graph = "[0:a]volume={:.4f},aresample=48000,aformat=channel_layouts=stereo[a]".format(sources[0][1])
    else:
        entries = []
        labels = []
        for index, (_, gain, delay_ms) in enumerate(sources):
            label = f"a{index}"
            delay = max(0, int(delay_ms))
            entries.append(f"[{index}:a]volume={float(gain):.4f},adelay={delay}|{delay},aresample=48000,aformat=channel_layouts=stereo[{label}]")
            labels.append(f"[{label}]")
        graph = ";".join(entries) + ";" + "".join(labels) + f"amix=inputs={len(sources)}:duration=longest:dropout_transition=2:normalize=0,alimiter=limit=0.95,aresample=48000[a]"
    command.extend([
        "-filter_complex", graph, "-map", "[a]", "-c:a", "pcm_s24le",
        "-ar", "48000", "-ac", "2", str(destination),
    ])
    destination.parent.mkdir(parents=True, exist_ok=True)
    run_command(command, label="VentuSample audio mix")
    return destination


def mux_master(
    ffmpeg: str, ffprobe: str, clips: list[Path], audio_mix: Path,
    output: Path, mp3: Path, fps: int, width: int, height: int, expected_frames: int,
) -> dict[str, Any]:
    if not clips:
        raise PipelineError("No finished shot clips to assemble")
    command = [ffmpeg, "-hide_banner", "-y"]
    for clip in clips:
        command.extend(["-i", str(clip)])
    audio_index = len(clips)
    command.extend(["-i", str(audio_mix)])
    video_inputs = "".join(f"[{i}:v]" for i in range(len(clips)))
    graph = f"{video_inputs}concat=n={len(clips)}:v=1:a=0[v]"
    command.extend([
        "-filter_complex", graph, "-map", "[v]", "-map", f"{audio_index}:a:0",
        "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p",
        "-r", str(fps), "-c:a", "aac", "-b:a", "320k", "-ar", "48000",
        "-movflags", "+faststart", "-shortest", str(output),
    ])
    output.parent.mkdir(parents=True, exist_ok=True)
    run_command(command, label="Final MP4 assembly")
    run_command([
        ffmpeg, "-hide_banner", "-y", "-i", str(audio_mix), "-map", "0:a:0",
        "-c:a", "libmp3lame", "-b:a", "320k", "-ar", "48000", "-ac", "2", str(mp3),
    ], label="MP3 sidecar export")

    run_command([ffmpeg, "-v", "error", "-i", str(output), "-f", "null", "-"], label="MP4 decode QC")
    run_command([ffmpeg, "-v", "error", "-i", str(mp3), "-f", "null", "-"], label="MP3 decode QC")
    report = probe_media(ffprobe, output)
    streams = report.get("streams", [])
    video = next((s for s in streams if s.get("codec_type") == "video"), None)
    audio = next((s for s in streams if s.get("codec_type") == "audio"), None)
    if not video or not audio:
        raise PipelineError("Final MP4 must contain both video and audio streams")
    if video.get("codec_name") != "h264" or audio.get("codec_name") != "aac":
        raise PipelineError("Final MP4 must contain H.264 video and AAC audio")
    if int(video.get("width", 0)) != width or int(video.get("height", 0)) != height:
        raise PipelineError("Final MP4 dimensions do not match the project contract")
    if str(video.get("r_frame_rate", "")) != f"{fps}/1":
        raise PipelineError(f"Final MP4 frame rate mismatch: {video.get('r_frame_rate')}")
    if int(audio.get("sample_rate", 0)) != 48000:
        raise PipelineError("Final audio sample rate must be 48 kHz")
    if int(audio.get("channels", 0)) != 2:
        raise PipelineError("Final audio must be stereo")
    decoded_frames = video.get("nb_read_frames", 0)
    try:
        decoded_frames = int(decoded_frames)
    except (TypeError, ValueError):
        decoded_frames = 0
    if decoded_frames < expected_frames - max(2, int(fps * 0.15)):
        raise PipelineError("Final MP4 has fewer decoded frames than the edit plan")
    mp3_report = probe_media(ffprobe, mp3)
    mp3_audio = next((s for s in mp3_report.get("streams", []) if s.get("codec_type") == "audio"), None)
    if not mp3_audio or mp3_audio.get("codec_name") != "mp3":
        raise PipelineError("MP3 sidecar does not contain an MP3 audio stream")
    if int(mp3_audio.get("sample_rate", 0)) != 48000 or int(mp3_audio.get("channels", 0)) != 2:
        raise PipelineError("MP3 sidecar must be 48 kHz stereo")
    return {"mp4": report, "mp3": mp3_report, "expected_frames": expected_frames}


def build_audio_sources(manifest: dict[str, Any], config: dict[str, Any], project_root: Path) -> list[tuple[Path, float, int]]:
    audio = manifest.get("audio", {})
    tracks = audio.get("tracks")
    if tracks is None:
        default = config.get("audio", {}).get("ventusample_premix")
        if not default:
            raise PipelineError("Configure audio.ventusample_premix or provide audio.tracks")
        tracks = [{"path": default, "gain": 1.0, "delay_ms": 0, "owner": "VentuSample"}]
    sources = []
    for track in tracks:
        if not isinstance(track, dict):
            raise PipelineError("Each audio track must be an object")
        path = safe_child(project_root, require_text(track.get("path"), "audio.tracks[].path"), must_exist=True)
        sources.append((path, float(track.get("gain", 1.0)), int(track.get("delay_ms", 0))))
    return sources


def verify_config(config: dict[str, Any], project_root: Path) -> tuple[ComfyClient, str, str, Path | None]:
    if config.get("schema") != "dind.hybrid_host_config.v1":
        raise PipelineError("Unsupported host config schema")
    ffmpeg = require_binary(config.get("ffmpeg", {}).get("binary", "ffmpeg"))
    ffprobe = require_binary(config.get("ffmpeg", {}).get("ffprobe", "ffprobe"))
    operations = config.get("operations")
    required_ops = {"character_sheet", "keyframe", "animation", "video_i2v"}
    if not isinstance(operations, dict) or not required_ops.issubset(operations):
        raise PipelineError("Config must define character_sheet, keyframe, animation and video_i2v operations")
    client = ComfyClient(config, project_root, int(config.get("comfyui", {}).get("request_timeout_seconds", 60)))
    client.set_operations(operations)
    for name, operation in operations.items():
        graph_path = safe_child(project_root, require_text(operation.get("file"), f"operations.{name}.file"), must_exist=True)
        graph = read_json(graph_path)
        for node_id in operation.get("output_nodes", []):
            if str(node_id) not in graph:
                raise PipelineError(f"{name} output node {node_id} is absent from {graph_path}")
        for binding in operation.get("bindings", {}).values():
            node_id = str(binding.get("node", ""))
            input_name = binding.get("input")
            valid = node_id in graph and input_name in graph[node_id].get("inputs", {})
            if not valid and binding.get("required", True):
                raise PipelineError(f"{name} has an invalid binding to node={node_id}, input={input_name}")
    lut = config.get("finishing", {}).get("lut_file")
    lut_path = safe_child(project_root, lut, must_exist=True) if lut else None
    return client, ffmpeg, ffprobe, lut_path


def execute(manifest: dict[str, Any], config: dict[str, Any], project_root: Path, run_root: Path) -> dict[str, Any]:
    validate_manifest(manifest)
    client, ffmpeg, ffprobe, lut_path = verify_config(config, project_root)
    project = manifest["project"]
    output = config.get("output", {})
    width, height, fps = int(output.get("width", project["width"])), int(output.get("height", project["height"])), int(output.get("fps", project["fps"]))
    if (width, height, fps) != (int(project["width"]), int(project["height"]), int(project["fps"])):
        raise PipelineError("Host output dimensions/fps must match the Reaper-authored project")
    client.health_check()
    run_root.mkdir(parents=True, exist_ok=True)
    anchors = prepare_character_anchors(manifest, client, project_root, run_root, project.get("visual_bible", ""), (width, height), fps)

    finished_clips: list[Path] = []
    expected_frames = 0
    for shot in manifest["shots"]:
        keyframes = prepare_shot_keyframes(shot, anchors, client, manifest, run_root, (width, height), fps)
        raw = generate_shot_media(shot, keyframes, anchors, client, manifest, run_root, (width, height), fps, ffmpeg)
        finished = run_root / "shots" / shot["id"] / "finished.mp4"
        composite_and_normalize_shot(ffmpeg, raw, finished, shot, config, project_root, fps, width, height, lut_path)
        finished_clips.append(finished)
        expected_frames += int(shot["duration_frames"])

    audio_sources = build_audio_sources(manifest, config, project_root)
    audio_mix = run_root / "audio" / "master_mix.wav"
    mix_audio(ffmpeg, audio_sources, audio_mix)
    deliveries = run_root / "deliveries"
    mp4 = deliveries / "hybrid_anime.mp4"
    mp3 = deliveries / "hybrid_anime.mp3"
    qc = mux_master(ffmpeg, ffprobe, finished_clips, audio_mix, mp4, mp3, fps, width, height, expected_frames)

    artifacts: dict[str, Any] = {}
    for cid, path in anchors.items():
        artifacts[f"identity/{cid}/model_sheet"] = {"path": str(path.relative_to(run_root)), "sha256": sha256_file(path)}
    for shot in manifest["shots"]:
        for keyframe in shot["keyframes"]:
            path = run_root / "shots" / shot["id"] / "keyframes" / f"{keyframe['id']}.png"
            if not path.exists():
                matches = list(path.parent.glob(keyframe["id"] + ".*"))
                if matches:
                    path = matches[0]
            if path.exists():
                artifacts[f"shots/{shot['id']}/keyframes/{keyframe['id']}"] = {"path": str(path.relative_to(run_root)), "sha256": sha256_file(path)}
    for shot, clip in zip(manifest["shots"], finished_clips):
        artifacts[f"shots/{shot['id']}/finished.mp4"] = {
            "path": str(clip.relative_to(run_root)), "sha256": sha256_file(clip), "bytes": clip.stat().st_size
        }
    for path in (mp4, mp3, audio_mix):
        artifacts[path.name] = {"path": str(path.relative_to(run_root)), "sha256": sha256_file(path), "bytes": path.stat().st_size}

    workflow_provenance = {}
    for name, operation in client.operations.items():
        workflow_path = safe_child(project_root, operation["file"], must_exist=True)
        workflow_provenance[name] = {
            "path": operation["file"],
            "sha256": sha256_file(workflow_path),
            "output_nodes": operation.get("output_nodes", []),
        }

    provenance = {
        "schema": "dind.hybrid_run_manifest.v1",
        "project_id": project["project_id"],
        "project_title": project["title"],
        "status": "TECHNICAL_QC_PASSED_PERCEPTUAL_REVIEW_REQUIRED",
        "pipeline": "image_first_hybrid_anime_v1",
        "model_revision": config.get("model_revision", "operator-configured"),
        "workflow_graphs": workflow_provenance,
        "fps": fps,
        "width": width,
        "height": height,
        "character_ids": [c["id"] for c in manifest["characters"]],
        "shots": [{"id": s["id"], "render_mode": s["render_mode"], "seed": s.get("seed")} for s in manifest["shots"]],
        "qc": qc,
        "artifacts": artifacts,
        "limitations": [
            "Identity and anatomy continuity still require perceptual review or a configured vision-QC model.",
            "Deflicker and configured LUT/FFmpeg filters are technical finishing, not a claim of full ACES/OCIO mastering.",
            "Provider output quality depends on the pinned ComfyUI API workflow and local model weights.",
        ],
    }
    write_json(deliveries / "run_manifest.json", provenance)
    write_json(deliveries / "qc_report.json", {"schema": "dind.hybrid_qc.v1", "status": "TECHNICAL_PASS", "details": qc})
    return provenance


def dry_run(manifest: dict[str, Any], config: dict[str, Any], project_root: Path) -> dict[str, Any]:
    validate_manifest(manifest)
    client, ffmpeg, ffprobe, lut_path = verify_config(config, project_root)
    sources = build_audio_sources(manifest, config, project_root)
    project = manifest["project"]
    return {
        "schema": "dind.hybrid_dry_run.v1",
        "status": "READY_FOR_EXPLICIT_APPROVAL",
        "pipeline": ["identity_model_sheets", "first_last_keyframes", "hybrid_motion", "temporal_finishing", "compositing", "audio_mix", "mp4_mp3_master", "technical_qc"],
        "project_id": project["project_id"],
        "shots": [{"id": s["id"], "mode": s["render_mode"], "keyframes": len(s["keyframes"]), "duration_frames": s["duration_frames"]} for s in manifest["shots"]],
        "audio_sources": [str(path) for path, _, _ in sources],
        "workflow_operations": sorted(client.operations),
        "ffmpeg": ffmpeg,
        "ffprobe": ffprobe,
        "lut": str(lut_path) if lut_path else None,
        "inference_submitted": False,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", required=True, help="JSON emitted by the Reaper .rpr request")
    parser.add_argument("--config", required=True, help="Local-only hybrid host configuration")
    parser.add_argument("--dry-run", action="store_true", help="Validate paths/contracts/workflow bindings without inference")
    parser.add_argument("--approve", action="store_true", help="Explicitly authorize local GPU inference and media writes")
    parser.add_argument("--run-id", default=None, help="Optional stable run folder name")
    args = parser.parse_args()
    if args.dry_run == args.approve:
        parser.error("Choose exactly one of --dry-run or --approve")

    manifest_path = Path(args.manifest).resolve()
    config_path = Path(args.config).resolve()
    manifest = read_json(manifest_path)
    config = read_json(config_path)
    project_root = Path(config.get("project_root", "")).expanduser().resolve()
    if not project_root.is_dir():
        raise PipelineError(f"Configured project_root does not exist: {project_root}")

    if args.dry_run:
        print(json.dumps(dry_run(manifest, config, project_root), ensure_ascii=False, indent=2))
        return 0

    run_id = args.run_id or time.strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:8]
    if not re.fullmatch(r"[A-Za-z0-9._-]{1,80}", run_id):
        raise PipelineError("run-id may contain only letters, numbers, dot, underscore and hyphen")
    run_root = safe_child(project_root, Path("runs") / run_id)
    if run_root.exists():
        raise PipelineError(f"Run folder already exists; refusing to overwrite: {run_root}")
    result = execute(manifest, config, project_root, run_root)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except PipelineError as exc:
        print(f"DIND HYBRID PIPELINE ERROR: {exc}", file=sys.stderr)
        raise SystemExit(2)
