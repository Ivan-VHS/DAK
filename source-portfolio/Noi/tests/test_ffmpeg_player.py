from __future__ import annotations

from pathlib import Path

from noi.ffmpeg_player import FFmpegPlayer, _filter_text, find_ffmpeg, find_ffplay, find_ffprobe


def test_ffmpeg_runtime_discovery_returns_existing_executables_or_none():
    for executable in (find_ffplay(), find_ffmpeg(), find_ffprobe()):
        assert executable is None or Path(executable).is_file()


def test_filter_text_converts_legacy_wrapper_to_real_ffmpeg_graph():
    assert _filter_text("lavfi=[eq=contrast=1.1]") == "eq=contrast=1.1"
    assert _filter_text("unsharp=5:5:0.2") == "unsharp=5:5:0.2"


def test_ffplay_args_include_real_video_and_audio_filter_graphs():
    player = FFmpegPlayer()
    player.binary = "ffplay"
    player.path = "sample.mkv"
    player.video_filters = ["eq=contrast=1.1", "unsharp=5:5:0.2"]
    player.audio_filters = ["highpass=f=55"]
    player.interpolation = True
    player.volume = 65

    args = player._build_args(4.5)

    assert args[0] == "ffplay"
    assert "-i" in args and args[args.index("-i") + 1] == "sample.mkv"
    assert "-ss" in args and args[args.index("-ss") + 1] == "4.500"
    vf = args[args.index("-vf") + 1]
    assert "eq=contrast=1.1" in vf
    assert "unsharp=5:5:0.2" in vf
    assert "minterpolate=fps=60" in vf
    af = args[args.index("-af") + 1]
    assert af == "highpass=f=55"
    assert "mpv" not in " ".join(args).lower()


def test_audio_speed_filters_cover_ffmpeg_atempo_bounds():
    assert FFmpegPlayer._atempo_filters(0.25) == ["atempo=0.5", "atempo=0.5000"]
    assert FFmpegPlayer._atempo_filters(4.0) == ["atempo=2.0", "atempo=2.0000"]
    assert FFmpegPlayer._atempo_filters(1.0) == []


def test_ffplay_backend_does_not_claim_mpvs_shader_fbo_properties(caplog):
    import logging
    caplog.set_level(logging.DEBUG, logger="noi.ffmpeg_player")
    player = FFmpegPlayer()
    assert player.set_property("options/fbo-format", "rgba16f") is None
    assert "does not expose MPV-only property" in caplog.text


def test_atomic_video_graph_does_not_restart_for_identical_filters(monkeypatch):
    player = FFmpegPlayer()
    restarts = []
    monkeypatch.setattr(player, "_schedule_restart", lambda: restarts.append("restart"))
    player.path = "sample.mkv"

    assert player.set_video_filters(["lavfi=[eq=contrast=1.1]", "unsharp=5:5:0.2"]) is True
    assert player.video_filters == ["eq=contrast=1.1", "unsharp=5:5:0.2"]
    assert restarts == ["restart"]

    assert player.set_video_filters(["eq=contrast=1.1", "unsharp=5:5:0.2"]) is False
    assert restarts == ["restart"]


def test_scaler_and_hwdec_properties_are_idempotent(monkeypatch):
    player = FFmpegPlayer()
    restarts = []
    monkeypatch.setattr(player, "_schedule_restart", lambda: restarts.append("restart"))

    player.set_property("options/hwdec", "software")
    player.set_property("options/scale", "bicubic")
    assert restarts == ["restart"]  # one restart to install the first explicit scaler stage
    player.set_property("options/scale", "bicubic")
    assert restarts == ["restart"]

    player.set_property("options/hwdec", "vaapi")
    player.set_property("options/hwdec", "vaapi")
    player.set_property("options/scale", "lanczos")
    player.set_property("options/scale", "lanczos")
    assert restarts == ["restart", "restart", "restart"]
