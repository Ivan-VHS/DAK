from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from validate_duck_subsystem_matrix import validate_payload  # noqa: E402
from generate_duck_subsystem_catalog import generate, load_and_validate  # noqa: E402


class DuckSubsystemMatrixTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog_path = ROOT / "catalogs/duck-subsystem-matrix.v1.json"
        cls.catalog = json.loads(cls.catalog_path.read_text(encoding="utf-8"))

    def test_canonical_matrix_and_existing_evidence_files(self) -> None:
        self.assertEqual(validate_payload(self.catalog, root=ROOT), [])
        self.assertEqual(len(self.catalog["subsystems"]), 44)
        self.assertEqual(len(self.catalog["verified_primitives"]), 10)

    def test_language_ownership_rows_are_unique(self) -> None:
        ids = [item["id"] for item in self.catalog["subsystems"]]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(self.catalog["subsystems"][0]["primary_languages"], ["Assembly"])
        self.assertEqual(self.catalog["subsystems"][0]["additional_languages"], ["C"])

    def test_unknown_dependency_is_rejected(self) -> None:
        data = json.loads(json.dumps(self.catalog))
        data["subsystems"][0]["depends_on"] = ["missing_subsystem"]
        errors = validate_payload(data)
        self.assertTrue(any("unknown dependency" in item for item in errors))

    def test_dependency_cycle_is_rejected(self) -> None:
        data = json.loads(json.dumps(self.catalog))
        data["subsystems"][0]["depends_on"] = ["cpu_context_switch"]
        errors = validate_payload(data)
        self.assertTrue(any("cycle" in item for item in errors))

    def test_no_subsystem_is_integrated_without_qemu_evidence(self) -> None:
        data = json.loads(json.dumps(self.catalog))
        data["subsystems"][0]["maturity"] = "integrated"
        data["subsystems"][0]["evidence"] = "host_tests"
        errors = validate_payload(data)
        self.assertTrue(any("integrated maturity requires QEMU evidence" in item for item in errors))

    def test_host_tests_are_not_hardware_evidence(self) -> None:
        policy = self.catalog["advertisement_policy"]
        self.assertIs(policy["host_tests_are_not_hardware_evidence"], True)
        data = json.loads(json.dumps(self.catalog))
        data["advertisement_policy"]["minimum_hardware_evidence"] = "host_tests"
        errors = validate_payload(data)
        self.assertTrue(any("hardware advertisement must require hardware evidence" in item for item in errors))

    def test_generator_is_deterministic_and_emits_every_subsystem(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            input_path = Path(directory) / "catalog.json"
            input_path.write_text(json.dumps(self.catalog), encoding="utf-8")
            data = load_and_validate(input_path)
            first = generate(data)
            second = generate(data)
            self.assertEqual(first, second)
            self.assertEqual(first.count('    { "'), 44)
            self.assertIn("duck_subsystem_catalog_registry", first)
            self.assertIn("UINT64_C(0x", first)

    def test_generator_rejects_dependency_cycle(self) -> None:
        data = json.loads(json.dumps(self.catalog))
        data["subsystems"][0]["depends_on"] = ["cpu_context_switch"]
        with tempfile.TemporaryDirectory() as directory:
            input_path = Path(directory) / "catalog.json"
            input_path.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaises(ValueError):
                load_and_validate(input_path)


if __name__ == "__main__":
    unittest.main()
