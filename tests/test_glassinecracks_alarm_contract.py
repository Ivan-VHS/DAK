"""Product contract checks for Glassinecracks alarm clock."""
from __future__ import annotations

import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def test_glassinecracks_is_the_existing_dak_clock_application() -> None:
    contract = json.loads(
        (ROOT / "apps" / "glassinecracks" / "application.contract.json").read_text(encoding="utf-8")
    )
    catalog = json.loads(
        (ROOT / "catalogs" / "duck-applications.v1.json").read_text(encoding="utf-8")
    )
    clock = next(app for app in catalog["applications"] if app["id"] == "dak.clock")

    assert contract["id"] == "dak.clock"
    assert contract["display_name"] == "Glassinecracks"
    assert clock["name"] == "Glassinecracks"
    assert catalog["total_applications"] == 50


def test_alarm_contract_does_not_request_browser_permissions() -> None:
    contract = json.loads(
        (ROOT / "apps" / "glassinecracks" / "application.contract.json").read_text(encoding="utf-8")
    )
    declared = set(contract["permissions"]["declared"])

    assert declared == {"clock.read", "alarms.manage", "notifications.schedule"}
    assert contract["permissions"]["network"] == "none"
    assert contract["permissions"]["filesystem"] == "application-data-only"


def test_glassinecracks_is_not_a_second_browser_application() -> None:
    catalog = json.loads(
        (ROOT / "catalogs" / "duck-applications.v1.json").read_text(encoding="utf-8")
    )
    browser = next(app for app in catalog["applications"] if app["id"] == "dak.browser")
    glassinecracks_alias = next(alias for alias in catalog["aliases"] if alias["alias"] == "glassinecracks")

    assert browser["name"] == "Web Browser"
    assert glassinecracks_alias["target"] == "dak.clock"
