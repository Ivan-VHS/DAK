import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from duckcut.media_engine import probe_media, render_project
from duckcut.model import DEFAULT_PROJECT, validate_project


class FfmpegIntegrationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ffmpeg = shutil.which("ffmpeg")
        cls.ffprobe = shutil.which("ffprobe")
        if not cls.ffmpeg or not cls.ffprobe: raise unittest.SkipTest("FFmpeg/FFprobe are not installed")
        encoders = subprocess.run([cls.ffmpeg, "-hide_banner", "-encoders"], capture_output=True, text=True)
        if "libx264" not in encoders.stdout: raise unittest.SkipTest("FFmpeg build has no libx264 encoder")

    def test_real_multitrack_render_exports_video_audio_titles_and_effects(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source, overlay, output = root / "source.mp4", root / "overlay.mp4", root / "finished.mp4"
            common = [self.ffmpeg, "-hide_banner", "-loglevel", "error", "-y"]
            source_result = subprocess.run(common + ["-f", "lavfi", "-i", "testsrc=size=320x240:rate=24:duration=2", "-f", "lavfi", "-i", "sine=frequency=440:sample_rate=48000:duration=2", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-c:a", "aac", "-shortest", str(source)], capture_output=True, text=True)
            self.assertEqual(source_result.returncode, 0, source_result.stderr)
            overlay_result = subprocess.run(common + ["-f", "lavfi", "-i", "color=c=red:s=160x120:r=24:d=1.5", "-c:v", "libx264", "-pix_fmt", "yuv420p", str(overlay)], capture_output=True, text=True)
            self.assertEqual(overlay_result.returncode, 0, overlay_result.stderr)
            project = json.loads(json.dumps(DEFAULT_PROJECT))
            project["name"] = "Integration test"
            project["profile"] = {"width": 320, "height": 240, "fps": 24}
            project["tracks"][0]["clips"] = [{"id": "main", "kind": "video", "path": str(source), "position": 0, "source_in": 0, "source_out": 1.5, "volume_db": 0, "fade_in": 0.1, "fade_out": 0.1, "title": "DuckCut: render", "effects": [{"kind": "saturation", "value": 1.1}], "has_audio": True, "has_video": True}]
            project["tracks"][1]["clips"] = [{"id": "overlay", "kind": "video", "path": str(overlay), "position": 0.3, "source_in": 0, "source_out": 1.0, "volume_db": 0, "fade_in": 0, "fade_out": 0, "title": "", "effects": [], "has_audio": False, "has_video": True}]
            project = validate_project(project)
            progress = []
            result = render_project(project, str(output), ffmpeg=self.ffmpeg, ffprobe=self.ffprobe, progress=lambda ratio, _note: progress.append(ratio))
            self.assertEqual(result, output.resolve())
            self.assertTrue(output.is_file())
            self.assertGreater(output.stat().st_size, 1000)
            rendered = probe_media(str(output), self.ffprobe)
            self.assertTrue(rendered["has_video"])
            self.assertTrue(rendered["has_audio"])
            self.assertEqual(rendered["width"], 320)
            self.assertEqual(rendered["height"], 240)
            self.assertTrue(progress)
            self.assertEqual(progress[-1], 1.0)


if __name__ == "__main__":
    unittest.main()
