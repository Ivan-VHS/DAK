import json
from types import SimpleNamespace

from noi.ai_scale import PROTOCOL, discover_backend


def test_ai_backend_is_not_claimed_without_an_installed_adapter(monkeypatch):
    monkeypatch.delenv("NOI_AI_SCALE_BACKEND", raising=False)
    monkeypatch.setattr("noi.ai_scale.shutil.which", lambda _: None)
    assert discover_backend().available is False


def test_ai_backend_must_advertise_exact_runtime_protocol(monkeypatch):
    monkeypatch.setenv("NOI_AI_SCALE_BACKEND", "/tmp/noi-ai-scale")
    monkeypatch.setattr("noi.ai_scale.subprocess.run", lambda *a, **k: SimpleNamespace(returncode=0, stdout=json.dumps({"protocol": PROTOCOL, "provider": "Test", "version": "0.1", "real_time_video_frames": True})))
    backend = discover_backend()
    assert backend.available is True
    assert backend.provider == "Test"


def test_non_realtime_backend_is_rejected(monkeypatch):
    monkeypatch.setenv("NOI_AI_SCALE_BACKEND", "/tmp/noi-ai-scale")
    monkeypatch.setattr("noi.ai_scale.subprocess.run", lambda *a, **k: SimpleNamespace(returncode=0, stdout=json.dumps({"protocol": PROTOCOL, "real_time_video_frames": False})))
    assert discover_backend().available is False
