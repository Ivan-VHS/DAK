import json
from pathlib import Path

import pytest

from noi.media_probe import MediaInfo
from noi.studio_fabric import (
    analyze_rgb_samples,
    available_ffmpeg_filters,
    build_cinecore_function,
    build_motion_review_function,
    build_noi_studio_plan,
    build_studio_control_function,
    build_visual_lab_function,
    evaluate_keyframes,
    format_timecode,
    onion_skin_window,
    snap_frame_to_cadence,
)


def test_smpte_timecode_uses_fractional_frame_rate_and_drop_frame_labels():
    assert format_timecode(1.0, "25/1") == "00:00:01:00"
    assert format_timecode(60.06, 30000 / 1001, drop_frame=True) == "00:01:00;02"
    assert format_timecode(60.06, 60000 / 1001, drop_frame=True) == "00:01:00;04"
    with pytest.raises(ValueError):
        format_timecode(-1, 24)


def test_keyframe_evaluation_is_bounded_and_supports_common_interpolation_modes():
    keys = [
        {"frame": 0, "value": 0.0},
        {"frame": 10, "value": 10.0},
    ]
    assert evaluate_keyframes(keys, 5) == pytest.approx(5.0)
    assert evaluate_keyframes(keys, 5, interpolation="hold") == 0.0
    assert evaluate_keyframes(keys, 5, interpolation="ease-in") == pytest.approx(2.5)
    assert evaluate_keyframes([{"frame": 0, "value": [0, 2]}, {"frame": 4, "value": [4, 6]}], 2) == [2.0, 4.0]
    with pytest.raises(ValueError):
        evaluate_keyframes([], 0)
    with pytest.raises(ValueError):
        evaluate_keyframes(keys, 10_000_001)
    with pytest.raises(ValueError):
        evaluate_keyframes([{"frame": 0, "value": float("nan")}], 0)


def test_animation_cadence_and_onion_skin_window_are_bounded():
    assert snap_frame_to_cadence(11, 2) == 10
    assert snap_frame_to_cadence(11, 3) == 9
    assert onion_skin_window(5, before=2, after=2) == (3, 4, 6, 7)
    assert onion_skin_window(0, before=2, after=2, frame_count=2) == (1,)
    with pytest.raises(ValueError):
        snap_frame_to_cadence(3, 4)


def test_rgb_scopes_return_histogram_waveform_and_vectorscope():
    result = analyze_rgb_samples([(255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 255)], bins=16)
    assert result["schema"] == "noi.scopes.v1"
    assert result["samples"] == 4
    assert sum(result["histogram"]["r"]) == 4
    assert sum(result["histogram"]["luma"]) == 4
    assert sum(result["vectorscope"]["density"]) == 4
    assert len(result["waveform"]) <= 64
    with pytest.raises(ValueError):
        analyze_rgb_samples([])


def test_visual_lab_is_the_single_filter_graph_composer():
    media = MediaInfo(path="local.mkv", video_codec="h264", resolution="1920 × 1080", fps="25.000", interlaced=True)
    plan = build_visual_lab_function(
        media,
        {
            "deinterlace_profile": "Off / Auto",
            "picture_settings": {"contrast": 1.1, "sharpen": 0.2, "deband": True},
            "lens_profile": "Off / Original",
            "focus_assist": "Standard",
        },
        detected_filters={"bwdif", "eq", "unsharp", "deband", "edgedetect"},
    )
    assert plan["deinterlace_profile"] == "Studio Motion Adaptive (BWDIF)"
    assert plan["filter_count"] >= 4
    assert plan["filter_graph"][0].startswith("lavfi=[bwdif=")
    assert plan["gpu_pipeline"]["native_gpu_compositor"] == "not active in FFplay adapter"
    assert plan["scopes"]["numerical_frame_analyzer"] == "available via analyze_rgb_samples"


def test_motion_review_is_frame_scoped_and_has_no_audio_production_surface():
    result = build_motion_review_function(
        MediaInfo(path="review.mp4", video_codec="h264", resolution="1920 × 1080", fps="24.000"),
        {"frame": 48, "on_twos": True, "onion_skin": True},
        detected_filters=set(),
    )
    assert result["schema"] == "noi.motion-review-function.v1"
    assert result["function"] == "Motion & Frame Review"
    assert result["owner_project"] == "Reaper"
    assert result["timebase"]["display_frame"] == 48
    assert "audio" not in result
    assert "A/B comparison" in result["features"]


def test_four_function_plan_is_json_serializable_and_keeps_unknown_metrics_unknown():
    media = MediaInfo(path="demo.mp4", video_codec="h264", resolution="1280 × 720", fps="24.000")
    plan = build_noi_studio_plan(media, {"position_seconds": 2.5, "frame": 61, "on_twos": True, "onion_skin": True})
    assert len(plan["functions"]) == 4
    assert [item["function"] for item in plan["functions"]] == [
        "CineCore Engine", "Visual Lab", "Motion & Frame Review", "Studio Control"
    ]
    assert plan["functions"][0]["timecode"] == "00:00:02:12"
    assert plan["functions"][2]["timebase"]["display_frame"] == 60
    assert plan["functions"][2]["animation"]["onion_skin_frames"] == [59, 61]
    control = plan["functions"][3]
    assert control["privacy"]["telemetry"] is False
    assert control["observed_metrics"]["gpu_utilization_pct"] is None
    json.dumps(plan)


def test_feature_catalog_has_four_functions_with_50_plus_tags_each():
    path = Path(__file__).resolve().parents[1] / "integrations" / "feature_catalog.v1.json"
    catalog = json.loads(path.read_text(encoding="utf-8"))
    assert catalog["function_count"] == 4
    assert len(catalog["grouping"]) == 4
    assert all(len(set(group["tags"])) >= 50 for group in catalog["grouping"])


def test_ffmpeg_filter_discovery_does_not_raise_when_ffmpeg_is_missing(monkeypatch):
    import noi.studio_fabric as fabric
    fabric.available_ffmpeg_filters.cache_clear()
    monkeypatch.setattr(fabric.shutil, "which", lambda _name: None)
    assert fabric.available_ffmpeg_filters() == frozenset()
    fabric.available_ffmpeg_filters.cache_clear()


def test_studio_control_preserves_read_only_fallback_states():
    report = build_studio_control_function({"os_name": "TestOS", "cpu_threads": 8})
    assert report["adapters"]["Pytyliki"] == "LOCAL_FALLBACK"
    assert report["adapters"]["OPlague"] == "LOCAL_FALLBACK"
    assert report["observed_metrics"]["vram_bytes"] is None
