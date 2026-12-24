import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from validate_module_boundaries import validate_document


class ModuleBoundaryAuditTests(unittest.TestCase):
    def test_valid_module_graph(self):
        data = {"repository": "Ivan-VHS/Example", "modules": [
            {"id": "domain", "target": "domain", "sources": ["src/domain.c"], "depends_on": []},
            {"id": "adapter", "target": "adapter", "sources": ["src/adapter.c"], "depends_on": ["domain"]},
        ]}
        self.assertEqual([], validate_document(data, "Ivan-VHS/Example"))

    def test_rejects_cycle_and_missing_dependency(self):
        data = {"repository": "Ivan-VHS/Example", "modules": [
            {"id": "a", "depends_on": ["b"]}, {"id": "b", "depends_on": ["a", "missing"]},
        ]}
        errors = validate_document(data)
        self.assertTrue(any("dependency cycle" in item for item in errors))
        self.assertTrue(any("not declared" in item for item in errors))

    def test_rejects_duplicate_ids_and_targets(self):
        data = {"repository": "Ivan-VHS/Example", "modules": [
            {"id": "core", "target": "shared"}, {"id": "core", "target": "shared"},
        ]}
        errors = validate_document(data)
        self.assertTrue(any("duplicate id" in item for item in errors))

    def test_rejects_path_traversal(self):
        data = {"repository": "Ivan-VHS/Example", "modules": [
            {"id": "core", "sources": ["../outside.c"]},
        ]}
        self.assertTrue(any("escapes the repository" in item for item in validate_document(data)))

    def test_accepts_layer_manifest(self):
        data = {"repository": "Ivan-VHS/Example", "layers": [
            {"id": "domain", "owner": "core", "current_paths": ["src/domain/"], "depends_on": []},
            {"id": "adapter", "owner": "host", "current_paths": ["src/adapter/"], "depends_on": ["domain"]},
        ], "forbidden_edges": [["adapter", "kernel"]]}
        self.assertEqual([], validate_document(data, "Ivan-VHS/Example"))

    def test_accepts_explicit_external_dependency(self):
        data = {"repository": "Ivan-VHS/Example", "external_dependencies": ["sqlite3"],
                "modules": [{"id": "store", "depends_on": ["sqlite3"]}]}
        self.assertEqual([], validate_document(data, "Ivan-VHS/Example"))

    def test_checks_repository_identity(self):
        data = {"repository": "Ivan-VHS/Other", "modules": [{"id": "core"}]}
        self.assertTrue(any("expected" in item for item in validate_document(data, "Ivan-VHS/Example")))


if __name__ == "__main__":
    unittest.main()
