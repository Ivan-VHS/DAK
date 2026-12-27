"""Tests for the read-only Authenticode inspection helper."""

import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from tools import authenticode_inspector as inspector


class AuthenticodeInspectorTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.file = Path(self.temp.name) / "sample.sys"
        self.file.write_bytes(b"local test fixture")

    def test_rejects_non_driver_file_types(self):
        other = Path(self.temp.name) / "notes.txt"
        other.write_text("not a driver", encoding="utf-8")
        with self.assertRaises(inspector.AuthenticodeError):
            inspector.inspect_signatures([other])

    @patch.object(inspector.platform, "system", return_value="Linux")
    def test_non_windows_platform_is_explicitly_unsupported(self, *_):
        with self.assertRaises(NotImplementedError):
            inspector.inspect_signatures([self.file])

    @patch.object(inspector.platform, "system", return_value="Windows")
    @patch.object(inspector.subprocess, "run")
    def test_paths_are_sent_as_json_stdin_not_script_text(self, run, *_):
        expected = {
            "path": str(self.file.resolve()),
            "status": "Valid",
            "status_message": "Signature verified.",
            "sha256_before": "a" * 64,
            "sha256_after": "a" * 64,
            "file_stable": True,
            "signer_subject": "CN=Example Publisher",
            "signer_issuer": "CN=Example Root",
            "signer_thumbprint": "0123456789ABCDEF",
            "signer_not_before": None,
            "signer_not_after": None,
            "timestamp_subject": "CN=Timestamp",
        }
        run.return_value = subprocess.CompletedProcess(
            args=[], returncode=0, stdout=json.dumps([expected]), stderr=""
        )
        report = inspector.inspect_signatures([self.file])
        args, kwargs = run.call_args
        self.assertEqual(json.loads(kwargs["input"]), [str(self.file.resolve())])
        self.assertNotIn(str(self.file.resolve()), args[0][-1])
        self.assertIn("[Console]::InputEncoding", args[0][-1])
        self.assertIn("[Console]::OutputEncoding", args[0][-1])
        self.assertEqual(report["schema"], inspector.SCHEMA)
        self.assertEqual(report["results"][0]["status"], "Valid")
        self.assertEqual(report["results"][0]["size_bytes"], len(b"local test fixture"))
        self.assertEqual(
            report["results"][0]["sha256"],
            hashlib.sha256(b"local test fixture").hexdigest(),
        )
        self.assertTrue(report["read_only"])

    @patch.object(inspector.platform, "system", return_value="Windows")
    @patch.object(inspector.subprocess, "run")
    def test_changed_file_is_not_reported_as_a_valid_signature(self, run, *_):
        result = {
            "path": str(self.file.resolve()),
            "status": "ChangedDuringInspection",
            "status_message": "File content changed while its signature was being inspected.",
            "sha256_before": "a" * 64,
            "sha256_after": "b" * 64,
            "file_stable": False,
            "signer_subject": "CN=Example Publisher",
            "signer_issuer": "CN=Example Root",
            "signer_thumbprint": "0123456789ABCDEF",
            "signer_not_before": None,
            "signer_not_after": None,
            "timestamp_subject": None,
        }
        run.return_value = subprocess.CompletedProcess(
            args=[], returncode=0, stdout=json.dumps([result]), stderr=""
        )
        report = inspector.inspect_signatures([self.file])
        item = report["results"][0]
        self.assertEqual(item["status"], "ChangedDuringInspection")
        self.assertNotEqual(item["sha256_before"], item["sha256_after"])
        self.assertFalse(item["file_stable"])

    @patch.object(inspector.platform, "system", return_value="Windows")
    @patch.object(inspector.subprocess, "run")
    def test_timeout_is_reported_without_retry(self, run, *_):
        run.side_effect = subprocess.TimeoutExpired("powershell.exe", 45)
        with self.assertRaises(inspector.AuthenticodeError):
            inspector.inspect_signatures([self.file])
        run.assert_called_once()

    def test_file_count_limit_is_enforced(self):
        with self.assertRaises(inspector.AuthenticodeError):
            inspector.inspect_signatures([self.file] * (inspector.MAX_FILES + 1))


if __name__ == "__main__":
    unittest.main()
