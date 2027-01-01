from __future__ import annotations

import unittest

from dak_secure_log import (
    format_process_environment,
    process_dump_suppression_record,
    redact_text,
)


class SecureLogTests(unittest.TestCase):
    def test_redacts_password_bearer_jwt_and_pem(self) -> None:
        source = (
            'password="top-secret" Authorization: Bearer abcdefghijklmnop '
            'jwt=eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxMjMifQ.signaturevalue '
            '-----BEGIN PRIVATE KEY-----\nprivate bytes\n-----END PRIVATE KEY-----'
        )
        result = redact_text(source)
        self.assertNotIn("top-secret", result)
        self.assertNotIn("abcdefghijklmnop", result)
        self.assertNotIn("eyJhbGci", result)
        self.assertNotIn("private bytes", result)
        self.assertIn("[REDACTED]", result)
        self.assertIn("[PRIVATE KEY REDACTED]", result)

    def test_redacts_common_provider_tokens(self) -> None:
        source = "ghp_12345678901234567890123456789012 AKIA1234567890ABCDEF xoxb-123456-abcdefghi"
        result = redact_text(source)
        self.assertNotIn("ghp_", result)
        self.assertNotIn("AKIA", result)
        self.assertNotIn("xoxb-", result)

    def test_process_dump_never_contains_payload(self) -> None:
        record = process_dump_suppression_record(42)
        self.assertEqual(record["event"], "process_dump_suppressed")
        self.assertEqual(record["pid"], 42)
        self.assertEqual(record["payload"], "[NOT EXPORTED]")

    def test_environment_report_never_exports_values(self) -> None:
        record = format_process_environment(0)
        self.assertNotEqual(record["status"], "ok")
        self.assertEqual(record["values_exported"], False)
        self.assertEqual(record["variables"], [])


if __name__ == "__main__":
    unittest.main()
