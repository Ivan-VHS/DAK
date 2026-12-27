from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from tools.evidence_case import (
    EvidenceCaseError,
    append_evidence,
    load_case,
    new_case,
    save_case,
    verify_case,
)


class EvidenceCaseTests(unittest.TestCase):
    def test_append_and_verify_hash_chain(self) -> None:
        case = new_case("repair-2026-01", 100)
        case = append_evidence(case, "device.snapshot", "pnp.inventory",
                               {"device_count": 3, "unknown_fields": ["driver_date"]}, 101)
        case = append_evidence(case, "package.inspection", "udrv.inspector",
                               {"files_verified": 4, "signature_state": "unknown"}, 102)
        report = verify_case(case)
        self.assertTrue(report["valid"])
        self.assertEqual(report["entry_count"], 2)
        self.assertEqual(case["entries"][1]["sequence"], 2)
        self.assertEqual(case["entries"][1]["previous_entry_sha256"],
                         case["entries"][0]["entry_sha256"])

    def test_payload_or_chain_mutation_is_detected(self) -> None:
        case = append_evidence(new_case("case-a", 1), "inventory", "pnp", {"count": 1}, 2)
        mutated = json.loads(json.dumps(case))
        mutated["entries"][0]["payload"]["count"] = 2
        with self.assertRaisesRegex(EvidenceCaseError, "payload digest mismatch"):
            verify_case(mutated)

    def test_sequence_and_timestamp_must_be_monotonic(self) -> None:
        case = append_evidence(new_case("case-b", 10), "inventory", "pnp", {"count": 1}, 11)
        with self.assertRaisesRegex(EvidenceCaseError, "must not regress"):
            append_evidence(case, "inventory", "pnp", {"count": 2}, 10)
        broken = json.loads(json.dumps(case))
        broken["entries"][0]["sequence"] = 4
        with self.assertRaisesRegex(EvidenceCaseError, "non-contiguous sequence"):
            verify_case(broken)

    def test_duplicate_keys_and_unknown_fields_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "duplicate.json"
            path.write_text('{"schema":"x","schema":"y"}', encoding="utf-8")
            with self.assertRaisesRegex(EvidenceCaseError, "duplicate JSON key"):
                load_case(path)
        with self.assertRaisesRegex(EvidenceCaseError, "fields do not match"):
            verify_case({"schema": "oplague.evidence-case.v1", "version": 1,
                         "case_id": "a", "created_at_utc": 1, "entries": [], "extra": True})

    def test_bounds_and_tokens(self) -> None:
        with self.assertRaisesRegex(EvidenceCaseError, "ASCII token"):
            new_case("../outside")
        with self.assertRaisesRegex(EvidenceCaseError, "payload must be an object"):
            append_evidence(new_case("safe", 1), "kind", "source", [1, 2], 2)  # type: ignore[arg-type]
        with self.assertRaisesRegex(EvidenceCaseError, "finite"):
            append_evidence(new_case("safe", 1), "kind", "source", {"value": float("nan")}, 2)

    def test_save_is_no_overwrite_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "case.json"
            case = new_case("case-c", 1)
            save_case(path, case)
            self.assertEqual(verify_case(load_case(path))["entry_count"], 0)
            with self.assertRaisesRegex(EvidenceCaseError, "already exists"):
                save_case(path, case)
            updated = append_evidence(case, "inventory", "pnp", {"count": 0}, 2)
            save_case(path, updated, overwrite=True)
            self.assertEqual(verify_case(load_case(path))["entry_count"], 1)


if __name__ == "__main__":
    unittest.main()
