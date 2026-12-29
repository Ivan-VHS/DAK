from noi.ecosystem import integration_report, integration_statuses
from noi.release_gate import build_release_receipt
from noi.rpr_contract import validate_rpr_sources


def test_every_project_repository_has_an_explicit_runtime_adapter():
    expected = {
        "Noi", "Pytyliki", "Reaper", "OPlague", "VentuSample", "DAK",
        "Kaskad", "DIND", "SAM",
    }
    report = integration_report()
    found = {row["repository"] for row in report["integrations"]}
    assert found == expected
    assert report["connected_repositories"] == len(expected)
    assert len(integration_statuses()) == len(expected)


def test_normative_reaper_modules_are_present_and_well_formed():
    ok, failures = validate_rpr_sources()
    assert ok, failures


def test_release_gate_accepts_local_assets_and_warns_about_optional_ai_runtime():
    receipt = build_release_receipt()
    assert receipt["status"] in {"PASS", "PASS WITH WARNINGS"}
    assert receipt["failures"] == []
    assert receipt["checks"]["lut_categories"] == 15
    assert receipt["checks"]["lut_files"] == 150
    assert receipt["checks"]["valid_mod_packages"] == 33
    assert receipt["checks"]["ecosystem_repositories"] == 9
    assert receipt["checks"]["studio_functions"] == 4
    assert receipt["checks"]["feature_tags"] >= 200
    assert receipt["checks"]["native_cpp20_core_available"] is True


def test_packaged_reaper_modules_match_normative_sources():
    from pathlib import Path
    from noi.rpr_contract import PROJECT_ROOT

    source_root = Path(__file__).resolve().parents[1] / "reaper"
    packaged_root = Path(__file__).resolve().parents[1] / "src" / "noi" / "assets" / "reaper"
    assert PROJECT_ROOT == Path(__file__).resolve().parents[1]
    for source in source_root.glob("*.rpr"):
        assert (packaged_root / source.name).read_bytes() == source.read_bytes()


def test_release_notices_are_available_inside_package_assets():
    from noi.release_gate import ASSET_ROOT

    assert (ASSET_ROOT / "LICENSE").is_file()
    assert (ASSET_ROOT / "THIRD_PARTY_NOTICES.md").is_file()
