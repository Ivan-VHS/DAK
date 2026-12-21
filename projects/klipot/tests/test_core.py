from __future__ import annotations

import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from klipot import core


class AggregationTests(unittest.TestCase):
    def test_blocked_has_highest_precedence(self):
        result = core.aggregate_reports([
            {"component": "scanner-a", "provider": "A", "verdict": "review", "risk_score": 80, "findings": []},
            {"component": "scanner-b", "provider": "B", "verdict": "blocked", "risk_score": 40, "findings": []},
        ])
        self.assertEqual(result["verdict"], "blocked")

    def test_unknown_is_not_clear(self):
        result = core.aggregate_reports([
            {"component": "scanner-a", "provider": "A", "verdict": "clear", "risk_score": 10, "findings": []},
            {"component": "scanner-b", "provider": "B", "verdict": "unknown", "risk_score": 20, "findings": []},
        ])
        self.assertEqual(result["verdict"], "unknown")

    def test_risk_score_uses_maximum_not_sum(self):
        result = core.aggregate_reports([
            {"component": "scanner-a", "provider": "A", "verdict": "review", "risk_score": 65, "findings": []},
            {"component": "scanner-b", "provider": "B", "verdict": "review", "risk_score": 70, "findings": []},
        ])
        self.assertEqual(result["risk_score"], 70)

    def test_findings_keep_source_identity(self):
        result = core.aggregate_reports([
            {"component": "BAV", "provider": "bav.security.report.v1", "verdict": "review",
             "risk_score": 25, "findings": [{"rule_id": "BAV-001", "message": "Review"}]},
        ])
        self.assertEqual(result["findings"][0]["source_component"], "BAV")
        self.assertEqual(result["findings"][0]["source_provider"], "bav.security.report.v1")

    def test_empty_evidence_is_unknown(self):
        self.assertEqual(core.aggregate_reports([])["verdict"], "unknown")


class ImportTests(unittest.TestCase):
    def test_imports_known_bav_schema(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "report.json"
            path.write_text(json.dumps({
                "schema": "bav.security.report.v1",
                "verdict": "review",
                "risk_score": 55,
                "findings": [{"rule_id": "BAV-J-001", "severity": "critical", "message": "Secret pattern"}],
            }), encoding="utf-8")
            report = core.load_external_report(path)
        self.assertEqual(report["status"], "imported")
        self.assertEqual(report["verdict"], "review")
        self.assertEqual(report["findings"][0]["rule_id"], "BAV-J-001")

    def test_imports_canonical_oplage_device_snapshot(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "oplage-report.json"
            path.write_text(json.dumps({
                "schema": "oplage.device-snapshot.v1",
                "verdict": "clear",
                "findings": [],
            }), encoding="utf-8")
            report = core.load_external_report(path)
        self.assertEqual(report["status"], "imported")
        self.assertEqual(report["verdict"], "clear")

    def test_unknown_schema_does_not_become_clear(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "report.json"
            path.write_text(json.dumps({"schema": "made-up.v99", "verdict": "clear"}), encoding="utf-8")
            report = core.load_external_report(path)
        self.assertEqual(report["status"], "unknown_schema")
        self.assertEqual(report["verdict"], "unknown")

    def test_duplicate_json_keys_are_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "report.json"
            path.write_text('{"schema":"bav.security.report.v1","verdict":"clear","verdict":"blocked"}',
                            encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate JSON key"):
                core.load_external_report(path)

    def test_oversized_report_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "report.json"
            path.write_text(" " * (core.REPORT_LIMIT + 1), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "report size"):
                core.load_external_report(path)


class ProviderTests(unittest.TestCase):
    @mock.patch("klipot.core.platform.system", return_value="Linux")
    @mock.patch("klipot.core.shutil.which", return_value="/usr/bin/clamscan")
    @mock.patch("klipot.core._run")
    def test_clamav_clear_result(self, run_mock, _which, _system):
        run_mock.return_value = subprocess.CompletedProcess(["clamscan"], 0, "", "")
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "sample.txt"
            target.write_text("hello", encoding="utf-8")
            report = core.scan_path(target)
        self.assertEqual(report["provider"], "ClamAV")
        self.assertEqual(report["verdict"], "clear")
        self.assertEqual(report["status"], "completed")

    @mock.patch("klipot.core.platform.system", return_value="Linux")
    @mock.patch("klipot.core.shutil.which", return_value="/usr/bin/clamscan")
    @mock.patch("klipot.core._run")
    def test_clamav_finding_is_review_not_auto_quarantine(self, run_mock, _which, _system):
        run_mock.return_value = subprocess.CompletedProcess(
            ["clamscan"], 1, "/tmp/eicar.com: Eicar-Test-Signature FOUND\n", ""
        )
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "sample.txt"
            target.write_text("hello", encoding="utf-8")
            report = core.scan_path(target)
        self.assertEqual(report["verdict"], "review")
        self.assertEqual(len(report["findings"]), 1)
        self.assertIn("FOUND", report["findings"][0]["message"])

    @mock.patch("klipot.core.platform.system", return_value="Linux")
    @mock.patch("klipot.core.shutil.which", return_value=None)
    def test_missing_scanner_is_unknown(self, _which, _system):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "sample.txt"
            target.write_text("hello", encoding="utf-8")
            report = core.scan_path(target)
        self.assertEqual(report["status"], "unavailable")
        self.assertEqual(report["verdict"], "unknown")

    @mock.patch("klipot.core.platform.system", return_value="Linux")
    @mock.patch("klipot.core.shutil.which",
                side_effect=lambda name: "/usr/bin/ufw" if name == "ufw" else None)
    @mock.patch("klipot.core._run")
    def test_ufw_inactive_is_degraded(self, run_mock, _which, _system):
        run_mock.return_value = subprocess.CompletedProcess(["ufw"], 0, "Status: inactive\n", "")
        result = core.firewall_status()
        self.assertEqual(result["status"], "degraded")
        self.assertEqual(result["findings"][0]["rule_id"], "KLIPOT-FW-001")

    def test_scan_rejects_symlink_root(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            target = root / "real.txt"
            target.write_text("hello", encoding="utf-8")
            link = root / "link.txt"
            try:
                link.symlink_to(target)
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are unavailable on this host")
            with self.assertRaisesRegex(ValueError, "symbolic-link"):
                core.scan_path(link)

    def test_scan_rejects_bad_timeout(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "sample.txt"
            target.write_text("hello", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "timeout"):
                core.scan_path(target, timeout=1)


if __name__ == "__main__":
    unittest.main()
