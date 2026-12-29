from noi.filters import PictureSettings, build_video_filters, preset


def test_defaults_do_not_modify_source():
    assert build_video_filters(PictureSettings()) == []


def test_picture_controls_build_real_lavfi_stages():
    filters = build_video_filters(PictureSettings(contrast=1.2, sharpen=0.4, denoise=0.2, deband=True))
    assert any("eq=" in item for item in filters)
    assert any("unsharp=" in item for item in filters)
    assert any("hqdn3d=" in item for item in filters)
    assert any("deband=" in item for item in filters)


def test_filter_values_are_clamped():
    filters = build_video_filters(PictureSettings(contrast=99, brightness=99, saturation=-5, sharpen=99, denoise=99))
    assert filters
    assert "contrast=1.8" in filters[0]
    assert "brightness=0.2" in filters[0]


def test_cinema_and_anime_presets_are_distinct():
    assert preset("Cinema") != preset("Anime")


def test_focus_assist_builds_real_ffmpeg_edge_peaking_filter():
    from noi.filters import make_focus_filter

    assert make_focus_filter("Off") == []
    low = make_focus_filter("Low")[0]
    strong = make_focus_filter("Strong")[0]
    assert low.startswith("edgedetect=mode=colormix:")
    assert "planes=y" in strong
    assert "high=0.120" in strong
