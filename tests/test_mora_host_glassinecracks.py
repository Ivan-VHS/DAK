"""Mora launch integration for Glassinecracks, the DAK clock application."""
from __future__ import annotations

import importlib.util
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("mora_host", ROOT / "mora_host.py")
assert SPEC is not None and SPEC.loader is not None
mora_host = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(mora_host)


def test_glassinecracks_uses_the_existing_clock_application_id() -> None:
    spec = next(item for item in mora_host.APP_SPECS if item["id"] == "dak.clock")
    assert spec["repo"] == "DAK"
    assert spec["fallback"]["name"] == "Glassinecracks"
    assert spec["fallback"]["category"] == "clock"


def test_glassinecracks_launcher_uses_only_a_fixed_native_build_path(tmp_path: Path) -> None:
    binary = tmp_path / "build" / "glassinecracks" / "Glassinecracks"
    binary.parent.mkdir(parents=True)
    binary.write_text("test executable placeholder", encoding="utf-8")

    assert mora_host.launch_target("dak.clock", tmp_path) == [str(binary)]


def test_unknown_application_has_no_launcher(tmp_path: Path) -> None:
    assert mora_host.launch_target("unknown-app", tmp_path) is None
