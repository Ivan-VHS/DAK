import unittest
from pathlib import Path

from system_graph_contract import MATURITY_VALUES, validate_roadmap


def make_domain(domain_id, number, dependencies=None):
    return {
        "id": domain_id,
        "number": number,
        "title": domain_id.replace("-", " ").title(),
        "maturity": "policy_only",
        "current_boundary": "Current implementation boundary.",
        "current_evidence": ["docs/ARCHITECTURE.md"],
        "verification": ["tests/example_test.py"],
        "depends_on": dependencies or [],
        "next_gate": "Implement and verify the next bounded slice.",
        "acceptance": ["A focused regression test passes."],
    }


def make_roadmap(domains):
    return {
        "schema": "ivan-vhs.duckos-full-system-roadmap.v1",
        "version": 1,
        "maturity_values": sorted(MATURITY_VALUES),
        "domains": domains,
    }


class SystemGraphContractTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(__file__).resolve().parents[1]

    def test_accepts_a_valid_dependency_graph(self):
        roadmap = make_roadmap([
            make_domain("memory-management", 1),
            make_domain("processes", 2, ["memory-management"]),
        ])

        errors, domain_count, dependency_count = validate_roadmap(roadmap, self.root)

        self.assertEqual(errors, [])
        self.assertEqual(domain_count, 2)
        self.assertEqual(dependency_count, 1)

    def test_rejects_unknown_dependency(self):
        roadmap = make_roadmap([
            make_domain("processes", 1, ["missing-domain"]),
        ])

        errors, _, _ = validate_roadmap(roadmap, self.root)

        self.assertTrue(any("unknown dependency" in error for error in errors))

    def test_rejects_dependency_cycle(self):
        roadmap = make_roadmap([
            make_domain("memory-management", 1, ["processes"]),
            make_domain("processes", 2, ["memory-management"]),
        ])

        errors, _, _ = validate_roadmap(roadmap, self.root)

        self.assertTrue(any("dependency cycle" in error for error in errors))

    def test_rejects_unsafe_evidence_path(self):
        domain = make_domain("memory-management", 1)
        domain["current_evidence"] = ["../../outside.txt"]
        roadmap = make_roadmap([domain])

        errors, _, _ = validate_roadmap(roadmap, self.root)

        self.assertTrue(any("unsafe path" in error for error in errors))

    def test_rejects_duplicate_domain_numbers(self):
        roadmap = make_roadmap([
            make_domain("memory-management", 1),
            make_domain("processes", 1),
        ])

        errors, _, _ = validate_roadmap(roadmap, self.root)

        self.assertTrue(any("duplicate system domain number" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
