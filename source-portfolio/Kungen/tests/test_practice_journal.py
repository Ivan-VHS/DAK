from __future__ import annotations

import json
from pathlib import Path
import tempfile
import unittest

from tools.practice_journal import MAX_STORE_BYTES, append_session, load_sessions, summarize_sessions


class PracticeJournalTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.store = Path(self.temp.name) / "practice.jsonl"

    def tearDown(self):
        self.temp.cleanup()

    def test_sessions_append_and_round_trip_without_rewriting_history(self):
        first = append_session(
            self.store, duration_minutes=25, focus="kihon",
            notes="stance and straight punches", session_date="2026-12-18",
        )
        second = append_session(
            self.store, duration_minutes=40, focus="kata", mode="supervised",
            notes="coach reviewed timing", session_date="2026-12-19",
        )
        loaded = load_sessions(self.store)
        self.assertEqual([item["id"] for item in loaded], [first["id"], second["id"]])
        self.assertEqual(len(self.store.read_text(encoding="utf-8").splitlines()), 2)
        self.assertEqual(oct(self.store.stat().st_mode & 0o777), "0o600")

    def test_summary_counts_minutes_by_focus(self):
        sessions = [
            append_session(self.store, duration_minutes=20, focus="kihon"),
            append_session(self.store, duration_minutes=30, focus="kata"),
            append_session(self.store, duration_minutes=10, focus="kihon"),
        ]
        report = summarize_sessions(sessions)
        self.assertEqual(report["session_count"], 3)
        self.assertEqual(report["total_minutes"], 60)
        self.assertEqual(report["minutes_by_focus"], {"kata": 30, "kihon": 30})
        self.assertIn("not a rank", report["interpretation"])

    def test_invalid_duration_focus_and_date_are_rejected(self):
        with self.assertRaises(ValueError):
            append_session(self.store, duration_minutes=0, focus="kata")
        with self.assertRaises(ValueError):
            append_session(self.store, duration_minutes=10, focus="invented")
        with self.assertRaises(ValueError):
            append_session(self.store, duration_minutes=10, focus="kata", session_date="not-a-date")

    def test_history_rejects_missing_date_and_timezone_free_timestamp(self):
        valid = append_session(
            self.store, duration_minutes=20, focus="kihon",
            session_date="2026-12-20",
        )
        records = [valid.copy(), valid.copy()]
        records[0]["date"] = ""
        records[1]["recorded_at"] = "2026-12-20T10:30:00"
        for record in records:
            self.store.write_text(json.dumps(record) + "\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                load_sessions(self.store)

    def test_history_rejects_duplicate_identifiers_and_unknown_fields(self):
        valid = append_session(self.store, duration_minutes=15, focus="kata")
        duplicate = [valid, valid.copy()]
        self.store.write_text(
            "\n".join(json.dumps(item) for item in duplicate) + "\n",
            encoding="utf-8",
        )
        with self.assertRaisesRegex(ValueError, "duplicate record id"):
            load_sessions(self.store)

        extra_field = valid.copy()
        extra_field["rating"] = 10
        self.store.write_text(json.dumps(extra_field) + "\n", encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "fields do not match"):
            load_sessions(self.store)

    def test_symlink_store_is_rejected(self):
        target = Path(self.temp.name) / "real.jsonl"
        target.write_text("", encoding="utf-8")
        link = Path(self.temp.name) / "link.jsonl"
        try:
            link.symlink_to(target)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are unavailable on this platform")
        with self.assertRaisesRegex(ValueError, "symbolic link"):
            append_session(link, duration_minutes=10, focus="kata")

    def test_symlink_store_is_rejected_for_reads(self):
        target = Path(self.temp.name) / "real-read.jsonl"
        target.write_text("", encoding="utf-8")
        link = Path(self.temp.name) / "read-link.jsonl"
        try:
            link.symlink_to(target)
        except (OSError, NotImplementedError):
            self.skipTest("symlinks are unavailable on this platform")
        with self.assertRaisesRegex(ValueError, "symbolic link"):
            load_sessions(link)

    def test_oversized_store_is_rejected_before_json_parsing(self):
        with self.store.open("wb") as stream:
            stream.truncate(MAX_STORE_BYTES + 1)
        with self.assertRaisesRegex(ValueError, "16 MiB"):
            load_sessions(self.store)

    def test_invalid_utf8_is_reported_as_a_store_error(self):
        self.store.write_bytes(b"\\xff\\xfe\\xfa")
        with self.assertRaisesRegex(ValueError, "valid UTF-8"):
            load_sessions(self.store)

    def test_corrupt_history_fails_closed(self):
        self.store.write_text('{"broken":\n', encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "invalid JSON"):
            load_sessions(self.store)


if __name__ == "__main__":
    unittest.main()
