from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LanguageFederationProfileTests(unittest.TestCase):
    def test_oplag_profile_distinguishes_language_from_host_application(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        self.assertEqual(profile["schema"], "ivan-vhs.language-profile.v1")
        self.assertEqual(profile["contract_version"], "1.0.0")
        self.assertEqual(profile["project_id"], "oplague")
        language = profile["languages"][0]
        self.assertEqual(language["id"], "oplag")
        self.assertEqual(language["maturity"], "bootstrap")
        self.assertEqual(language["frontend"]["parser"], "implemented")
        self.assertEqual(language["backends"][0]["kind"], "static-manifest")

    def test_oplag_exports_a_data_only_bootstrap_manifest(self) -> None:
        profile = json.loads((ROOT / "federation/language-profile.v1.json").read_text(encoding="utf-8"))
        edge = profile["interfaces"][0]
        self.assertEqual(edge["contract"], "oplag.manifest.v1")
        self.assertEqual(edge["status"], "bootstrap")
        self.assertTrue(profile["safety"]["dynamic_loading_denied_by_default"])
        self.assertTrue(profile["safety"]["driver_mutation_denied_by_default"])
        edges = {item["id"]: item for item in profile["interfaces"]}
        self.assertEqual(edges["oplague-export-device-snapshot-reaper"]["status"], "implemented")
        self.assertEqual(edges["oplague-import-reaper-expression"]["status"], "implemented")
        self.assertEqual(edges["oplague-import-pytyliki-iron-diagnostics"]["status"], "implemented")
        self.assertEqual(edges["oplague-import-ventu-pack-metadata"]["status"], "specified_only")


if __name__ == "__main__":
    unittest.main()
