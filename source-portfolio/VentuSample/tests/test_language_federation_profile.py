from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LanguageFederationProfileTests(unittest.TestCase):
    def test_profile_matches_ventu_language_boundaries(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(profile["schema"], "ivan-vhs.language-profile.v1")
        self.assertEqual(profile["contract_version"], "1.0.0")
        self.assertEqual(profile["project_id"], "ventusample")
        languages = {item["id"]: item for item in profile["languages"]}
        self.assertEqual(set(languages), {"ventu", "sonic-language"})
        self.assertEqual(languages["ventu"]["frontend"]["parser"], "missing")
        self.assertEqual(languages["ventu"]["backends"][0]["status"], "implemented")
        self.assertEqual(languages["sonic-language"]["maturity"], "specified_only")

    def test_only_explicit_domain_interfaces_are_declared(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        edges = {item["id"]: item for item in profile["interfaces"]}
        self.assertEqual(edges["ventu-export-quantum-audio-chain"]["status"], "specified_only")
        self.assertEqual(edges["ventu-native-primitives"]["status"], "planned")
        self.assertEqual(edges["ventu-export-pack-metadata-oplage"]["status"], "specified_only")

    def test_safety_defaults_remain_denied(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        self.assertTrue(all(value is True for value in profile["safety"].values()))


if __name__ == "__main__":
    unittest.main()
