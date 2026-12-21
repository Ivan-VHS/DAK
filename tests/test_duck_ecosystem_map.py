from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from validate_duck_ecosystem_map import read_json, validate_map, validate_repository


class DuckEcosystemMapTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.data = read_json(ROOT / ".architecture" / "duck-ecosystem.v1.json")
        cls.schema = read_json(ROOT / ".architecture" / "duck-ecosystem.v1.schema.json")

    def test_committed_map_matches_schema_and_references(self) -> None:
        self.assertEqual(validate_repository(ROOT), [])

    def test_unknown_integration_peer_is_rejected(self) -> None:
        data = json.loads(json.dumps(self.data))
        data["repositories"][0]["integrates_with"].append("unknown-peer")
        errors = validate_map(data, self.schema)
        self.assertTrue(any("unknown peer" in item for item in errors))

    def test_unknown_edge_endpoint_is_rejected(self) -> None:
        data = json.loads(json.dumps(self.data))
        data["integration_edges"][0]["to"] = "not-a-repository"
        errors = validate_map(data, self.schema)
        self.assertTrue(any("unknown repository" in item for item in errors))

    def test_duplicate_repository_identity_is_rejected(self) -> None:
        data = json.loads(json.dumps(self.data))
        data["repositories"].append(json.loads(json.dumps(data["repositories"][0])))
        errors = validate_map(data, self.schema)
        self.assertTrue(any("duplicate repository ids" in item for item in errors))
        self.assertTrue(any("duplicate repository names" in item for item in errors))

    def test_os_product_name_is_canonical(self) -> None:
        data = json.loads(json.dumps(self.data))
        data["product"]["name"] = "DAK OS"
        errors = validate_map(data, self.schema)
        self.assertTrue(any("product.name must remain Duck" in item for item in errors))


if __name__ == "__main__":
    unittest.main()
