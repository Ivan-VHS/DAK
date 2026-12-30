from __future__ import annotations

import json
import unittest

from tools.federation import build_device_snapshot
from tools.snapshot_delta import build_snapshot_delta


class SnapshotDeltaTests(unittest.TestCase):
    def _snapshot(self, captured: str, problem: bool = False):
        devices = [{
            "instance_id": r"PCI\\VEN_1234&DEV_5678\\SERIAL-A",
            "friendly_name": "Local demo device",
            "class": "System",
            "status": "Error" if problem else "OK",
            "problem": 1 if problem else None,
        }]
        return build_device_snapshot(
            devices,
            captured_utc=captured,
            identity_key=b"snapshot-delta-test-key-32-bytes!!",
        )

    def test_changed_metrics_are_reported_without_a_health_verdict(self) -> None:
        before = self._snapshot("2026-11-21T00:00:00Z")
        after = self._snapshot("2026-11-21T00:00:10Z", problem=True)

        report = build_snapshot_delta(before, after)

        self.assertEqual(report["schema"], "oplage.snapshot-delta.v1")
        self.assertEqual(report["mode"], "read_only")
        self.assertLess(report["metrics"]["device_ok_ratio"]["delta"], 0.0)
        self.assertIn("device_ok_ratio", report["changed_metrics"])
        self.assertIn("do not establish", report["semantics"])

    def test_report_does_not_export_device_identifiers(self) -> None:
        before = self._snapshot("2026-11-21T00:00:00Z")
        after = self._snapshot("2026-11-21T00:00:10Z")
        rendered = json.dumps(build_snapshot_delta(before, after))

        self.assertNotIn("SERIAL-A", rendered)
        self.assertNotIn("VEN_1234", rendered)
        self.assertNotIn("friendly_name", rendered)

    def test_capture_order_and_integrity_are_required(self) -> None:
        before = self._snapshot("2026-11-21T00:00:10Z")
        earlier = self._snapshot("2026-11-21T00:00:00Z")
        with self.assertRaisesRegex(ValueError, "captured later"):
            build_snapshot_delta(before, earlier)

        tampered = self._snapshot("2026-11-21T00:00:20Z")
        tampered["metrics"]["device_ok_ratio"] = 0.25
        with self.assertRaisesRegex(ValueError, "fingerprint"):
            build_snapshot_delta(before, tampered)

    def test_metric_dimensions_must_match(self) -> None:
        before = self._snapshot("2026-11-21T00:00:00Z")
        after = self._snapshot("2026-11-21T00:00:10Z")
        after["metrics"]["unexpected"] = 0.5
        # Rebuild the digest to represent a structurally valid but incompatible
        # snapshot dimension set; _validated_metrics checks the canonical digest.
        import hashlib
        canonical = {key: value for key, value in after.items() if key != "snapshot_sha256"}
        after["snapshot_sha256"] = hashlib.sha256(
            json.dumps(canonical, ensure_ascii=False, sort_keys=True,
                       separators=(",", ":"), allow_nan=False).encode("utf-8")
        ).hexdigest()
        with self.assertRaisesRegex(ValueError, "metric dimensions must match"):
            build_snapshot_delta(before, after)


if __name__ == "__main__":
    unittest.main()
