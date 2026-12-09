from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from dak.beelzebub import BeelzebubError, BeelzebubWorkbench
from dak.cli import main


def clean_report() -> dict[str, object]:
    return {
        "schema": "beelzebub.scan-report.v1",
        "target": "/tmp/scan-root",
        "files_scanned": 3,
        "bytes_scanned": 4096,
        "skipped": 0,
        "failures": 0,
        "cancelled": False,
        "duration_ms": 12,
        "findings": [],
    }


class BeelzebubReportTests(unittest.TestCase):
    def test_accepts_actual_flat_java_report(self) -> None:
        report = clean_report()
        self.assertIs(BeelzebubWorkbench._validate_report(report), report)

    def test_accepts_optional_nested_metrics_for_compatible_emitter(self) -> None:
        report = clean_report()
        metrics = {key: report.pop(key) for key in (
            "files_scanned", "bytes_scanned", "skipped", "failures", "cancelled", "duration_ms"
        )}
        report["scan"] = metrics
        self.assertIs(BeelzebubWorkbench._validate_report(report), report)

    def test_rejects_partial_or_cancelled_scan(self) -> None:
        for field, value in (("skipped", 1), ("failures", 1), ("cancelled", True)):
            with self.subTest(field=field):
                report = clean_report()
                report[field] = value
                with self.assertRaises(BeelzebubError):
                    BeelzebubWorkbench._validate_report(report)

    def test_rejects_invalid_rule_id_and_digest(self) -> None:
        finding = {
            "path": "sample.exe",
            "sha256": "a" * 64,
            "rule_id": "BAV-E-999",
            "name": "Test indicator",
            "severity": "HIGH",
            "reason": "test",
            "size": 10,
        }
        report = clean_report()
        report["findings"] = [finding]
        self.assertIs(BeelzebubWorkbench._validate_report(report), report)

        invalid = dict(report)
        invalid["findings"] = [dict(finding, rule_id="BAD")]
        with self.assertRaises(BeelzebubError):
            BeelzebubWorkbench._validate_report(invalid)

        invalid = dict(report)
        invalid["findings"] = [dict(finding, sha256="x" * 64)]
        with self.assertRaises(BeelzebubError):
            BeelzebubWorkbench._validate_report(invalid)

    def test_rejects_missing_metrics_and_unknown_schema(self) -> None:
        report = clean_report()
        del report["files_scanned"]
        with self.assertRaises(BeelzebubError):
            BeelzebubWorkbench._validate_report(report)
        report = clean_report()
        report["schema"] = "beelzebub.scan-report.v2"
        with self.assertRaises(BeelzebubError):
            BeelzebubWorkbench._validate_report(report)

    def test_report_is_written_atomically_and_readably(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            destination = Path(temporary) / "report.json"
            report = clean_report()
            BeelzebubWorkbench._write_report(destination, report)
            self.assertEqual(json.loads(destination.read_text(encoding="utf-8")), report)
            self.assertEqual(
                {path.name for path in Path(temporary).iterdir()},
                {"report.json"},
            )

    def test_target_must_be_a_non_symlink_directory(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            link = root / "alias"
            try:
                link.symlink_to(root, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("directory symlinks are unavailable")
            with self.assertRaises(BeelzebubError):
                BeelzebubWorkbench._validate_target(link)


class BeelzebubCliTests(unittest.TestCase):
    def test_status_uses_checked_in_source_and_does_not_build(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_dir = root / "src/main/java/ai/duckos/beelzebub"
            source_dir.mkdir(parents=True)
            (source_dir / "Main.java").write_text(
                "package ai.duckos.beelzebub; public final class Main {}",
                encoding="utf-8",
            )
            cache = root / "cache"
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                result = main([
                    "beelzebub", "--app-dir", str(root), "--cache-dir", str(cache), "status"
                ])
            self.assertEqual(result, 0)
            report = json.loads(output.getvalue())
            self.assertEqual(report["schema"], "dak.beelzebub.status.v1")
            self.assertEqual(report["source_files"], 1)
            self.assertFalse(cache.exists())
            self.assertFalse(report["capabilities"]["kernel_enforcement"])

    def test_build_rejects_bool_timeout_through_api(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source_dir = root / "src/main/java/ai/duckos/beelzebub"
            source_dir.mkdir(parents=True)
            (source_dir / "Main.java").write_text("final class Main {}", encoding="utf-8")
            workbench = BeelzebubWorkbench(root, cache_dir=root / "cache")
            with self.assertRaises(BeelzebubError):
                workbench.build(timeout=True)


if __name__ == "__main__":
    unittest.main()
