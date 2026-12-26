from __future__ import annotations

import copy
import json
import unittest
from pathlib import Path

from tools.federate_repositories import (
    EXPECTED,
    FederationError,
    parse_gitmodules,
    validate_gitmodules,
    validate_manifest,
)

ROOT = Path(__file__).resolve().parents[1]


class RepositoryFederationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads(
            (ROOT / "federation" / "repositories.v3.json").read_text(encoding="utf-8")
        )

    def test_registry_contains_every_requested_source_except_kungen(self):
        self.assertEqual(validate_manifest(self.manifest), [])
        self.assertEqual({item["id"] for item in self.manifest["repositories"]}, set(EXPECTED))
        self.assertNotIn("kungen", {item["id"] for item in self.manifest["repositories"]})
        self.assertEqual(len(self.manifest["repositories"]), 8)

    def test_sha1_sources_are_submodules_and_sha256_sources_are_independent_clones(self):
        for item in self.manifest["repositories"]:
            object_format = item["object_format"]
            kind = item["checkout"]["kind"]
            if object_format == "sha1":
                self.assertEqual(kind, "git-submodule", item["id"])
                self.assertEqual(len(item["pinned_commit"]), 40, item["id"])
            else:
                self.assertEqual(object_format, "sha256", item["id"])
                self.assertEqual(kind, "standalone-sha256-clone", item["id"])
                self.assertEqual(len(item["pinned_commit"]), 64, item["id"])

    def test_every_source_is_pinned_and_has_its_upstream_license(self):
        for item in self.manifest["repositories"]:
            expected_repo, expected_license, _, _, expected_path = EXPECTED[item["id"]]
            self.assertEqual(item["repository"], expected_repo)
            self.assertEqual(item["license"], expected_license)
            self.assertEqual(item["checkout"]["path"], expected_path)
            self.assertTrue(item["license_file"])
            self.assertEqual(item["default_branch"], "main")

    def test_automatic_build_and_execution_are_disabled_for_all_sources(self):
        for item in self.manifest["repositories"]:
            self.assertFalse(item["auto_build"], item["id"])
            self.assertFalse(item["auto_execute"], item["id"])

    def test_duplicate_checkout_paths_are_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][1]["checkout"]["path"] = altered["repositories"][0]["checkout"]["path"]
        self.assertTrue(any("duplicate" in error for error in validate_manifest(altered)))

    def test_wrong_sha_length_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["pinned_commit"] = "main"
        self.assertTrue(any("object id" in error for error in validate_manifest(altered)))

    def test_unknown_repository_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["id"] = "kungen"
        self.assertTrue(any("unexpected repository id" in error for error in validate_manifest(altered)))

    def test_sha256_repository_cannot_be_misdeclared_as_gitlink(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][5]["checkout"]["kind"] = "git-submodule"
        self.assertTrue(any("checkout kind" in error for error in validate_manifest(altered)))

    def test_gitmodules_contains_only_five_sha1_sources(self):
        content = (ROOT / ".gitmodules").read_text(encoding="utf-8")
        config = parse_gitmodules(content)
        self.assertEqual(len(config), 5)
        self.assertEqual(
            validate_gitmodules(ROOT, self.manifest["repositories"]),
            [],
        )
        self.assertNotIn("projects/kaskad", config)
        self.assertFalse(any(path.startswith("federation/") for path in config))

    def test_gitmodules_rejects_unexpected_sections(self):
        with self.assertRaises(FederationError):
            parse_gitmodules('[remote "origin"]\n\turl = https://example.invalid\n')

    def test_inventory_includes_hidden_tracked_files(self):
        for item in self.manifest["repositories"]:
            inventory = item["inventory"]
            self.assertGreater(inventory["tracked_files"], 0)
            self.assertGreater(inventory["tree_entries"], 0)
            self.assertGreater(inventory["hidden_files"], 0)

    def test_dind_license_uses_repository_native_license_file(self):
        dind = next(item for item in self.manifest["repositories"] if item["id"] == "dind")
        self.assertEqual(dind["license_file"], "LICENSE.rpr")

    def test_workbench_source_never_implies_kernel_execution(self):
        for item in self.manifest["repositories"]:
            self.assertNotIn("kernel-module", item["runtime_boundary"])
            self.assertNotIn("kernel", item["runtime_boundary"].lower())


if __name__ == "__main__":
    unittest.main()
