import json
import tempfile
import unittest
from pathlib import Path

from duckcut.media_engine import MediaEngineError, build_ffmpeg_command, escape_drawtext, probe_media
from test_project import sample_project


class MediaEngineTests(unittest.TestCase):
    def test_drawtext_escapes_filter_delimiters_and_line_breaks(self):
        escaped = escape_drawtext("A:B, C'[D];\nnext")
        self.assertNotIn(";", escaped.replace("\\;", ""))
        self.assertIn("\\:", escaped)
        self.assertIn("\\,", escaped)
        self.assertIn("\\n", escaped)

    def test_command_uses_argument_vector_and_composes_video_audio_tracks(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "source file.mp4"
            source.write_bytes(b"media")
            project = sample_project()
            project["tracks"][0]["clips"][0]["path"] = str(source)
            project["tracks"][0]["clips"][0]["title"] = "Title: one, two"
            project["tracks"][2]["clips"].append({"id": "music-1", "kind": "audio", "path": str(source), "position": 1.0, "source_in": 0.0, "source_out": 3.0, "volume_db": -6.0, "fade_in": 0.25, "fade_out": 0.25, "title": "", "effects": [], "has_audio": True})
            infos = {"clip-1": {"has_video": True, "has_audio": True}, "music-1": {"has_video": False, "has_audio": True}}
            command = build_ffmpeg_command(project, "ffmpeg-test", str(Path(directory) / "out.mp4"), infos)
            self.assertEqual(command[0], "ffmpeg-test")
            self.assertIn(str(source), command)
            self.assertIn("-filter_complex", command)
            graph = command[command.index("-filter_complex") + 1]
            self.assertIn("overlay=", graph)
            self.assertIn("amix=", graph)
            self.assertIn("drawtext=", graph)
            self.assertIn("expansion=none", graph)
            self.assertIsInstance(command, list)

    def test_rejects_missing_media_probe_information(self):
        with self.assertRaises(MediaEngineError): build_ffmpeg_command(sample_project(), "ffmpeg", "out.mp4", {})

    def test_probe_media_parses_a_bounded_ffprobe_response(self):
        with tempfile.TemporaryDirectory() as directory:
            media = Path(directory) / "clip.mp4"
            media.write_bytes(b"x")
            probe = Path(directory) / "fake-ffprobe"
            payload = {"streams": [{"codec_type": "video", "width": 1920, "height": 1080}, {"codec_type": "audio", "sample_rate": "48000", "channels": 2}], "format": {"duration": "12.5", "format_name": "mov,mp4"}}
            probe.write_text("#!/usr/bin/env python3\nimport json\nprint(" + repr(json.dumps(payload)) + ")\n", encoding="utf-8")
            probe.chmod(0o755)
            result = probe_media(str(media), str(probe))
            self.assertEqual(result["duration"], 12.5)
            self.assertTrue(result["has_video"])
            self.assertTrue(result["has_audio"])
            self.assertEqual(result["width"], 1920)

    def test_rejects_unreadable_probe_and_zero_duration(self):
        with tempfile.TemporaryDirectory() as directory:
            media = Path(directory) / "clip.mp4"
            media.write_bytes(b"x")
            probe = Path(directory) / "fake-ffprobe"
            probe.write_text("#!/usr/bin/env python3\nprint('{\\\"streams\\\":[],\\\"format\\\":{\\\"duration\\\":\\\"0\\\"}}')\n", encoding="utf-8")
            probe.chmod(0o755)
            with self.assertRaises(MediaEngineError): probe_media(str(media), str(probe))


if __name__ == "__main__":
    unittest.main()
