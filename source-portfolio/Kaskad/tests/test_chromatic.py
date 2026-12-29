import math
import pytest

from kaskad_k3.chromatic import (
    circular_mean,
    contrast_ratio,
    delta_e_ok,
    gamut_map_oklch,
    hex_to_srgb,
    hue_distance,
    oklab_to_srgb,
    oklch_from_srgb,
    palette_statistics,
    polygon_area,
    relative_luminance,
    srgb_to_oklab,
    weighted_objective,
    wcag_text_pass,
    wrap_hue,
)


def test_srgb_oklab_round_trip_is_stable_for_basic_colors():
    for color in ("#000000", "#FFFFFF", "#FFE600", "#141414", "#3F8ACB"):
        rgb = hex_to_srgb(color)
        rebuilt = oklab_to_srgb(srgb_to_oklab(rgb))
        assert rebuilt == pytest.approx(rgb, abs=2e-6)


def test_oklab_distance_is_symmetric_and_zero_on_identity():
    left = srgb_to_oklab(hex_to_srgb("#FFE600"))
    right = srgb_to_oklab(hex_to_srgb("#0A0A0A"))
    assert delta_e_ok(left, left) == pytest.approx(0.0, abs=1e-12)
    assert delta_e_ok(left, right) == pytest.approx(delta_e_ok(right, left))


def test_hue_circle_wraps_across_zero():
    assert wrap_hue(-1) == pytest.approx(359.0)
    assert hue_distance(359, 1) == pytest.approx(2.0)
    assert hue_distance(0, 180) == pytest.approx(180.0)


def test_circular_mean_handles_wrap_and_antipodal_undefined_case():
    assert circular_mean([359, 1]) == pytest.approx(0.0, abs=1e-8)
    assert circular_mean([0, 180]) is None


def test_neutral_color_has_no_defined_hue():
    lightness, chroma, hue = oklch_from_srgb(hex_to_srgb("#737373"))
    assert 0.0 <= lightness <= 1.0
    assert chroma < 1e-4
    assert hue is None


def test_wcag_contrast_reference_values():
    black, white = hex_to_srgb("#000000"), hex_to_srgb("#FFFFFF")
    assert contrast_ratio(black, white) == pytest.approx(21.0, abs=1e-9)
    assert wcag_text_pass(black, white)
    assert not wcag_text_pass(hex_to_srgb("#808080"), white)


def test_relative_luminance_is_bounded_for_srgb():
    for color in ("#000000", "#FFFFFF", "#FFE600", "#141414"):
        assert 0.0 <= relative_luminance(hex_to_srgb(color)) <= 1.0


def test_polygon_area_is_independent_of_cyclic_start_vertex():
    square = [(0, 0), (1, 0), (1, 1), (0, 1)]
    shifted = square[2:] + square[:2]
    assert polygon_area(square) == pytest.approx(1.0)
    assert polygon_area(shifted) == pytest.approx(1.0)


def test_gamut_mapping_returns_valid_srgb():
    rgb = gamut_map_oklch(0.65, 0.4, 275.0)
    assert all(0.0 <= channel <= 1.0 for channel in rgb)


def test_palette_statistics_and_weighted_objective():
    stats = palette_statistics(["#0A0A0A", "#FFFFFF", "#FFE600"])
    assert stats["color_count"] == 3
    assert stats["minimum_delta_e_ok"] >= 0.0
    assert weighted_objective([0.2, 0.8], [0.75, 0.25]) == pytest.approx(0.35)


def test_invalid_input_is_rejected():
    with pytest.raises(ValueError):
        hex_to_srgb("FFE600")
    with pytest.raises(ValueError):
        hue_distance(float("nan"), 10)
    with pytest.raises(ValueError):
        weighted_objective([0.2, 1.1], [0.5, 0.5])
