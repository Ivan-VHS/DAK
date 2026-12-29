from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LanguageFederationProfileTests(unittest.TestCase):
    def test_profile_preserves_partial_language_maturity(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(profile["schema"], "ivan-vhs.language-profile.v1")
        self.assertEqual(profile["contract_version"], "1.0.0")
        self.assertEqual(profile["project_id"], "pytyliki")
        languages = {item["id"]: item for item in profile["languages"]}
        self.assertEqual(set(languages), {"iron-syntax", "pfl", "system-array"})
        self.assertEqual(languages["pfl"]["frontend"]["parser"], "missing")
        self.assertEqual(languages["pfl"]["ir"]["status"], "implemented")
        self.assertEqual(languages["iron-syntax"]["maturity"], "partial")

    def test_c_abi_and_diagnostics_edges_are_explicit(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        edges = {item["id"]: item for item in profile["interfaces"]}
        self.assertEqual(edges["pytyliki-export-cabi-reaper"]["status"], "implemented")
        self.assertEqual(edges["pytyliki-export-iron-diagnostics-oplage"]["status"], "implemented")
        self.assertEqual(edges["pytyliki-ventu-generic-primitives"]["status"], "planned")

    def test_native_loading_and_device_writes_are_not_implicit(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        self.assertTrue(profile["safety"]["dynamic_loading_denied_by_default"])
        self.assertTrue(profile["safety"]["hardware_writes_denied_by_default"])


if __name__ == "__main__":
    unittest.main()
