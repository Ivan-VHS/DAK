#!/usr/bin/env python3
"""Validate a pack emitted by the C++ integration test against the v1 schema shape."""
from __future__ import annotations

import json
import math
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = Path(tempfile.gettempdir()) / "ventusample-tests" / "pack"


def main() -> int:
    schema = json.loads((ROOT / "schemas/ventusample.pack.v2.schema.json").read_text(encoding="utf-8"))
    pack = json.loads((FIXTURE / "ventusample_manifest.json").read_text(encoding="utf-8"))
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_keys = set(file_schema["required"])
    assert pack["schema"] == schema["properties"]["schema"]["const"]
    assert pack["audio_format"] == schema["properties"]["audio_format"]["const"]
    assert pack["measurement_basis"] in schema["properties"]["measurement_basis"]["enum"]
    assert pack["loudness_standard"] == schema["properties"]["loudness_standard"]["const"]
    assert ("mastering_options" in pack) == ("mastering_algorithm" in pack)
    if "mastering_options" in pack:
        option_schema = schema["properties"]["mastering_options"]
        options = pack["mastering_options"]
        assert pack["mastering_algorithm"] == schema["properties"]["mastering_algorithm"]["const"]
        assert set(option_schema["required"]) == set(options)
        for key, value in options.items():
            rule = option_schema["properties"][key]
            if "minimum" in rule: assert value >= rule["minimum"], (key, value)
            if "maximum" in rule: assert value <= rule["maximum"], (key, value)
            if "enum" in rule: assert value in rule["enum"], (key, value)
    params = pack["parameters"]
    parameter_schema = schema["properties"]["parameters"]
    required_parameters = set(parameter_schema["required"])
    assert required_parameters.issubset(params), (required_parameters - set(params))
    assert set(params).issubset(parameter_schema["properties"]), "manifest contains an unknown parameter"
    for key, value in params.items():
        rule = parameter_schema["properties"][key]
        if "minimum" in rule:
            assert value >= rule["minimum"], (key, value)
        if "maximum" in rule:
            assert value <= rule["maximum"], (key, value)
        if "enum" in rule:
            assert value in rule["enum"], (key, value)
        if rule.get("type") == "boolean":
            assert isinstance(value, bool), (key, value)
    assert pack["source_sample"] == "single.wav"
    assert 1 <= len(pack["files"]) <= schema["properties"]["files"]["maxItems"]
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_fields = set(file_schema["required"])
    allowed_file_fields = set(file_properties)
    for entry in pack["files"]:
        assert required_file_fields.issubset(entry), (required_file_fields - set(entry))
        assert set(entry).issubset(allowed_file_fields), (set(entry) - allowed_file_fields)
        assert (FIXTURE / entry["file"]).is_file()
        assert math.isfinite(entry["peak"]) and 0 <= entry["peak"] <= 1
        assert math.isfinite(entry["rms"]) and 0 <= entry["rms"] <= 1
        assert math.isfinite(entry["crest_db"]) and entry["crest_db"] >= 0
        integrated_lufs = entry.get("integrated_lufs")
        if integrated_lufs is not None:
            rule = file_properties["integrated_lufs"]
            assert isinstance(integrated_lufs, (int, float)) and not isinstance(integrated_lufs, bool)
            assert math.isfinite(integrated_lufs)
            assert rule["minimum"] <= integrated_lufs <= rule["maximum"]
        if "mastering" in entry:
            mastering_schema = file_properties["mastering"]
            mastering_report = entry["mastering"]
            assert set(mastering_schema["required"]) == set(mastering_report)
            for key, value in mastering_report.items():
                rule = mastering_schema["properties"][key]
                assert isinstance(value, (int, float)) and not isinstance(value, bool)
                assert math.isfinite(value)
                if "minimum" in rule: assert value >= rule["minimum"], (key, value)
                if "maximum" in rule: assert value <= rule["maximum"], (key, value)
        for channel_key in ("left_rms", "right_rms"):
            if channel_key in entry:
                value = entry[channel_key]
                assert isinstance(value, (int, float)) and not isinstance(value, bool)
                assert math.isfinite(value) and 0 <= value <= 1
        if "stereo_correlation" in entry:
            value = entry["stereo_correlation"]
            assert isinstance(value, (int, float)) and not isinstance(value, bool)
            assert math.isfinite(value) and -1 <= value <= 1
        if "dither" in entry:
            assert entry["dither"] in ("off", "tpdf")
        if "dither_seed" in entry:
            assert isinstance(entry["dither_seed"], int) and 0 <= entry["dither_seed"] <= 4294967295
        if "normalized" in entry:
            assert isinstance(entry["normalized"], bool)
        if "normalization_skipped_silence" in entry:
            assert isinstance(entry["normalization_skipped_silence"], bool)
        assert entry["musical_key"] is None or isinstance(entry["musical_key"], str)
        assert entry["scale"] is None or isinstance(entry["scale"], str)
        assert entry["mode_family"] in (None, "major", "minor", "modal", "pitched_note")
    print("Generated pack fixture matches ventusample.pack.v2 schema shape.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
