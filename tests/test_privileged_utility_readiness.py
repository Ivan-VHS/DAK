from __future__ import annotations

import copy
import importlib.util
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VALIDATOR_PATH = ROOT / "tools" / "validate_privileged_utility_readiness.py"
SPEC = importlib.util.spec_from_file_location("privileged_utility_readiness", VALIDATOR_PATH)
assert SPEC is not None and SPEC.loader is not None
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class PrivilegedUtilityReadinessTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = json.loads(MODULE.CATALOG.read_text(encoding="utf-8"))
        cls.readiness = json.loads(MODULE.READINESS.read_text(encoding="utf-8"))

    def test_committed_gate_is_valid_and_fail_closed(self) -> None:
        self.assertEqual(MODULE.validate(self.catalog, self.readiness, ROOT), [])
        self.assertEqual(len(self.catalog["programs"]), 563)
        self.assertEqual(self.readiness["ready_program_ids"], [])
        self.assertEqual(
            sum(item["effect"] != "read" for item in self.catalog["programs"]),
            99,
        )

    def test_duplicate_catalogue_ids_are_rejected(self) -> None:
        catalog = copy.deepcopy(self.catalog)
        catalog["programs"][1]["id"] = catalog["programs"][0]["id"]
        errors = MODULE.validate(catalog, self.readiness, ROOT)
        self.assertTrue(any("duplicate program ID" in error for error in errors))

    def test_unmapped_provider_is_rejected(self) -> None:
        catalog = copy.deepcopy(self.catalog)
        effectful = next(item for item in catalog["programs"] if item["effect"] != "read")
        effectful["provider"] = "native.unowned"
        errors = MODULE.validate(catalog, self.readiness, ROOT)
        self.assertTrue(any("effectful catalogue providers without a backend owner" in error for error in errors))

    def test_ready_operation_without_evidence_is_rejected(self) -> None:
        readiness = copy.deepcopy(self.readiness)
        readiness["ready_program_ids"] = ["DKSYS-0028"]
        errors = MODULE.validate(self.catalog, readiness, ROOT)
        self.assertTrue(any("no native evidence record" in error for error in errors))

    def test_blocked_backend_cannot_advertise_binary(self) -> None:
        readiness = copy.deepcopy(self.readiness)
        readiness["backend_families"][0]["binary_target"] = "duck-proc-kill"
        errors = MODULE.validate(self.catalog, readiness, ROOT)
        self.assertTrue(any("cannot advertise an entrypoint or binary target while blocked" in error for error in errors))

    def test_native_evidence_must_point_to_real_files(self) -> None:
        readiness = copy.deepcopy(self.readiness)
        readiness["ready_program_ids"] = ["DKSYS-0028"]
        readiness["native_evidence"] = [{
            "program_id": "DKSYS-0028",
            "status": "release-verified",
            "source_files": ["../outside.c"],
            "test_files": ["tests/not-a-real-test.c"],
            "build_file": "CMakeLists.txt",
            "binary_target": "duck-proc-kill",
            "workflow_file": ".github/workflows/not-a-real-workflow.yml"
        }]
        errors = MODULE.validate(self.catalog, readiness, ROOT)
        self.assertTrue(any("missing or unsafe repository file" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
