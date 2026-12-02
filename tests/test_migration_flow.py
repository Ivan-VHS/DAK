from __future__ import annotations

import copy
import json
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

    def test_graph_contains_all_six_repositories_and_two_dak_components(self):
        self.assertEqual(
            {item["repository"] for item in self.graph["repositories"]},
            {
                "Ivan-VHS/Kaskad",
                "Ivan-VHS/Reaper",
                "Ivan-VHS/Pytyliki",
                "Ivan-VHS/DAK",
                "Ivan-VHS/OPlague",
                "Ivan-VHS/VentuSample",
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


if __name__ == "__main__":
    unittest.main()
