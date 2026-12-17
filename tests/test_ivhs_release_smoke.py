from __future__ import annotations

import json
import unittest
from pathlib import Path

from tools.ivhs_release_orchestrator import (
    build_compatibility_matrix,
    build_dependency_graph,
    validate_migration_registry,
    validate_release_policy,
)

ROOT = Path(__file__).resolve().parents[1]


class EcosystemReleaseSmokeTests(unittest.TestCase):
    def test_release_policy_is_well_formed(self):
        policy = json.loads((ROOT / "federation/ivhs-release-policy.v1.json").read_text())
        self.assertEqual(validate_release_policy(policy), [])

    def test_empty_migration_registry_is_valid_but_pending(self):
        registry = json.loads((ROOT / "federation/ivhs-migration-registry.v1.json").read_text())
        self.assertEqual(validate_migration_registry(registry), [])
        self.assertEqual(registry["review"]["status"], "pending")

    def test_kaskad_is_not_a_runtime_dependency_node(self):
        catalog = {"repositories": [
            {"id": "kaskad", "full_name": "Ivan-VHS/Kaskad", "commit_sha": "a" * 40,
             "dependency_scope": "mathematical-only", "release_role": "research",
             "contract": {"integrations": []}},
            {"id": "reaper", "full_name": "Ivan-VHS/Reaper", "commit_sha": "b" * 40,
             "dependency_scope": "runtime-and-contracts", "release_role": "language",
             "contract": {"integrations": []}},
        ]}
        graph = build_dependency_graph(catalog)
        self.assertEqual(len(graph["edges"]), 0)

    def test_matrix_marks_undeclared_relation_independent(self):
        catalog = {"generated_at": None, "repositories": [
            {"id": "reaper", "full_name": "Ivan-VHS/Reaper", "dependency_scope": "runtime-and-contracts"},
            {"id": "oplague", "full_name": "Ivan-VHS/OPlague", "dependency_scope": "runtime-and-contracts"},
        ]}
        matrix = build_compatibility_matrix(catalog, {"edges": []})
        self.assertEqual({cell["status"] for cell in matrix["cells"]}, {"independent"})


if __name__ == "__main__":
    unittest.main()
