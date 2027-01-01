from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from validate_portfolio_task import validate_task_record


class PortfolioTaskGateTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp_dir = tempfile.TemporaryDirectory()
        self.root = Path(self.temp_dir.name)
        (self.root / "artifacts").mkdir()
        (self.root / "artifacts" / "result.json").write_text("{}\\n", encoding="utf-8")
        self.record = {
            "schema_version": 1,
            "task_id": "2027-01-01-duck-zero-na-portfolio-gate",
            "repository": "Ivan-VHS/DAK",
            "contribution": (
                "Implement a fail-closed local admission gate for Duck portfolio tasks, "
                "including verified deliverable paths, source commit provenance and test receipts."
            ),
            "deliverables": ["artifacts/result.json"],
            "evidence": "Artifact commit " + "a" * 40 + "; focused unit tests and local gate command passed.",
            "verification": {
                "source_commit": "a" * 40,
                "branch": "feat/2027-01-01-duck-zero-na-portfolio-gate",
                "checks": [{
                    "name": "unit tests",
                    "command": "python3 -m unittest discover -s tests -p test_portfolio_task_gate.py -v",
                    "result": "passed",
                }],
                "portfolio_gate": "pending",
            },
            "status": "implemented",
        }

    def tearDown(self) -> None:
        self.temp_dir.cleanup()

    def test_accepts_complete_local_task_receipt(self) -> None:
        self.assertEqual([], validate_task_record(self.record, self.root))

    def test_rejects_wrong_repository(self) -> None:
        self.record["repository"] = "Ivan-VHS/Other"
        self.assertTrue(any("repository: expected" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_omission_marker(self) -> None:
        self.record["contribution"] = "Not applicable to the local implementation; no change was made."
        self.assertTrue(any("omission" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_path_traversal(self) -> None:
        self.record["deliverables"] = ["../outside.json"]
        self.assertTrue(any("escapes the repository" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_missing_deliverable(self) -> None:
        self.record["deliverables"] = ["artifacts/missing.json"]
        self.assertTrue(any("does not exist" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_symlink_deliverable(self) -> None:
        outside = self.root.parent / "portfolio-gate-outside.json"
        outside.write_text("{}\\n", encoding="utf-8")
        try:
            (self.root / "artifacts" / "linked.json").symlink_to(outside)
            self.record["deliverables"] = ["artifacts/linked.json"]
            self.assertTrue(any("symlink" in item for item in validate_task_record(self.record, self.root)))
        finally:
            outside.unlink(missing_ok=True)

    def test_rejects_malformed_source_commit(self) -> None:
        self.record["verification"]["source_commit"] = "abc123"
        self.assertTrue(any("40-character" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_evidence_without_the_source_commit(self) -> None:
        self.record["evidence"] = "A local command passed and the deliverable is present in the branch."
        self.assertTrue(any("evidence text must include" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_unpassed_local_check(self) -> None:
        self.record["verification"]["checks"][0]["result"] = "pending"
        self.assertTrue(any("must be passed" in item for item in validate_task_record(self.record, self.root)))

    def test_verified_requires_global_portfolio_gate(self) -> None:
        self.record["status"] = "verified"
        self.assertTrue(any("requires a passed Reaper" in item for item in validate_task_record(self.record, self.root)))

    def test_rejects_duplicate_deliverable_paths(self) -> None:
        self.record["deliverables"] = ["artifacts/result.json", "artifacts/result.json"]
        self.assertTrue(any("duplicate file paths" in item for item in validate_task_record(self.record, self.root)))


if __name__ == "__main__":
    unittest.main()
