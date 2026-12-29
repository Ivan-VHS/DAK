from noi.lookdev import (
    DEINTERLACE_PROFILES,
    LENS_PROFILES,
    LENS_PROFILE_IDS,
    LUT_CATEGORIES,
    SHADER_NAMES,
    UPSCALE_PROFILES,
    iter_lut_files,
    lut_path,
    make_deinterlace_filter,
    make_lens_filters,
    upscale_properties,
    validate_lut_file,
)


def test_library_has_15_categories_and_150_original_luts():
    assert len(LUT_CATEGORIES) == 15
    assert sum(len(names) for names in LUT_CATEGORIES.values()) == 150
    files = list(iter_lut_files())
    assert len(files) == 150
    assert all(validate_lut_file(path)[0] for path in files)


def test_lut_is_addressable_by_category_and_name():
    path = lut_path("Majestic", "Crown")
    assert path.name == "01_crown.cube"
    assert path.is_file()


def test_lens_and_upscale_presets_are_real_engine_settings():
    assert "Paramount Anamorphic" in LENS_PROFILES
    assert make_lens_filters("Paramount Anamorphic")
    assert upscale_properties("Lanczos Studio")["options/scale"] == "lanczos"
    assert "Kalipso-Ult Auto" in UPSCALE_PROFILES


def test_deinterlace_modes_are_not_claimed_as_qtgmc_live():
    assert "Studio Motion Adaptive (BWDIF)" in DEINTERLACE_PROFILES
    assert make_deinterlace_filter("Studio Motion Adaptive (BWDIF)")[0].startswith("lavfi=[bwdif=")
    assert make_deinterlace_filter("QTGMC Reference (VapourSynth)") == []


def test_glsl_library_assets_are_retained_for_the_future_noi_compositor():
    assert len(SHADER_NAMES) == 12
    for filename in SHADER_NAMES:
        content = (next(iter(iter_lut_files())).parents[2] / "shaders" / filename).read_text(encoding="utf-8")
        assert "//!HOOK" in content
        assert "vec4 hook()" in content


def test_every_optics_profile_has_a_unique_reaper_identifier():
    from noi.rpr_contract import PROJECT_ROOT

    assert set(LENS_PROFILE_IDS) == set(LENS_PROFILES)
    assert len(set(LENS_PROFILE_IDS.values())) == len(LENS_PROFILE_IDS)
    source = (PROJECT_ROOT / "reaper" / "noi_optics.rpr").read_text(encoding="utf-8")
    assert all(f'"{profile_id}"' in source for profile_id in LENS_PROFILE_IDS.values())
