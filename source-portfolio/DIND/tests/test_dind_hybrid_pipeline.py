from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from tools.dind_hybrid_pipeline import (
    ComfyClient,
    PipelineError,
    _video_filter,
    build_audio_sources,
    image_outputs,
    safe_child,
    validate_manifest,
)


def sample_manifest():
    return {
        "schema": "dind.hybrid_anime_request.v1",
        "project": {
            "project_id": "test-project",
            "title": "Test Hybrid Anime",
            "fps": 24,
            "width": 1280,
            "height": 720,
            "seed": 1,
            "visual_bible": "hand-drawn anime",
        },
        "characters": [{
            "id": "hero",
            "identity_prompt": "fixed face, hair and costume",
            "invariants": ["red scarf"],
        }],
        "shots": [{
            "id": "shot-01",
            "render_mode": "handdrawn_keyframes",
            "duration_frames": 48,
            "character_ids": ["hero"],
            "keyframes": [
                {"id": "first", "prompt": "neutral pose"},
                {"id": "last", "prompt": "jump pose"},
            ],
        }],
        "audio": {"tracks": [{"path": "audio/master.wav"}]},
    }


class HybridPipelineTests(unittest.TestCase):
    def test_valid_manifest_accepts_hybrid_animation_route(self):
        validate_manifest(sample_manifest())

    def test_manifest_rejects_unknown_character_reference(self):
        manifest = sample_manifest()
        manifest["shots"][0]["character_ids"] = ["missing"]
        with self.assertRaisesRegex(PipelineError, "unknown character"):
            validate_manifest(manifest)

    def test_manifest_rejects_missing_first_or_last_keyframe(self):
        manifest = sample_manifest()
        manifest["shots"][0]["keyframes"][0]["id"] = "opening"
        with self.assertRaisesRegex(PipelineError, "first and last"):
            validate_manifest(manifest)

    def test_manifest_rejects_invalid_motion_mode(self):
        manifest = sample_manifest()
        manifest["shots"][0]["render_mode"] = "text_to_video_only"
        with self.assertRaisesRegex(PipelineError, "render_mode"):
            validate_manifest(manifest)

    def test_safe_child_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with self.assertRaises(PipelineError):
                safe_child(root, "../outside.wav")

    def test_audio_paths_are_resolved_inside_project_root(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            audio = root / "audio" / "master.wav"
            audio.parent.mkdir()
            audio.write_bytes(b"wav")
            sources = build_audio_sources(sample_manifest(), {}, root)
            self.assertEqual(sources[0][0], audio.resolve())
            self.assertEqual(sources[0][1:], (1.0, 0))

    def test_audio_path_must_exist(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(PipelineError, "does not exist"):
                build_audio_sources(sample_manifest(), {}, Path(directory))

    def test_comfy_binding_writes_only_declared_node_input(self):
        client = ComfyClient.__new__(ComfyClient)
        graph = {"6": {"inputs": {"text": "old", "clip": ["1", 0]}}}
        operation = {
            "file": "test.json",
            "bindings": {
                "positive_prompt": {"node": "6", "input": "text", "source": "prompt"}
            },
        }
        bound = client._bind(graph, operation, {"prompt": "new prompt"})
        self.assertEqual(bound["6"]["inputs"]["text"], "new prompt")
        self.assertEqual(graph["6"]["inputs"]["text"], "old")
        self.assertEqual(bound["6"]["inputs"]["clip"], ["1", 0])

    def test_comfy_binding_fails_closed_for_missing_context(self):
        client = ComfyClient.__new__(ComfyClient)
        graph = {"6": {"inputs": {"text": "old"}}}
        operation = {
            "file": "test.json",
            "bindings": {
                "prompt": {"node": "6", "input": "text", "source": "prompt"}
            },
        }
        with self.assertRaisesRegex(PipelineError, "missing context"):
            client._bind(graph, operation, {})

    def test_video_filter_includes_temporal_and_glue_layers(self):
        chain = _video_filter({
            "finishing": {
                "deflicker": True,
                "minterpolate": False,
                "eq": {"contrast": 1.04, "saturation": 1.08, "brightness": -0.01},
                "vignette": True,
                "grain": True,
            }
        }, None, 24, 1280, 720)
        self.assertIn("deflicker", chain)
        self.assertIn("fps=24", chain)
        self.assertIn("vignette", chain)
        self.assertIn("noise=alls=2", chain)

    def test_image_outputs_filter_only_still_images(self):
        values = [Path("a.png"), Path("b.mp4"), Path("c.webp")]
        self.assertEqual(image_outputs(values), [Path("a.png"), Path("c.webp")])


if __name__ == "__main__":
    unittest.main()
