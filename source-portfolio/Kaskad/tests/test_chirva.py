from __future__ import annotations

import unittest
from dataclasses import replace

from kaskad_chirva import (
    ChirvaError,
    Edge,
    Node,
    Structure,
    StructureProfile,
    generate_structure,
    structure_metrics,
    validate_structure,
)


class ChirvaTests(unittest.TestCase):
    def test_generation_is_deterministic_and_valid(self) -> None:
        first = generate_structure((2, 3, 2), seed=731)
        second = generate_structure((2, 3, 2), seed=731)
        self.assertEqual(first, second)
        self.assertEqual(validate_structure(first), ())
        metrics = structure_metrics(first)
        self.assertEqual(metrics.node_count, 7)
        self.assertEqual(metrics.component_count, 1)
        self.assertGreaterEqual(metrics.edge_count, 6)

    def test_seed_changes_generated_edges(self) -> None:
        first = generate_structure((3, 4, 2), seed=1)
        second = generate_structure((3, 4, 2), seed=2)
        self.assertNotEqual(first.edges, second.edges)

    def test_budget_is_enforced(self) -> None:
        with self.assertRaises(ChirvaError):
            generate_structure((8, 8), seed=4, profile=StructureProfile(max_nodes=10))

    def test_disconnected_structure_is_rejected(self) -> None:
        graph = Structure(
            schema="kaskad.chirva.structure.v1",
            seed=1,
            layer_sizes=(2,),
            nodes=(Node("a", 0), Node("b", 0)),
            edges=(),
        )
        self.assertIn("structure is not weakly connected", validate_structure(graph))

    def test_cycle_is_rejected(self) -> None:
        graph = Structure(
            schema="kaskad.chirva.structure.v1",
            seed=1,
            layer_sizes=(2,),
            nodes=(Node("a", 0), Node("b", 0)),
            edges=(Edge("a", "b"), Edge("b", "a")),
        )
        self.assertIn("directed cycle detected", validate_structure(graph))

    def test_duplicate_and_dangling_edges_are_reported(self) -> None:
        graph = Structure(
            schema="kaskad.chirva.structure.v1",
            seed=1,
            layer_sizes=(2,),
            nodes=(Node("a", 0), Node("b", 0)),
            edges=(Edge("a", "b"), Edge("a", "b"), Edge("b", "missing")),
        )
        errors = validate_structure(graph, StructureProfile(require_weak_connectivity=False))
        self.assertTrue(any(error.startswith("duplicate edge") for error in errors))
        self.assertTrue(any(error.startswith("dangling edge") for error in errors))

    def test_profile_can_allow_disconnected_acyclic_graphs(self) -> None:
        graph = Structure(
            schema="kaskad.chirva.structure.v1",
            seed=1,
            layer_sizes=(2,),
            nodes=(Node("a", 0), Node("b", 0)),
            edges=(),
        )
        profile = StructureProfile(require_weak_connectivity=False)
        self.assertEqual(validate_structure(graph, profile), ())

    def test_invalid_generation_parameters_are_rejected(self) -> None:
        with self.assertRaises(ChirvaError):
            generate_structure((1, 0), seed=0)
        with self.assertRaises(ChirvaError):
            generate_structure((1, 1), seed=0, extra_edge_ratio=2.0)

    def test_metrics_require_a_valid_structure(self) -> None:
        graph = Structure(
            schema="kaskad.chirva.structure.v1",
            seed=1,
            layer_sizes=(1,),
            nodes=(Node("a", 0),),
            edges=(Edge("a", "a"),),
        )
        with self.assertRaises(ChirvaError):
            structure_metrics(graph)


if __name__ == "__main__":
    unittest.main()
