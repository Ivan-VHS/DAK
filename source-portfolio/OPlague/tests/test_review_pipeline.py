from __future__ import annotations

import unittest

from tools.review_pipeline import build_device_review


class DeviceReviewPipelineTests(unittest.TestCase):
    def test_review_composes_graph_plan_and_coverage_without_side_effects(self):
        devices = [
            {"device_id": "net-1", "pnp_id": "PCI\\VEN_1234&DEV_ABCD"},
            {"device_id": "net-2", "pnp_id": "PCI\\VEN_9999&DEV_BEEF"},
        ]
        drivers = [
            {"driver_id": "driver-a", "hardware_ids": ["PCI\\VEN_1234&DEV_ABCD"]},
        ]
        report = build_device_review(devices, drivers, host_architecture="x64")
        self.assertEqual(report["schema"], "oplague.device-review.v1")
        self.assertTrue(report["read_only"])
        self.assertFalse(report["privileged_action_performed"])
        self.assertEqual(report["dry_run"]["mode"], "dry_run")
        self.assertEqual(report["candidate_coverage"]["devices_with_candidates"], 1)
        self.assertEqual(report["candidate_coverage"]["devices_without_candidates"], 1)
        self.assertIsNone(report["metric_review"])
        self.assertEqual(report["decision"], "manual_review_required")

    def test_review_can_include_one_bounded_metric_matrix(self):
        devices = [{"pnp_id": "USB\\VID_1234&PID_ABCD"}]
        drivers = [{"hardware_ids": ["USB\\VID_1234&PID_ABCD"]}]
        reference = [{"cpu": 0.5, "memory": 0.4}]
        candidate = [{"cpu": 0.6, "memory": 0.3}]
        report = build_device_review(
            devices, drivers,
            reference_profiles=reference,
            candidate_profiles=candidate,
        )
        self.assertEqual(report["metric_review"]["pair_count"], 1)
        self.assertEqual(report["metric_review"]["schema"], "oplage.device-metric-matrix.v1")

    def test_review_rejects_incomplete_optional_metric_pair(self):
        with self.assertRaisesRegex(ValueError, "supplied together"):
            build_device_review([], [], reference_profiles=[{"cpu": 0.5}])

    def test_review_respects_underlying_collection_bounds(self):
        with self.assertRaisesRegex(ValueError, "devices"):
            build_device_review([{}] * 20_001, [])


if __name__ == "__main__":
    unittest.main()
