from __future__ import annotations

import unittest

from tools.pytyre_evidence import build_manifest, canonical_json


def base_manifest_args():
    return {
        "repository": "Ivan-VHS/OPlague",
        "revision": "0123456789abcdef0123456789abcdef01234567",
        "source_path": "reports/device-snapshot.json",
        "source_sha256": "a" * 64,
        "source_size": 2048,
        "observed_at_ns": 1700000000000000000,
    }


class PytyReEvidenceTests(unittest.TestCase):
    def test_manifest_is_deterministic_and_orders_records_and_metrics(self):
        records = [
            {
                "record_id": "device.gpu0",
                "kind": "device",
                "subject_id": "PCI\\VEN_1234&DEV_ABCD",
                "state": "observed",
                "metrics": [
                    {"id": "memory.bytes", "state": "known", "value": 4096, "unit": "bytes"},
                    {"id": "temperature", "state": "unknown", "value": None, "unit": "celsius"},
                ],
            },
            {
                "record_id": "driver.pkg1",
                "kind": "driver",
                "subject_id": "sha256:bbbb",
                "state": "finite_check",
                "metrics": [],
            },
        ]
        first = build_manifest(records, **base_manifest_args())
        second = build_manifest(list(reversed(records)), **base_manifest_args())
        self.assertEqual(first, second)
        self.assertEqual(first["records"][0]["record_id"], "device.gpu0")
        self.assertEqual(first["records"][0]["metrics"][0]["id"], "memory.bytes")
        self.assertEqual(first["records"][0]["metrics"][1]["state"], "unknown")
        self.assertFalse(first["universal_proof"])
        self.assertFalse(first["device_mutation"])
        self.assertEqual(canonical_json(first), canonical_json(second))

    def test_source_path_and_digest_are_strict(self):
        for path in ("../outside.json", "/absolute.json", "a\\b.json", "a//b.json"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                build_manifest([], **{**base_manifest_args(), "source_path": path})
        with self.assertRaises(ValueError):
            build_manifest([], **{**base_manifest_args(), "source_sha256": "x" * 64})

    def test_unknown_metric_cannot_smuggle_a_value(self):
        record = {
            "record_id": "device.gpu0",
            "kind": "device",
            "subject_id": "GPU0",
            "state": "observed",
            "metrics": [{"id": "temperature", "state": "unknown", "value": 27, "unit": "celsius"}],
        }
        with self.assertRaisesRegex(ValueError, "unknown metrics"):
            build_manifest([record], **base_manifest_args())

    def test_non_finite_and_boolean_metrics_are_rejected(self):
        for value in (float("nan"), float("inf"), True):
            record = {
                "record_id": "measurement.one",
                "kind": "measurement",
                "subject_id": "sensor-1",
                "state": "observed",
                "metrics": [{"id": "temperature", "state": "known", "value": value, "unit": "celsius"}],
            }
            with self.subTest(value=value), self.assertRaises((TypeError, ValueError)):
                build_manifest([record], **base_manifest_args())

    def test_manifest_limit_and_duplicate_ids_are_rejected(self):
        record = {
            "record_id": "device.one",
            "kind": "device",
            "subject_id": "device-1",
            "state": "observed",
            "metrics": [],
        }
        with self.assertRaisesRegex(ValueError, "duplicate"):
            build_manifest([record, record], **base_manifest_args())
        too_many = [
            {"record_id": f"device.{index}", "kind": "device", "subject_id": f"dev-{index}",
             "state": "observed", "metrics": []}
            for index in range(2)
        ]
        with self.assertRaises(ValueError):
            build_manifest(too_many, **{**base_manifest_args(), "source_size": 2**40})

    def test_digest_detects_mutation_after_build(self):
        manifest = build_manifest([], **base_manifest_args())
        manifest["records"].append({"record_id": "tampered"})
        with self.assertRaisesRegex(ValueError, "digest"):
            canonical_json(manifest)


if __name__ == "__main__":
    unittest.main()
