from noi.color_pipeline import COLOR_MODES, color_properties, get_color_mode


def test_666_is_a_product_codename_not_a_bit_depth_claim():
    mode = get_color_mode("Noi 666 Extended Precision")
    assert "not a bit-depth standard" in mode.description
    assert "does not guarantee FP16" in mode.description
    assert color_properties("Noi 666 Extended Precision") == {}


def test_native_color_mode_is_available():
    assert "Native / Automatic" in COLOR_MODES
    assert color_properties("Native / Automatic") == {}
