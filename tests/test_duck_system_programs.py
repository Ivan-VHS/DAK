from __future__ import annotations

import copy
import json
import sys
import unittest

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from validate_duck_system_programs import CATALOG, validate_catalog, run_self_tests


class DuckSystemProgramCatalogueTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalogue = json.loads(CATALOG.read_text(encoding="utf-8"))

    def test_canonical_catalogue_has_563_unique_entries(self) -> None:
        self.assertEqual(validate_catalog(self.catalogue), [])
        self.assertEqual(len(self.catalogue["programs"]), 563)
        self.assertEqual(len(self.catalogue["domains"]), 23)

    def test_negative_cases(self) -> None:
        run_self_tests(self.catalogue)

    def test_three_pytyliki_provider_ids_are_canonical(self) -> None:
        programs = {item["id"]: item for item in self.catalogue["programs"]}
        self.assertEqual(programs["DKSYS-0063"]["name"], "scheduler-cpu-topology-inspect")
        self.assertEqual(programs["DKSYS-0065"]["name"], "scheduler-cpu-topology-profile")
        self.assertEqual(programs["DKSYS-0389"]["name"], "diagnostics-benchmark-result-inspect")

    def test_catalogue_does_not_claim_executables(self) -> None:
        self.assertTrue(all(item["maturity"] == "policy-catalogued" for item in self.catalogue["programs"]))
        self.assertTrue(all(item["execution"] == "native-adapter-required" for item in self.catalogue["programs"]))

    def test_duplicate_program_name_is_rejected(self) -> None:
        broken = copy.deepcopy(self.catalogue)
        broken["programs"][1]["name"] = broken["programs"][0]["name"]
        self.assertTrue(validate_catalog(broken))


if __name__ == "__main__":
    unittest.main()
