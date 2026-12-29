from noi.mods import build_mod_filters, list_mods, read_mod


def test_all_bundled_mod_archives_validate_and_are_data_only():
    mods = list_mods()
    assert len(mods) == 33
    assert all(mod.is_builtin for mod in mods)
    assert all(len(mod.pipeline) <= 12 for mod in mods)
    assert all(build_mod_filters(mod) for mod in mods)


def test_mod_filter_mapping_contains_only_supported_operations():
    mod = next(item for item in list_mods() if item.mod_id == "soviet-helios-44-2")
    filters = build_mod_filters(mod)
    assert any("lenscorrection=" in item for item in filters)
    assert any("vignette=" in item for item in filters)
