from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

from tools.federate_repositories import EXPECTED, _file_inventory, validate_manifest

ROOT = Path(__file__).resolve().parents[1]


class SourcePortfolioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.registry = json.loads(
            (ROOT / "federation" / "repositories.v5.json").read_text(encoding="utf-8")
        )

    def test_registry_has_all_eleven_current_sources(self):
        self.assertEqual(validate_manifest(self.registry), [])
        ids = {item["id"] for item in self.registry["repositories"]}
        self.assertEqual(ids, set(EXPECTED))
        self.assertEqual(len(ids), 11)
        self.assertTrue({"noi", "kungen", "builder-upt"}.issubset(ids))

    def test_sha1_and_sha256_sources_have_distinct_valid_formats(self):
        for item in self.registry["repositories"]:
            expected = EXPECTED[item["id"]][2]
            self.assertEqual(item["object_format"], expected)
            self.assertEqual(len(item["pinned_commit"]), 40 if expected == "sha1" else 64)

    def test_every_source_is_materialized_under_its_own_directory(self):
        for item in self.registry["repositories"]:
            _, license_id, _, name, license_file = EXPECTED[item["id"]]
            self.assertEqual(item["path"], f"source-portfolio/{name}")
            self.assertEqual(item["license"], license_id)
            self.assertEqual(item["license_file"], license_file)

    def test_duplicate_materialization_paths_are_rejected(self):
        altered = copy.deepcopy(self.registry)
        altered["repositories"][1]["path"] = altered["repositories"][0]["path"]
        self.assertTrue(any("duplicated" in error for error in validate_manifest(altered)))

    def test_short_or_branch_name_pins_are_rejected(self):
        altered = copy.deepcopy(self.registry)
        altered["repositories"][0]["pinned_commit"] = "main"
        self.assertTrue(any("object id" in error for error in validate_manifest(altered)))

    def test_automatic_build_and_execution_are_disabled(self):
        for item in self.registry["repositories"]:
            self.assertFalse(item["auto_build"])
            self.assertFalse(item["auto_execute"])

    def test_all_sources_preserve_upstream_license_file_names(self):
        for item in self.registry["repositories"]:
            self.assertEqual(item["license_file"], EXPECTED[item["id"]][4])

    def test_dotfiles_are_counted_as_materialized_source_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / ".hidden").write_text("hidden", encoding="utf-8")
            (root / "nested").mkdir()
            (root / "nested" / ".config").write_text("config", encoding="utf-8")
            (root / "README.md").write_text("readme", encoding="utf-8")
            inventory = _file_inventory(root)
            self.assertEqual(inventory["tracked_files"], 3)
            self.assertEqual(inventory["hidden_files"], 2)
            self.assertEqual(inventory["tracked_bytes"], len("hiddenconfigreadme"))

    def test_new_workbenches_keep_their_independent_licenses(self):
        by_id = {item["id"]: item for item in self.registry["repositories"]}
        self.assertEqual(by_id["noi"]["license"], "MIT")
        self.assertEqual(by_id["kungen"]["license"], "Apache-2.0")
        self.assertEqual(by_id["builder-upt"]["license"], "MIT")
        self.assertEqual(by_id["noi"]["object_format"], "sha256")
        self.assertEqual(by_id["kungen"]["object_format"], "sha256")
        self.assertEqual(by_id["builder-upt"]["object_format"], "sha256")

    def test_no_source_is_declared_a_kernel_module(self):
        for item in self.registry["repositories"]:
            self.assertNotIn("kernel-module", item["runtime_boundary"].lower())
            self.assertNotIn("kernel driver", item["runtime_boundary"].lower())


if __name__ == "__main__":
    unittest.main()
