from __future__ import annotations

import copy
import json
import tempfile
import unittest
from pathlib import Path

from tools.federate_repositories import (
    FederationError,
    parse_gitmodules,
    validate_gitlinks,
    validate_gitmodules,
    validate_manifest,
    validate_overlay_trees,
)

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = {
    "Ivan-VHS/Pytyliki",
    "Ivan-VHS/Reaper",
    "Ivan-VHS/OPlague",
    "Ivan-VHS/VentuSample",
}


class SourcePortfolioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(
            (ROOT / "federation" / "repositories.v2.json").read_text(encoding="utf-8")
        )

    def test_checked_in_registry_is_valid_and_contains_all_five_sources(self):
        self.assertEqual(validate_manifest(self.manifest), [])
        self.assertEqual(
            {item["repository"] for item in self.manifest["repositories"]},
            {"Ivan-VHS/Pytyliki", "Ivan-VHS/Reaper", "Ivan-VHS/OPlague", "Ivan-VHS/VentuSample", "Ivan-VHS/Kaskad"},
        )

    def test_three_source_layers_are_disjoint(self) -> None:
        self.assertEqual(self.manifest["source_root"], "ecosystem")
        for item in self.manifest["repositories"]:
            self.assertEqual(item["path"], f"ecosystem/{item['repository'].split('/')[-1]}")
            self.assertEqual(item["overlay_path"], f"projects/{item['id']}")
            self.assertNotEqual(item["path"], item["overlay_path"])

    def test_duplicate_upstream_path_is_rejected(self) -> None:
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
        self.assertTrue(any("object id" in error for error in validate_manifest(altered)))

    def test_overlay_cannot_be_replaced_by_upstream_checkout(self) -> None:
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["overlay_path"] = altered["repositories"][0]["path"]
        self.assertTrue(any("overlay" in error or "separate" in error for error in validate_manifest(altered)))

    def test_auto_build_and_execute_are_forbidden(self) -> None:
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][2]["auto_execute"] = True
        self.assertTrue(any("automatic build and execution" in error for error in validate_manifest(altered)))

    def test_unknown_dependency_is_rejected(self) -> None:
        altered = copy.deepcopy(self.manifest)
        altered["repositories"][0]["depends_on"] = ["missing-project"]
        self.assertTrue(any("unknown dependency" in error for error in validate_manifest(altered)))

    def test_all_eleven_sources_have_unique_materialization_paths(self):
        paths = [item["path"] for item in self.registry["repositories"]]
        self.assertEqual(len(paths), 11)
        self.assertEqual(len(paths), len(set(paths)))
        self.assertTrue({"source-portfolio/Noi", "source-portfolio/Builder-UPT", "source-portfolio/Kungen"}.issubset(set(paths)))

    def test_gitmodules_is_one_to_one_with_ecosystem_registry(self) -> None:
        config = parse_gitmodules((ROOT / ".gitmodules").read_text(encoding="utf-8"))
        expected = {item["path"]: item["url"] for item in self.manifest["repositories"]}
        self.assertEqual({key: item["url"] for key, item in config.items()}, expected)
        self.assertEqual(validate_gitmodules(ROOT, self.manifest["repositories"]), [])

    def test_gitmodules_rejects_unexpected_section(self) -> None:
        with self.assertRaises(FederationError):
            parse_gitmodules('[remote "origin"]\n\turl = https://example.invalid\n')

    def test_gitmodules_rejects_federation_and_stale_projects_paths(self) -> None:
        original = (ROOT / ".gitmodules").read_text(encoding="utf-8")
        invalid = original + (
            '\n[submodule "federation/Pytyliki"]\n'
            '\tpath = federation/Pytyliki\n'
            '\turl = https://github.com/Ivan-VHS/Pytyliki.git\n'
        )
        from tempfile import TemporaryDirectory
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / ".gitmodules").write_text(invalid, encoding="utf-8")
            self.assertTrue(validate_gitmodules(root, self.manifest["repositories"]))

    def test_gitlink_commit_pins_match_the_v2_registry(self) -> None:
        errors = validate_gitlinks(ROOT, self.manifest["repositories"])
        self.assertEqual(errors, [])

    def test_federation_contains_no_upstream_gitlinks(self) -> None:
        result = subprocess.run(
            ["git", "ls-tree", "-r", "--full-tree", "HEAD", "federation"],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        )
        linked = []
        for line in result.stdout.splitlines():
            metadata, _, path = line.partition("\t")
            fields = metadata.split()
            if fields and fields[0] == "160000":
                linked.append(path)
        self.assertEqual(linked, [])

    def test_duck_owned_overlay_roots_remain_normal_trees(self) -> None:
        self.assertEqual(validate_overlay_trees(ROOT, self.manifest["repositories"]), [])

    def test_kaskad_is_not_a_source_submodule(self) -> None:
        config = parse_gitmodules((ROOT / ".gitmodules").read_text(encoding="utf-8"))
        self.assertNotIn("projects/kaskad", config)
        result = subprocess.run(
            ["git", "ls-tree", "HEAD", "projects/kaskad"],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertTrue(result.stdout.startswith("040000 tree "))

    def test_reaper_is_a_native_user_space_workbench(self) -> None:
        reaper = next(item for item in self.manifest["repositories"] if item["id"] == "reaper")
        self.assertEqual(reaper["integration_status"], "native-workbench")
        self.assertIn("native DAK Desktop workbench", reaper["integration_mode"])
        self.assertFalse(reaper["auto_build"])
        self.assertFalse(reaper["auto_execute"])

    def test_ventusample_declares_only_an_optional_reaper_dependency(self) -> None:
        ventu = next(item for item in self.manifest["repositories"] if item["id"] == "ventusample")
        self.assertEqual(ventu["optional_dependencies"], ["reaper"])
        self.assertEqual(ventu["depends_on"], [])


if __name__ == "__main__":
    unittest.main()
