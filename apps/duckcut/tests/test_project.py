import json
import tempfile
import unittest
from pathlib import Path

from duckcut.model import (
    DEFAULT_PROJECT,
    ProjectError,
    add_track,
    new_project,
    split_clip,
    validate_project,
)
from duckcut.project_store import load_project, save_project


def sample_project():
    project = json.loads(json.dumps(DEFAULT_PROJECT))
    project["name"] = "Weekend film"
    project["tracks"][0]["clips"].append({
        "id": "clip-1", "kind": "video", "path": "/media/shot.mp4",
        "position": 0.0, "source_in": 2.0, "source_out": 12.0,
        "volume_db": 0.0, "fade_in": 0.5, "fade_out": 0.5,
        "title": "", "effects": [], "has_audio": True,
    })
    return project


class ProjectModelTests(unittest.TestCase):
    def test_valid_project_is_normalized_without_mutating_input(self):
        source = sample_project()
        result = validate_project(source)
        self.assertEqual(result["name"], "Weekend film")
        self.assertEqual(source["tracks"][0]["clips"][0]["path"], "/media/shot.mp4")

    def test_rejects_odd_video_dimensions(self):
        project = sample_project()
        project["profile"]["width"] = 1919
        with self.assertRaises(ProjectError):
            validate_project(project)

    def test_rejects_pathless_or_negative_duration_clip(self):
        project = sample_project()
        project["tracks"][0]["clips"][0]["source_out"] = 1.0
        with self.assertRaises(ProjectError):
            validate_project(project)

    def test_split_preserves_source_ranges_and_timeline_position(self):
        project = validate_project(sample_project())
        result = split_clip(project, "video-1", "clip-1", 4.0)
        clips = result["tracks"][0]["clips"]
        self.assertEqual(len(clips), 2)
        self.assertEqual((clips[0]["source_in"], clips[0]["source_out"]), (2.0, 6.0))
        self.assertEqual((clips[1]["source_in"], clips[1]["source_out"]), (6.0, 12.0))
        self.assertEqual(clips[1]["position"], 4.0)
        self.assertEqual(clips[1]["id"], "clip-1-part-2")

    def test_split_rejects_existing_reaper_compatible_id(self):
        project = sample_project()
        duplicate = dict(project["tracks"][0]["clips"][0])
        duplicate["id"] = "clip-1-part-2"
        project["tracks"][0]["clips"].append(duplicate)
        checked = validate_project(project)
        with self.assertRaises(ProjectError):
            split_clip(checked, "video-1", "clip-1", 4.0)

    def test_split_rejects_cut_outside_clip(self):
        with self.assertRaises(ProjectError):
            split_clip(validate_project(sample_project()), "video-1", "clip-1", 0.0)

    def test_add_track_uses_a_unique_reaper_compatible_identity(self):
        project = add_track(new_project(), "video")
        self.assertEqual(project["tracks"][-1]["id"], "video-3")
        self.assertEqual(project["tracks"][-1]["name"], "Видео 3")

    def test_add_track_respects_project_limit_and_kind(self):
        project = new_project()
        for _ in range(4):
            project = add_track(project, "audio")
        with self.assertRaises(ProjectError):
            add_track(project, "video")
        with self.assertRaises(ProjectError):
            add_track(new_project(), "midi")


class ProjectStoreTests(unittest.TestCase):
    def test_round_trip_uses_one_data_only_rpr_declaration(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "weekend.duckcut.rpr"
            project = sample_project()
            save_project(path, project)
            loaded = load_project(path)
            self.assertEqual(loaded, validate_project(project))
            source = path.read_text(encoding="utf-8")
            self.assertIn("make DUCKCUT_PROJECT_JSON :=", source)
            self.assertNotIn("import ", source)

    def test_rejects_executable_statements_in_project_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "hostile.rpr"
            save_project(path, sample_project())
            path.write_text(path.read_text(encoding="utf-8") + '\nemit "run me"\n', encoding="utf-8")
            with self.assertRaises(ProjectError):
                load_project(path)

    def test_rejects_oversized_project_file(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "large.rpr"
            path.write_text("#" + ("x" * (16 * 1024 * 1024)), encoding="utf-8")
            with self.assertRaises(ProjectError):
                load_project(path)


if __name__ == "__main__":
    unittest.main()
