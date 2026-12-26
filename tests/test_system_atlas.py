"""Contract tests for the generated System Atlas view."""
import json
import unittest

from tools.build_system_atlas import ROOT, build_atlas, render_atlas


class SystemAtlasTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.atlas = build_atlas(ROOT)
        cls.generated = (ROOT / "control-center/system-atlas.v1.json").read_text(
            encoding="utf-8"
        )

    def test_snapshot_is_deterministic_and_current(self):
        self.assertEqual(self.generated, render_atlas(self.atlas))
        parsed = json.loads(self.generated)
        self.assertEqual(parsed["schema"], "dak.system-atlas.v1")

    def test_counts_match_collections(self):
        counts = self.atlas["counts"]
        self.assertEqual(counts["layers"], len(self.atlas["layers"]))
        self.assertEqual(counts["systems"], len(self.atlas["systems"]))
        self.assertEqual(counts["repositories"], len(self.atlas["portfolio"]))
        self.assertEqual(
            counts["integration_contracts"], len(self.atlas["integration_contracts"])
        )

    def test_system_maturity_is_preserved_from_source(self):
        source = json.loads(
            (ROOT / ".architecture/repository-systems.v1.json").read_text(
                encoding="utf-8"
            )
        )
        expected = {item["id"]: item["maturity"] for item in source["systems"]}
        actual = {item["id"]: item["maturity"] for item in self.atlas["systems"]}
        self.assertEqual(actual, expected)

    def test_every_declared_peer_and_integration_has_one_entry(self):
        peers = {item["repository"] for item in self.atlas["portfolio"]}
        integrations = {item["peer"] for item in self.atlas["integration_contracts"]}
        self.assertTrue(integrations.issubset(peers))
        self.assertEqual(len(peers), len(self.atlas["portfolio"]))
        self.assertEqual(len(integrations), len(self.atlas["integration_contracts"]))

    def test_snapshot_does_not_claim_live_or_runtime_verification(self):
        generation = self.atlas["generation"]
        self.assertFalse(generation["runtime_graph_verified"])
        self.assertFalse(generation["live_ci_status_included"])
        interpretation = " ".join(self.atlas["interpretation"]).lower()
        self.assertIn("not a live", interpretation)
        self.assertIn("not measured", interpretation)


if __name__ == "__main__":
    unittest.main()
