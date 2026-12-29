from __future__ import annotations

import sys
import unittest
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from dind_core import frames_to_seconds, seconds_to_frames, validate_project


def sample_project() -> dict:
    return {
        "schema": "dind.project.v1",
        "version": "1.0.0",
        "project": {
            "id": "test-project",
            "name": "Test",
            "width": 1920,
            "height": 1080,
            "fps": {"numerator": 24000, "denominator": 1001},
            "duration_frames": 240,
        },
        "assets": [{"id": "asset-1", "name": "plate.png", "kind": "image"}],
        "tracks": [{
            "id": "track-1",
            "name": "V1",
            "kind": "video",
            "clips": [{
                "id": "clip-1",
                "media_id": "asset-1",
                "start_frame": 0,
                "duration_frames": 48,
                "keyframes": [{"frame": 0, "opacity": 1.0}],
            }],
        }],
    }


class TimebaseTests(unittest.TestCase):
    def test_24fps_frame_is_exact(self) -> None:
        self.assertEqual(frames_to_seconds(24, 24), Fraction(1, 1))

    def test_fractional_rate_is_exact(self) -> None:
        self.assertEqual(frames_to_seconds(24000, 24000, 1001), Fraction(1001, 1))

    def test_seconds_round_half_up(self) -> None:
        self.assertEqual(seconds_to_frames("0.5", 24), 12)
        self.assertEqual(seconds_to_frames("0.020833333333333333", 24), 1)

    def test_invalid_rate_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            frames_to_seconds(10, 0)


class ProjectValidationTests(unittest.TestCase):
    def test_valid_project(self) -> None:
        self.assertEqual(validate_project(sample_project()), [])

    def test_missing_asset_reference_is_rejected(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["media_id"] = "missing"
        self.assertTrue(any("unknown asset" in error for error in validate_project(project)))

    def test_duplicate_track_id_is_rejected(self) -> None:
        project = sample_project()
        project["tracks"].append({"id": "track-1", "kind": "video", "clips": []})
        self.assertTrue(any("duplicate track id" in error for error in validate_project(project)))

    def test_opacity_is_bounded(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["keyframes"][0]["opacity"] = 1.5
        self.assertTrue(any("opacity" in error for error in validate_project(project)))


if __name__ == "__main__":
    unittest.main()
