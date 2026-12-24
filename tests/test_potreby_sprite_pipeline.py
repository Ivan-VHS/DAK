from __future__ import annotations

import importlib.util
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "apps" / "potreby" / "tools" / "build_sprite_assets.py"
MANIFEST = ROOT / "apps" / "potreby" / "visual" / "sprite-source.v1.json"

spec = importlib.util.spec_from_file_location("potreby_sprite_pipeline", TOOL)
pipeline = importlib.util.module_from_spec(spec)
assert spec.loader is not None
sys.modules[spec.name] = pipeline
spec.loader.exec_module(pipeline)


class PotrebySpritePipelineTests(unittest.TestCase):
    def test_missing_approved_art_is_a_blocked_state_not_a_placeholder(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "output"
            report = pipeline.run(MANIFEST, ROOT, output)
            self.assertEqual(report["status"], "blocked")
            self.assertEqual(report["exported_frames"], 0)
            self.assertEqual(report["atlas_pages"], 0)
            self.assertFalse(report["release_ready"])
            self.assertTrue((output / "pipeline-report.v1.json").is_file())

    def test_retired_or_unregistered_fighter_cannot_be_bound(self) -> None:
        data = pipeline.read_json(MANIFEST)
        data["fighter_roster"][0]["id"] = "retired-character"
        with tempfile.TemporaryDirectory() as temporary:
            temp_manifest = Path(temporary) / "manifest.json"
            temp_manifest.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "active roster mismatch"):
                pipeline.run(temp_manifest, ROOT, Path(temporary) / "output")

    def test_required_states_are_exact_and_stable(self) -> None:
        data = pipeline.read_json(MANIFEST)
        self.assertEqual(data["required_animation_states"], list(pipeline.STATES))
        self.assertEqual(
            [(entry["id"], entry["fighter_id"]) for entry in data["fighter_roster"]],
            list(pipeline.FIGHTERS),
        )


if __name__ == "__main__":
    unittest.main()
