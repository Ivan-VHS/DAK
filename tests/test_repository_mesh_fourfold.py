from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

from tools.validate_repository_mesh import (
    REGISTRY_PATH,
    SCHEMA_ID,
    build_adjacency,
    collect_four_hop_routes,
    load_registry,
    validate_registry,
)


ROOT = Path(__file__).resolve().parents[1]
SCHEMA_PATH = ROOT / "schemas" / "ivan-vhs-ecosystem-mesh.v1.schema.json"


def power_four(matrix: list[list[int]]) -> list[list[int]]:
    size = len(matrix)

    def multiply(left: list[list[int]], right: list[list[int]]) -> list[list[int]]:
        return [
            [
                sum(left[row][middle] * right[middle][column] for middle in range(size))
                for column in range(size)
            ]
            for row in range(size)
        ]

    result = [row[:] for row in matrix]
    for _ in range(3):
        result = multiply(result, matrix)
    return result


class RepositoryMeshFourfoldTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.data = load_registry()
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))

    def test_registry_matches_json_schema(self) -> None:
        errors = sorted(
            Draft202012Validator(self.schema).iter_errors(self.data),
            key=lambda item: list(item.path),
        )
        self.assertEqual([item.message for item in errors], [])
        self.assertEqual(self.data["schema"], SCHEMA_ID)

    def test_eight_repository_identities_are_preserved(self) -> None:
        actual = {item["id"]: item["repository"] for item in self.data["nodes"]}
        self.assertEqual(len(actual), 8)
        self.assertEqual(actual["dak"], "Ivan-VHS/DAK")
        self.assertEqual(actual["reaper"], "Ivan-VHS/Reaper")
        self.assertEqual(actual["kaskad"], "Ivan-VHS/Kaskad")
        self.assertEqual(actual["ynifed"], "Ivan-VHS/Ynifed")
        self.assertEqual(actual["memento"], "Ivan-VHS/MEMENTO")

    def test_all_edges_have_owners_contracts_and_provenance(self) -> None:
        self.assertEqual(validate_registry(self.data), [])
        node_ids = {item["id"] for item in self.data["nodes"]}
        edge_ids = [item["id"] for item in self.data["links"]]
        self.assertEqual(len(edge_ids), len(set(edge_ids)))
        for edge in self.data["links"]:
            self.assertIn(edge["from"], node_ids)
            self.assertIn(edge["to"], node_ids)
            self.assertNotEqual(edge["from"], edge["to"])
            self.assertTrue(edge["contract"])
            self.assertTrue(edge["source_ref"])

    def test_kaskad_ynifed_direct_path_is_excluded_by_owner_policy(self) -> None:
        pairs = {(item["from"], item["to"]) for item in self.data["links"]}
        excluded = {(item["from"], item["to"]) for item in self.data["excluded_links"]}
        self.assertNotIn(("ynifed", "kaskad"), pairs)
        self.assertNotIn(("kaskad", "ynifed"), pairs)
        self.assertIn(("ynifed", "kaskad"), excluded)
        self.assertIn(("kaskad", "ynifed"), excluded)

    def test_four_recursive_scales_share_the_A4_operator(self) -> None:
        recursion = self.data["recursion"]
        self.assertEqual(recursion["power"], 4)
        self.assertEqual(recursion["notation"], "A^4")
        self.assertEqual(
            [item["scope"] for item in recursion["levels"]],
            ["component", "subsystem", "repository", "federation-mesh"],
        )
        self.assertTrue(recursion["apply_same_operator_at_each_scope"])

    def test_reference_composition_counts_exactly_four_edge_walks(self) -> None:
        matrix = build_adjacency(self.data)
        result = power_four(matrix)
        self.assertEqual(len(result), 8)
        self.assertTrue(any(value > 0 for row in result for value in row))
        self.assertTrue(all(len(row) == 8 for row in result))

    def test_four_hop_routes_preserve_weakest_maturity_and_effect_intersection(self) -> None:
        summary = collect_four_hop_routes(self.data)
        self.assertGreater(summary["count"], 0)
        self.assertTrue(summary["count_is_exact"])
        self.assertFalse(summary["truncated"])
        edges = {item["id"]: item for item in self.data["links"]}
        rank = {
            "planned": 0,
            "specified-not-runtime-certified": 1,
            "specified-only": 2,
            "policy-adapter-only": 3,
            "partial": 4,
            "implemented-interop": 5,
        }
        for route in summary["examples"]:
            self.assertEqual(len(route["link_ids"]), 4)
            self.assertEqual(len(route["nodes"]), 5)
            path_edges = [edges[item] for item in route["link_ids"]]
            weakest = min(
                (item["maturity"] for item in path_edges),
                key=lambda value: rank[value],
            )
            allowed = set(path_edges[0]["effects"])
            for edge in path_edges[1:]:
                allowed.intersection_update(edge["effects"])
            self.assertEqual(route["maturity"], weakest)
            self.assertEqual(route["effects"], sorted(allowed))
            self.assertFalse(route["runtime_authorized"])

    def test_mesh_paths_cannot_enable_side_effects_or_execution(self) -> None:
        policy = self.data["execution_policy"]
        self.assertFalse(policy["automatic_source_mutation"])
        self.assertFalse(policy["automatic_build"])
        self.assertFalse(policy["automatic_execution"])
        self.assertFalse(policy["runtime_gateway"])
        self.assertFalse(policy["kernel_authority_from_mesh"])
        self.assertEqual(policy["device_access_default"], "read-only")
        self.assertEqual(policy["audio_processing_default"], "offline")

    def test_expected_registry_file_is_the_source_of_truth(self) -> None:
        self.assertTrue(REGISTRY_PATH.is_file())
        self.assertEqual(REGISTRY_PATH.name, "ivan-vhs-ecosystem-mesh.v1.json")


if __name__ == "__main__":
    unittest.main()
