from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from tools.contracts.validate_governance import validate_register


SCHEMA = {
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "type": "object",
    "required": ["schema_version", "documents"],
    "properties": {
        "schema_version": {"const": 1},
        "documents": {
            "type": "array",
            "items": {
                "type": "object",
                "required": ["id", "path", "status"],
                "properties": {
                    "id": {"type": "string"},
                    "path": {"type": "string"},
                    "status": {"type": "string"},
                },
            },
        },
    },
}


class GovernanceContractTests(unittest.TestCase):
    def _repository(self, frontmatter_status: str = "draft") -> Path:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        (root / "data/governance").mkdir(parents=True)
        (root / "data/schemas").mkdir(parents=True)
        (root / "docs/governance").mkdir(parents=True)
        (root / "data/schemas/readiness.schema.json").write_text(
            json.dumps(SCHEMA), encoding="utf-8"
        )
        (root / "data/governance/readiness.json").write_text(
            json.dumps({
                "schema_version": 1,
                "documents": [{
                    "id": "KNGN-GOV-001",
                    "path": "docs/governance/charter.md",
                    "status": "draft",
                }],
            }), encoding="utf-8"
        )
        (root / "docs/governance/charter.md").write_text(
            f"---\nid: KNGN-GOV-001\nstatus: {frontmatter_status}\ntitle: Charter\nversion: 1\n---\n",
            encoding="utf-8",
        )
        return root

    def test_matching_register_and_frontmatter_pass(self) -> None:
        self.assertEqual(validate_register(self._repository()), [])

    def test_frontmatter_drift_fails(self) -> None:
        errors = validate_register(self._repository(frontmatter_status="review"))
        self.assertTrue(any("does not match readiness register" in item for item in errors))

    def test_missing_registered_document_fails(self) -> None:
        root = self._repository()
        (root / "docs/governance/charter.md").unlink()
        errors = validate_register(root)
        self.assertTrue(any("does not exist" in item for item in errors))

    def test_duplicate_document_identity_fails(self) -> None:
        root = self._repository()
        register_path = root / "data/governance/readiness.json"
        register = json.loads(register_path.read_text(encoding="utf-8"))
        register["documents"].append(dict(register["documents"][0]))
        register_path.write_text(json.dumps(register), encoding="utf-8")
        errors = validate_register(root)
        self.assertTrue(any("duplicate document id" in item for item in errors))


if __name__ == "__main__":
    unittest.main()
