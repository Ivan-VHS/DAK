from __future__ import annotations

import json
from pathlib import Path

from noi.materials import engine_volume_to_slider, slider_to_engine_volume, snap_seek_position
from noi.ui_contract import (
    apca_lc_estimate,
    build_ui_contract_receipt,
    contrast_report,
    load_ui_contract,
    load_ui_tokens,
    wcag_contrast,
)


def test_ui_contract_release_checks_pass() -> None:
    receipt = build_ui_contract_receipt()
    assert receipt["status"] != "FAIL", receipt["failures"]
    assert receipt["passed"] == receipt["total"]


def test_three_layer_and_state_priority_contract() -> None:
    contract = load_ui_contract()
    assert contract["invariants"]["render_layers"] == ["Layer_Base", "Layer_Overlay", "Layer_Control"]
    assert contract["invariants"]["state_priority"] == ["error", "buffering", "paused", "playing"]


def test_color_contrast_has_wcag_and_apca_estimates() -> None:
    tokens = load_ui_tokens()
    report = contrast_report(tokens)
    assert report["body_wcag"] >= 4.5
    assert abs(report["body_apca_lc_estimate"]) >= 75
    assert abs(report["secondary_apca_lc_estimate"]) >= 85
    assert abs(report["critical_apca_lc_estimate"]) >= 90
    assert wcag_contrast("#FFFFFF", "#000000") == 21.0
    assert abs(apca_lc_estimate("#FFFFFF", "#000000")) > 90


def test_perceptual_volume_is_monotonic_and_round_trips() -> None:
    values = [slider_to_engine_volume(point) for point in range(101)]
    assert values == sorted(values)
    for point in (0, 5, 25, 50, 75, 100):
        assert abs(engine_volume_to_slider(slider_to_engine_volume(point)) - point) < 0.01


def test_seek_snaps_to_frame_and_review_mark() -> None:
    assert snap_seek_position(4.49, 20.0, fps=25.0) == 4.48
    assert snap_seek_position(4.6, 20.0, fps=25.0, markers=[4.5]) == 4.5


def test_color_covenant_contains_all_fifty_rules() -> None:
    root = Path(__file__).resolve().parents[1]
    payload = json.loads((root / "design" / "color-covenant-2026.v1.json").read_text(encoding="utf-8"))
    assert sum(len(section["rules"]) for section in payload["sections"]) == 50


def test_compact_media_label_keeps_extension_and_fits_limit() -> None:
    from noi.app import NoiApp

    result = NoiApp._ellipsize_middle("a_very_long_cinematic_feature_film_master_7680x4320_HDR10_plus.mkv", 32)
    assert len(result) <= 32
    assert result.startswith("a_very_long_")
    assert result.endswith(".mkv")
    assert "…" in result
