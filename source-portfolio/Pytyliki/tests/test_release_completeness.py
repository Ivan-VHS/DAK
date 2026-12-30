from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from tools.release_completeness import AuditOptions, ReleaseAuditor


class ReleaseAuditorTests(unittest.TestCase):
    def create_project(self, root: Path) -> None:
        (root / "README.md").write_text(
            "# Pytyliki\n\nNative project build and verification guide.\n" * 8,
            encoding="utf-8",
        )
        (root / "LICENSE").write_text("Test license.\n", encoding="utf-8")
        (root / "CMakeLists.txt").write_text(
            "cmake_minimum_required(VERSION 3.21)\nproject(Audit LANGUAGES C)\n",
            encoding="utf-8",
        )
        (root / "pyproject.toml").write_text(
            "[project]\nname = 'audit-fixture'\nversion = '1.0.0'\n",
            encoding="utf-8",
        )
        workflow = root / ".github" / "workflows"
        workflow.mkdir(parents=True)
        (workflow / "ci.yml").write_text(
            "name: CI\non: [push, pull_request]\njobs:\n  test:\n    runs-on: ubuntu-latest\n",
            encoding="utf-8",
        )
        tests = root / "tests"
        tests.mkdir()
        (tests / "test_contract.py").write_text("def test_contract():\n    assert True\n",
                                                encoding="utf-8")
        source = root / "src"
        source.mkdir()
        (source / "core.c").write_text("int main(void) { return 0; }\n", encoding="utf-8")
        (root / "SECURITY.md").write_text("Report vulnerabilities privately.\n", encoding="utf-8")

    def test_clean_fixture_has_no_errors(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertEqual(report["summary"]["errors"], 0)
            self.assertGreater(report["inventory"]["source_files"], 0)
            self.assertEqual(report["summary"]["exit_code"], 0)

    def test_json_syntax_is_checked_recursively(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / "settings.json").write_text('{"valid": }', encoding="utf-8")
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0200"
                                for item in report["findings"]))

    def test_cmake_parentheses_are_balanced(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / "CMakeLists.txt").write_text("add_library(core src/core.c\n",
                                                 encoding="utf-8")
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0220"
                                for item in report["findings"]))

    def test_moving_github_action_reference_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            workflow = root / ".github" / "workflows" / "ci.yml"
            workflow.write_text(
                "name: CI\non: push\njobs:\n  test:\n    steps:\n      - uses: actions/checkout@main\n",
                encoding="utf-8",
            )
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0304"
                                for item in report["findings"]))

    def test_missing_workflow_is_release_blocking(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / ".github" / "workflows" / "ci.yml").unlink()
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0301"
                                for item in report["findings"]))
            self.assertEqual(report["summary"]["exit_code"], 1)

    def test_strict_mode_promotes_warnings_to_failures(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            normal = ReleaseAuditor(AuditOptions(root, strict=False)).run()
            strict = ReleaseAuditor(AuditOptions(root, strict=True)).run()
            self.assertEqual(normal["summary"]["exit_code"], 0)
            self.assertEqual(strict["summary"]["exit_code"], 1)

    def test_invalid_utf8_is_not_silently_ignored(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / "src" / "invalid.py").write_bytes(b"\xff\xfe")
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0011"
                                for item in report["findings"]))

    def test_large_text_file_is_skipped_with_a_finding(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / "src" / "large.py").write_text("x" * 200, encoding="utf-8")
            report = ReleaseAuditor(AuditOptions(root, max_text_bytes=100)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0010"
                                for item in report["findings"]))

    def test_inventory_limit_is_fail_closed(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            report = ReleaseAuditor(AuditOptions(root, max_files=2)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0004"
                                for item in report["findings"]))

    def test_source_hygiene_detects_unbounded_c_copy(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            (root / "src" / "unsafe.c").write_text(
                "void copy(char *dst, const char *src) { strcpy(dst, src); }\n",
                encoding="utf-8",
            )
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertTrue(any(item["code"] == "PYT-REL-0403"
                                for item in report["findings"]))

    def test_nonexistent_root_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "missing"
            report = ReleaseAuditor(AuditOptions(root)).run()
            self.assertEqual(report["summary"]["errors"], 1)
            self.assertEqual(report["findings"][0]["code"], "PYT-REL-0001")

    def test_json_report_is_machine_readable(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            self.create_project(root)
            report = ReleaseAuditor(AuditOptions(root)).run()
            encoded = json.dumps(report, sort_keys=True)
            decoded = json.loads(encoded)
            self.assertEqual(decoded["schema"], "pytyliki.release-readiness.v1")


if __name__ == "__main__":
    unittest.main()
