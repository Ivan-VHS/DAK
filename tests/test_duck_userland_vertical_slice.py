from __future__ import annotations

import copy
import unittest
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from validate_duck_userland_vertical_slice import (
    read_json,
    validate_data,
    validate_repository,
)


class DuckUserlandVerticalSliceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.data = read_json(ROOT / ".architecture" / "duck-userland-vertical-slice.v1.json")
        cls.schema = read_json(ROOT / ".architecture" / "duck-userland-vertical-slice.v1.schema.json")

    def test_current_vertical_slice_record_and_paths_are_valid(self) -> None:
        self.assertEqual(validate_repository(ROOT), [])

    def test_ordered_dependencies_cannot_be_reversed(self) -> None:
        data = copy.deepcopy(self.data)
        data["stages"][3]["depends_on"] = ["system-app-launch"]
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("must appear before" in item for item in errors))

    def test_missing_source_evidence_is_rejected(self) -> None:
        data = copy.deepcopy(self.data)
        data["stages"][0]["current_evidence"][0]["path"] = "no/such/kernel-entry.c"
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("evidence path does not exist" in item for item in errors))

    def test_ring3_cannot_be_promoted_without_matching_stage_status(self) -> None:
        data = copy.deepcopy(self.data)
        data["global_state"]["ring3_entry_verified"] = True
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("ring3_entry_verified is true" in item for item in errors))

    def test_host_mora_cannot_be_misreported_as_duck_native_session(self) -> None:
        data = copy.deepcopy(self.data)
        data["stages"][4]["status"] = "duck_native_session"
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("claims a verified native state" in item for item in errors))

    def test_complete_flag_requires_every_vertical_gate(self) -> None:
        data = copy.deepcopy(self.data)
        data["global_state"]["vertical_slice_complete"] = True
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("requires every native vertical-slice evidence flag" in item for item in errors))

    def test_path_traversal_is_rejected(self) -> None:
        data = copy.deepcopy(self.data)
        data["stages"][0]["current_evidence"][0]["path"] = "../outside.c"
        errors = validate_data(data, self.schema, ROOT)
        self.assertTrue(any("unsafe evidence path" in item for item in errors))


if __name__ == "__main__":
    unittest.main()
