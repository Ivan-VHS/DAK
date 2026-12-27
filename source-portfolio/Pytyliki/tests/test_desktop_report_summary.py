from __future__ import annotations

import sys
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "desktop"))

from pytyliki_desktop import format_report_summary  # noqa: E402


class DesktopReportSummaryTests(unittest.TestCase):
    def test_profile_and_suite_facts_are_summarized_without_rewriting_input(self) -> None:
        report = {
            "schema": "pytyliki.report.v1",
            "ok": True,
            "profile": {"architecture": "x86_64", "logical_cpus": 16},
            "suite": {"measured_runs": 3, "integrity_ok": True},
        }
        summary = format_report_summary(report)
        self.assertIn("pytyliki.report.v1", summary)
        self.assertIn("Architecture: x86_64", summary)
        self.assertIn("Measured runs: 3", summary)
        self.assertIn("Integrity checks: yes", summary)
        self.assertEqual(report["suite"]["measured_runs"], 3)

    def test_unknown_or_missing_sections_do_not_create_fake_metrics(self) -> None:
        summary = format_report_summary({"schema": "pytyliki.report.v1"})
        self.assertIn("No profile or suite section was present", summary)
        self.assertNotIn("CPU score:", summary)

    def test_non_json_report_is_explicitly_marked(self) -> None:
        summary = format_report_summary("not json")
        self.assertIn("not a structured", summary)
        self.assertIn("Raw report tab", summary)


if __name__ == "__main__":
    unittest.main()
