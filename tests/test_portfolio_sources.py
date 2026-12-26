from __future__ import annotations
import json
import unittest
from pathlib import Path
from tools.sync_portfolio_sources import validate_manifest

ROOT = Path(__file__).resolve().parents[1]


class PortfolioSourceManifestTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((ROOT / "federation" / "full-portfolio-import.v1.json").read_text(encoding="utf-8"))

    def test_eight_external_sources_are_registered(self):
        self.assertEqual(validate_manifest(self.manifest), [])
        self.assertEqual({item["id"] for item in self.manifest["sources"]},
            {"pytyliki","reaper","oplague","ventusample","kaskad","sam","potreby","dind"})

    def test_sha256_sources_use_full_clones(self):
        by_id = {item["id"]:item for item in self.manifest["sources"]}
        for source_id in ("sam","potreby","dind"):
            self.assertEqual(by_id[source_id]["git_object_format"],"sha256")
            self.assertEqual(by_id[source_id]["checkout"]["strategy"],"full-git-clone")
            self.assertEqual(len(by_id[source_id]["pinned_commit"]),64)

    def test_sha1_sources_use_canonical_submodules(self):
        by_id = {item["id"]:item for item in self.manifest["sources"]}
        for source_id in ("pytyliki","reaper","oplague","ventusample","kaskad"):
            self.assertEqual(by_id[source_id]["git_object_format"],"sha1")
            self.assertEqual(by_id[source_id]["checkout"]["strategy"],"git-submodule")
            self.assertEqual(len(by_id[source_id]["pinned_commit"]),40)

    def test_no_source_is_auto_built_or_executed(self):
        for source in self.manifest["sources"]:
            self.assertFalse(source["auto_build"],source["id"])
            self.assertFalse(source["auto_execute"],source["id"])

    def test_kungen_is_explicitly_excluded(self):
        self.assertEqual(self.manifest["excluded"][0]["repository"],"Ivan-VHS/Kungen")
        self.assertTrue(self.manifest["policy"]["exclude_kungen"])

    def test_dind_license_remains_review_required(self):
        dind=next(item for item in self.manifest["sources"] if item["id"]=="dind")
        self.assertIsNone(dind["license"]["spdx"])
        self.assertIn("review-required",dind["license"]["status"])

    def test_wrong_object_format_pin_is_rejected(self):
        altered=json.loads(json.dumps(self.manifest))
        altered["sources"][0]["pinned_commit"]="0"*64
        self.assertTrue(any("pinned commit" in error for error in validate_manifest(altered)))


if __name__ == "__main__":
    unittest.main()
