from __future__ import annotations

import copy
import json
import re
import unittest
from pathlib import Path

from tools.validate_migration_flow import (
    GRAPH_PATH,
    PACKAGE_DIR,
    read_json,
    validate_graph,
    validate_package,
)


class UnifiedFlowTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.graph = read_json(GRAPH_PATH)
        cls.package_path = PACKAGE_DIR / "kaskad-k3pd-proof-reference.v1.json"
        cls.package = read_json(cls.package_path)

    def test_canonical_graph_is_valid(self):
        self.assertEqual(validate_graph(self.graph), [])

    def test_kaskad_proof_reference_package_is_valid_for_reaper(self):
        self.assertEqual(
            validate_package(self.package, self.graph, "Ivan-VHS/Reaper"),
            [],
        )

    def test_graph_contains_all_nine_repositories_and_two_dak_components(self):
        self.assertEqual(
            {item["repository"] for item in self.graph["repositories"]},
            {
                "Ivan-VHS/Kaskad",
                "Ivan-VHS/Reaper",
                "Ivan-VHS/Pytyliki",
                "Ivan-VHS/DAK",
                "Ivan-VHS/OPlague",
                "Ivan-VHS/VentuSample",
                "Ivan-VHS/Ynifed",
                "Ivan-VHS/MEMENTO",
                "Ivan-VHS/SAM",
            },
        )
        self.assertEqual({item["id"] for item in self.graph["components"]}, {"mora", "portal"})

    def test_repository_identity_drift_is_rejected(self):
        altered = copy.deepcopy(self.graph)
        altered["repositories"][0]["repository"] = "Ivan-VHS/Unknown"
        self.assertTrue(any("identity" in error for error in validate_graph(altered)))

    def test_repository_dependency_cycle_is_rejected(self):
        altered = copy.deepcopy(self.graph)
        altered["edges"].append({
            "from": "reaper",
            "to": "kaskad",
            "contract": "cycle.test.v1",
            "artifact_kind": "documentation-evidence",
            "maturity": "planned",
            "runtime_dependency": False,
            "transfer": "test",
        })
        self.assertTrue(any("cycle" in error for error in validate_graph(altered)))

    def test_reverse_release_stage_dependency_is_rejected(self):
        altered = copy.deepcopy(self.graph)
        altered["release_stages"][0]["members"].remove("kaskad")
        altered["release_stages"][4]["members"].append("kaskad")
        self.assertTrue(any("reverse dependency" in error for error in validate_graph(altered)))

    def test_distributed_atomic_merge_claim_is_rejected(self):
        altered = copy.deepcopy(self.graph)
        altered["consistency_model"]["distributed_atomic_merge"] = True
        self.assertTrue(any("atomic merge" in error for error in validate_graph(altered)))

    def test_missing_migration_trigger_is_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["trigger"] = "ordinary-change"
        self.assertTrue(any("trigger must be" in error for error in validate_package(altered, self.graph)))

    def test_runtime_dependency_is_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["compatibility"]["requires_runtime_dependency"] = True
        self.assertTrue(any("runtime dependencies" in error for error in validate_package(altered, self.graph)))

    def test_invalid_source_commit_is_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["source"]["commit"] = "main"
        self.assertTrue(any("commit" in error for error in validate_package(altered, self.graph)))

    def test_sha256_source_commit_is_accepted(self):
        altered = copy.deepcopy(self.package)
        altered["source"]["commit"] = "a" * 64
        self.assertFalse(any("commit" in error for error in validate_package(altered, self.graph)))

    def test_path_traversal_is_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["source"]["paths"][0] = "../outside.md"
        self.assertTrue(any("safe" in error for error in validate_package(altered, self.graph)))

    def test_unknown_target_is_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["targets"][0]["repository"] = "Ivan-VHS/Unknown"
        self.assertTrue(any("not registered" in error for error in validate_package(altered, self.graph)))

    def test_target_requires_matching_graph_edge(self):
        altered = copy.deepcopy(self.package)
        altered["targets"][0]["interface"] = "wrong.interface.v1"
        self.assertTrue(any("must match" in error for error in validate_package(altered, self.graph)))

    def test_duplicate_targets_are_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["targets"].append(copy.deepcopy(altered["targets"][0]))
        self.assertTrue(any("duplicate package target" in error for error in validate_package(altered, self.graph)))

    def test_code_transfer_and_execution_are_rejected(self):
        altered = copy.deepcopy(self.package)
        altered["policy"]["source_code_transfer"] = True
        altered["policy"]["source_execution"] = True
        errors = validate_package(altered, self.graph)
        self.assertTrue(any("source_code_transfer" in error for error in errors))
        self.assertTrue(any("source_execution" in error for error in errors))

    def test_package_must_target_the_requested_repository(self):
        self.assertTrue(
            any("does not target" in error for error in validate_package(
                self.package, self.graph, "Ivan-VHS/Pytyliki"
            ))
        )

    def test_duplicate_json_keys_are_rejected(self):
        with self.assertRaisesRegex(ValueError, "duplicate JSON key"):
            from tools.validate_migration_flow import _object_without_duplicate_keys
            _object_without_duplicate_keys([("schema", "a"), ("schema", "b")])


    def test_dak_owned_portal_component_has_a_publishable_entry_point(self):
        repository_root = GRAPH_PATH.parents[1]
        portal_page = repository_root / "portal" / "index.html"
        portal_css = repository_root / "portal" / "assets" / "portal.css"
        self.assertTrue(portal_page.is_file(), "the graph-declared Portal entry point must exist")
        self.assertTrue(portal_css.is_file(), "the Portal stylesheet must exist")
        page = portal_page.read_text(encoding="utf-8")
        for repository in (
            "Ivan-VHS/Kaskad",
            "Ivan-VHS/Reaper",
            "Ivan-VHS/Pytyliki",
            "Ivan-VHS/DAK",
            "Ivan-VHS/OPlague",
            "Ivan-VHS/VentuSample",
            "Ivan-VHS/Ynifed",
            "Ivan-VHS/MEMENTO",
            "Ivan-VHS/SAM",
        ):
            self.assertIn(f"https://github.com/{repository}", page)
        self.assertIn("federation/unified-flow.v1.json", page)

    def test_portal_is_static_and_does_not_load_executable_peer_code(self):
        repository_root = GRAPH_PATH.parents[1]
        page = (repository_root / "portal" / "index.html").read_text(encoding="utf-8")
        self.assertNotRegex(page.lower(), r"<\s*script\b")
        self.assertIn('href="assets/portal.css"', page)
        self.assertIn("actions", page.lower())

    def test_portal_styles_include_responsive_and_accessibility_rules(self):
        repository_root = GRAPH_PATH.parents[1]
        stylesheet = (repository_root / "portal" / "assets" / "portal.css").read_text(encoding="utf-8")
        self.assertIn("@media (max-width: 680px)", stylesheet)
        self.assertIn(":focus-visible", stylesheet)
        self.assertIn("prefers-reduced-motion", stylesheet)



    def test_portal_ledger_maturity_is_derived_from_canonical_graph(self):
        repository_root = GRAPH_PATH.parents[1]
        page = (repository_root / "portal" / "index.html").read_text(encoding="utf-8")
        rows = re.findall(r"<tr>(.*?)</tr>", page, flags=re.DOTALL)
        repository_names = {
            "kaskad": "Kaskad",
            "reaper": "Reaper",
            "pytyliki": "Pytyliki",
            "dak": "DAK",
            "oplague": "OPlague",
            "ventusample": "VentuSample",
            "ynifed": "Ynifed",
            "memento": "MEMENTO",
            "sam": "SAM",
        }
        maturity_labels = {
            "documentation-reference-only": "Documentation reference",
            "implemented-interoperability": "Implemented interoperability",
            "specified-only": "Specified only",
            "planned": "Planned",
            "partial": "Partial",
        }
        visible_edges = (
            ("kaskad", "reaper", "kaskad.reaper.math-evidence.v1"),
            ("pytyliki", "reaper", "pytyliki.c-abi.v1"),
            ("pytyliki", "oplague", "pytyliki.c-abi.v1"),
            ("oplague", "reaper", "oplage.device-snapshot.v1"),
            ("reaper", "dak", "reaper.dak-system-contract.v1"),
            ("ventusample", "reaper", "ventusample.pack.v1"),
            ("pytyliki", "dak", "pytyliki.dak-diagnostic-profile.v1"),
            ("oplague", "dak", "oplage.dak-device-evidence.v1"),
            ("ynifed", "reaper", "ynifed.reaper-source-migration.v1"),
            ("memento", "reaper", "memento.reaper-source-migration.v1"),
            ("sam", "reaper", "sam.reaper-source-migration.v1"),
        )
        for source, target, contract in visible_edges:
            edge = next(
                item for item in self.graph["edges"]
                if item["from"] == source and item["to"] == target and item["contract"] == contract
            )
            row = next((item for item in rows if contract in item), "")
            self.assertTrue(row, f"Portal ledger is missing {source}->{target} {contract}")
            self.assertRegex(row, rf"<td>\s*{re.escape(repository_names[source])}\s*</td>")
            self.assertRegex(row, rf"<td>\s*{re.escape(repository_names[target])}\s*</td>")
            self.assertIn(maturity_labels[edge["maturity"]], row)

    def test_pages_workflow_upload_path_matches_portal_component(self):
        repository_root = GRAPH_PATH.parents[1]
        workflow = (repository_root / ".github" / "workflows" / "portal-pages.yml").read_text(encoding="utf-8")
        self.assertIn("path: portal", workflow)



if __name__ == "__main__":
    unittest.main()
