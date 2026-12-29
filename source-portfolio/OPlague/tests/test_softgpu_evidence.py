from __future__ import annotations

import json
import unittest

from tools.softgpu_evidence import ReportError, inspect_report_bytes, validate_report


def valid_report() -> dict[str, object]:
    return {
        "schema": "pytyliki.softgpu-device-report.v1",
        "provider": "pytyliki-softgpu",
        "backend": "cpu-scalar",
        "device_name": "Pytyliki Software GPU",
        "api_version": 1,
        "max_width": 4096,
        "max_height": 4096,
        "memory_budget_bytes": 268435456,
        "feature_bits": 7,
        "hardware_accelerated": False,
        "controls_performed": False,
        "completed_commands": 4,
        "scalar_operations": 128,
        "bytes_touched": 512,
    }


class SoftwareGpuEvidenceTests(unittest.TestCase):
    def test_valid_report_becomes_untrusted_read_only_evidence(self) -> None:
        raw = json.dumps(valid_report(), separators=(",", ":")).encode("utf-8")
        evidence = inspect_report_bytes(raw)
        self.assertEqual(evidence["schema"], "oplage.software-gpu-evidence.v1")
        self.assertFalse(evidence["hardware_device"])
        self.assertFalse(evidence["hardware_accelerated"])
        self.assertFalse(evidence["controls_performed"])
        self.assertEqual(evidence["verification"], "schema_and_bounds_only")
        self.assertEqual(len(evidence["source_report_sha256"]), 64)

    def test_hardware_claim_is_rejected(self) -> None:
        report = valid_report()
        report["hardware_accelerated"] = True
        with self.assertRaises(ReportError):
            validate_report(report)

    def test_out_of_range_dimensions_are_rejected(self) -> None:
        report = valid_report()
        report["max_width"] = 16384
        with self.assertRaises(ReportError):
            validate_report(report)

    def test_extra_fields_are_rejected(self) -> None:
        report = valid_report()
        report["temperature_c"] = 55
        with self.assertRaises(ReportError):
            validate_report(report)

    def test_duplicate_keys_are_rejected(self) -> None:
        raw = (
            b'{"schema":"pytyliki.softgpu-device-report.v1",'
            b'"schema":"other"}'
        )
        with self.assertRaises(ReportError):
            inspect_report_bytes(raw)

    def test_oversized_input_is_rejected(self) -> None:
        with self.assertRaises(ReportError):
            inspect_report_bytes(b" " * (64 * 1024 + 1))


if __name__ == "__main__":
    unittest.main()
