import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import repository_audit


class RepositoryAuditTests(unittest.TestCase):
    def setUp(self):
        self.report = {"findings": []}

    def codes(self):
        return {item["code"] for item in self.report["findings"]}

    def test_detects_conflict_markers(self):
        repository_audit.inspect_blob(
            "src/example.cpp", b"int main() {\n<<<<<<< HEAD\n}\n", self.report
        )
        self.assertIn("CONFLICT_MARKER", self.codes())

    def test_detects_invalid_utf8(self):
        repository_audit.inspect_blob("src/bad.cpp", b"\xff\xfe", self.report)
        self.assertIn("INVALID_UTF8", self.codes())


    def test_preserved_archive_encoding_is_warning_not_blocking(self):
        repository_audit.inspect_blob(
            "Project-Source-Snapshots/old-notes.txt", b"\xff\xfe", self.report
        )
        invalid = [x for x in self.report["findings"] if x["code"] == "INVALID_UTF8"]
        self.assertEqual(len(invalid), 1)
        self.assertEqual(invalid[0]["severity"], "warning")

    def test_detects_bom_and_crlf_as_warnings(self):
        repository_audit.inspect_blob(
            "docs/example.md", b"\xef\xbb\xbf# Title\r\n", self.report
        )
        self.assertIn("UTF8_BOM", self.codes())
        self.assertIn("LINE_ENDINGS", self.codes())
        self.assertFalse(any(x["severity"] == "error" for x in self.report["findings"]))

    def test_detects_credential_shape_without_exposing_value(self):
        sample = b'const char* token = "ghp_' + b"A" * 36 + b'";\n'
        repository_audit.inspect_blob("src/config.cpp", sample, self.report)
        hits = [x for x in self.report["findings"] if x["code"] == "POTENTIAL_SECRET"]
        self.assertEqual(len(hits), 1)
        self.assertNotIn("ghp_", hits[0]["message"])

    def test_ignores_binary_assets_for_text_checks(self):
        repository_audit.inspect_blob("assets/art.png", b"\x89PNG\x00<<<<<<<", self.report)
        self.assertEqual(self.report["findings"], [])


    def test_staged_guard_blocks_build_outputs_and_compiled_artifacts(self):
        repository_audit.inspect_blob(
            "build-release/bin/potreby.exe", b"binary", self.report, staged=True
        )
        self.assertIn("BUILD_OUTPUT_STAGED", self.codes())
        self.assertIn("BINARY_ARTIFACT_STAGED", self.codes())

    def test_flags_tracked_os_debris(self):
        repository_audit.inspect_blob("assets/Thumbs.db", b"metadata", self.report)
        self.assertIn("OS_DEBRIS", self.codes())


if __name__ == "__main__":
    unittest.main()
