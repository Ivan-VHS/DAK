from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from offline_media_tools import (
    OfflineAIError,
    offline_environment,
    recognize_image_text,
    require_local_model_directory,
    synthesize_speech,
    transcribe_audio,
)


class OfflineMediaToolsTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)

    def tearDown(self):
        self.temporary.cleanup()

    def test_environment_disables_hub_telemetry_and_proxies(self):
        env = offline_environment()
        self.assertEqual(env["HF_HUB_OFFLINE"], "1")
        self.assertEqual(env["HF_HUB_DISABLE_TELEMETRY"], "1")
        self.assertEqual(env["HTTPS_PROXY"], "")
        self.assertEqual(env["NO_PROXY"], "*")

    def test_asr_requires_a_complete_local_model_directory(self):
        model = self.root / "whisper"
        model.mkdir()
        with self.assertRaisesRegex(OfflineAIError, "model.bin and config.json"):
            require_local_model_directory(model)
        (model / "model.bin").write_bytes(b"weights")
        (model / "config.json").write_text("{}", encoding="utf-8")
        (model / "tokenizer.json").write_text("{}", encoding="utf-8")
        self.assertEqual(require_local_model_directory(model), model.resolve())

    def test_asr_rejects_remote_model_identifier_and_symlink_audio(self):
        audio = self.root / "clip.wav"
        audio.write_bytes(b"audio")
        model = self.root / "model-name"
        model.mkdir()
        with self.assertRaises(OfflineAIError):
            transcribe_audio(audio, model)
        linked = self.root / "linked.wav"
        try:
            linked.symlink_to(audio)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are not available on this platform")
        with self.assertRaisesRegex(OfflineAIError, "symlink"):
            transcribe_audio(linked, model)

    @patch("offline_media_tools.shutil.which", return_value="/usr/bin/piper")
    @patch("offline_media_tools.subprocess.run")
    def test_tts_invokes_local_piper_without_shell_or_proxy(self, run, which):
        model = self.root / "voice.onnx"
        model.write_bytes(b"local voice")
        model.with_suffix(".onnx.json").write_text("{}", encoding="utf-8")
        output = self.root / "speech.wav"
        def create_output(*args, **kwargs):
            output.write_bytes(b"RIFF" + b"0" * 64)
            return SimpleNamespace(returncode=0, stderr="")
        run.side_effect = create_output
        result = synthesize_speech("Hello offline.", model, output)
        self.assertEqual(result, output)
        args, kwargs = run.call_args
        self.assertFalse(kwargs["shell"])
        self.assertEqual(kwargs["input"], "Hello offline.")
        self.assertEqual(kwargs["env"]["HTTPS_PROXY"], "")
        self.assertIn("--model", args[0])
        self.assertIn(str(model.resolve()), args[0])

    @patch("offline_media_tools.shutil.which", return_value="/usr/bin/tesseract")
    @patch("offline_media_tools.subprocess.run")
    def test_ocr_runs_local_tesseract_and_returns_text(self, run, which):
        image = self.root / "scan.png"
        image.write_bytes(b"fake-local-image")
        run.return_value = SimpleNamespace(returncode=0, stdout="  hello offline  \n", stderr="")
        result = recognize_image_text(image, languages="eng+ukr")
        self.assertEqual(result["text"], "hello offline")
        args, kwargs = run.call_args
        self.assertFalse(kwargs["shell"])
        self.assertEqual(args[0][0], "/usr/bin/tesseract")
        self.assertEqual(args[0][-2:], ["--psm", "6"])
        self.assertEqual(kwargs["env"]["HTTP_PROXY"], "")

    def test_output_rejects_dangling_symlink(self):
        target = self.root / "missing-output.wav"
        try:
            target.symlink_to(self.root / "not-created.wav")
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are not available on this platform")
        model = self.root / "voice.onnx"
        model.write_bytes(b"local voice")
        model.with_suffix(".onnx.json").write_text("{}", encoding="utf-8")
        with patch("offline_media_tools.shutil.which", return_value="/usr/bin/piper"):
            with self.assertRaisesRegex(OfflineAIError, "symlink"):
                synthesize_speech("hello", model, target)

    def test_tts_requires_local_sidecar_and_never_fetches_a_voice(self):
        model = self.root / "missing.onnx"
        model.write_bytes(b"local model")
        with self.assertRaisesRegex(OfflineAIError, "sidecar"):
            synthesize_speech("hello", model, self.root / "out.wav")


if __name__ == "__main__":
    unittest.main()
