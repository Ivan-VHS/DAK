from __future__ import annotations

import copy
import json
import subprocess
import unittest
from pathlib import Path

from tools.federate_repositories import FederationError, parse_gitmodules, validate_manifest

ROOT = Path(__file__).resolve().parents[1]


class RepositoryFederationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads(
            (ROOT / "federation" / "repositories.v2.json").read_text(encoding="utf-8")
        )

    def test_checked_in_registry_is_valid_and_contains_all_four_sources(self):
        self.assertEqual(validate_manifest(self.manifest), [])
        self.assertEqual(
            {item["repository"] for item in self.manifest["repositories"]},
            {"Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague", "Ivan-VHS/VentuSample"},
        )

    def test_duplicate_repository_path_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][1]["path"] = "ecosystem/Pytyliki"
        self.assertTrue(any("path" in error or "duplicate" in error for error in validate_manifest(altered)))

    def test_overlay_paths_are_dak_owned_trees_not_submodules(self):
        for item in self.manifest["repositories"]:
            self.assertEqual(item["overlay_path"], f"projects/{item['id']}")
            result = subprocess.run(
                ["git", "ls-tree", "HEAD", item["overlay_path"]],
                cwd=ROOT,
                check=True,
                capture_output=True,
                text=True,
            )
            fields = result.stdout.split()
            self.assertEqual(fields[:2], ["040000", "tree"], item["id"])

    def test_wrong_commit_pin_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["pinned_commit"] = "main"
        self.assertTrue(any("pinned_commit" in error for error in validate_manifest(altered)))

    def test_auto_build_and_execute_are_forbidden(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][2]["auto_execute"] = True
        self.assertTrue(any("automatic build and execution" in error for error in validate_manifest(altered)))

    def test_unknown_dependency_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["depends_on"] = ["missing-project"]
        self.assertTrue(any("unknown dependency" in error for error in validate_manifest(altered)))

    def test_dependency_cycle_is_rejected(self):
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["depends_on"] = ["reaper"]
        altered["repositories"][1]["depends_on"] = ["pytyliki"]
        self.assertTrue(any("dependency cycle" in error for error in validate_manifest(altered)))

    def test_gitlink_commit_pins_match_the_federation_registry(self):
        for item in self.manifest["repositories"]:
            for path, expected_sha in (
                (item["path"], item["pinned_commit"]),
                (item["mirror_path"], item["mirror_pinned_commit"]),
            ):
                result = subprocess.run(
                    ["git", "ls-tree", "HEAD", path],
                    cwd=ROOT,
                    check=True,
                    capture_output=True,
                    text=True,
                )
                fields = result.stdout.split()
                self.assertEqual(fields[:2], ["160000", "commit"], f"{item['id']}:{path}")
                self.assertEqual(fields[2], expected_sha, f"{item['id']}:{path}")

    def test_gitmodules_is_one_to_one_with_the_registry(self):
        config = parse_gitmodules((ROOT / ".gitmodules").read_text(encoding="utf-8"))
        expected = {path: item["url"] for item in self.manifest["repositories"] for path in (item["path"], item["mirror_path"])}
        self.assertEqual({key: item["url"] for key, item in config.items()}, expected)

    def test_gitmodules_rejects_unexpected_section(self):
        with self.assertRaises(FederationError):
            parse_gitmodules('[remote "origin"]\n\turl = https://example.invalid\n')

    def test_pytyliki_k3_is_registered_as_a_bounded_host_tool(self):
        pytyliki = next(x for x in self.manifest["repositories"] if x["id"] == "pytyliki")
        self.assertEqual(pytyliki["integration_status"], "host-tool-package")
        self.assertIn("Kaskad K3 standalone CLI", pytyliki["integration_mode"])
        self.assertFalse(pytyliki["auto_execute"])
        self.assertIn("signed int64", pytyliki["responsibility"])

    def test_reaper_is_registered_as_a_native_user_space_workbench(self):
        reaper = next(x for x in self.manifest["repositories"] if x["id"] == "reaper")
        self.assertEqual(reaper["integration_status"], "native-workbench")
        self.assertIn("native DAK Desktop workbench", reaper["integration_mode"])
        self.assertFalse(reaper["auto_build"])
        self.assertFalse(reaper["auto_execute"])

    def test_ventusample_declares_only_an_optional_reaper_dependency(self):
        ventu = next(x for x in self.manifest["repositories"] if x["id"] == "ventusample")
        self.assertEqual(ventu["optional_dependencies"], ["reaper"])
        self.assertEqual(ventu["depends_on"], [])


if __name__ == "__main__":
    unittest.main()
