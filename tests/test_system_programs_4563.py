from __future__ import annotations
import json
import re
import unittest
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

class DuckSystemPrograms4563Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.catalog = json.loads((ROOT / "catalogs/duck-system-programs-4563.v1.json").read_text(encoding="utf-8"))
        cls.schema = json.loads((ROOT / "schemas/duck-system-programs-4563.v1.schema.json").read_text(encoding="utf-8"))
        cls.source = (ROOT / "system/programs/reaper/system_programs_4563.rpr").read_text(encoding="utf-8")

    def test_exact_size_and_sequential_ids(self):
        programs = self.catalog["programs"]
        self.assertEqual(self.catalog["schema_id"], "duck.system-programs.4563.v1")
        self.assertEqual(self.catalog["system"], "Duck")
        self.assertEqual(self.catalog["source_language"], "Reaper")
        self.assertEqual(self.catalog["count"], 4563)
        self.assertEqual(len(programs), 4563)
        self.assertEqual([p["id"] for p in programs], [f"DKSYS-{i:04d}" for i in range(1, 4564)])

    def test_unique_names_and_complete_records(self):
        programs = self.catalog["programs"]
        ids = [p["id"] for p in programs]
        names = [p["name"] for p in programs]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertEqual(len(names), len(set(names)))
        required = {"id", "name", "domain", "object", "action", "capability", "effect", "provider", "maturity", "execution", "summary"}
        for program in programs:
            with self.subTest(program=program["id"]):
                self.assertEqual(set(program), required)
                self.assertIn(program["effect"], {"read", "write", "privileged"})
                self.assertEqual(program["maturity"], "policy-catalogued")
                self.assertEqual(program["execution"], "native-adapter-required")
                self.assertGreaterEqual(len(program["summary"]), 30)

    def test_domain_counts_sum_to_catalogue_size(self):
        counts = Counter(p["domain"] for p in self.catalog["programs"])
        domain_ids = [d["id"] for d in self.catalog["domains"]]
        self.assertEqual(len(domain_ids), 23)
        self.assertEqual(len(domain_ids), len(set(domain_ids)))
        self.assertEqual(sum(counts.values()), 4563)
        for domain in self.catalog["domains"]:
            self.assertEqual(domain["count"], counts[domain["id"]])

    def test_schema_is_versioned_for_exactly_4563(self):
        props = self.schema["properties"]
        self.assertEqual(props["schema_id"]["const"], "duck.system-programs.4563.v1")
        self.assertEqual(props["count"]["const"], 4563)
        self.assertEqual(props["programs"]["minItems"], 4563)
        self.assertEqual(props["programs"]["maxItems"], 4563)
        self.assertEqual(props["domains"]["minItems"], 23)
        self.assertEqual(props["domains"]["maxItems"], 23)

    def test_reaper_exports_one_function_per_catalogue_record(self):
        exports = re.findall(r"^export craft (duck_sys_[0-9]{4}_[a-z0-9_]+)\(", self.source, re.MULTILINE)
        self.assertEqual(len(exports), 4563)
        self.assertEqual(len(exports), len(set(exports)))
        rows = re.findall(r'^\s*\["DKSYS-[0-9]{4}",', self.source, re.MULTILINE)
        self.assertEqual(len(rows), 4563)
        self.assertIn("duck_sys_0001_boot_handoff_inspect", exports)
        self.assertIn("duck_sys_0564_boot_telemetry_stream_compare", exports)
        self.assertIn("duck_sys_4563_compatibility_runtime_observation_forecast", exports)

if __name__ == "__main__":
    unittest.main()
