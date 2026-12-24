from __future__ import annotations

import gzip
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from pack_signatures import main, parse_line


class SignaturePackTests(unittest.TestCase):
    def test_parse_and_reject_invalid_records(self):
        digest = "A" * 64
        self.assertEqual(
            parse_line(f"{digest}|high|Test.Family", "unit"),
            ("a" * 64, "HIGH", "Test.Family", "unit"),
        )
        with self.assertRaises(ValueError):
            parse_line("not-a-hash|HIGH|bad", "unit")
        with self.assertRaises(ValueError):
            parse_line(f"{'b' * 64}|UNKNOWN|bad", "unit")

    def test_disk_backed_dedup_and_shard_output(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            feed = root / "feed.txt"
            output = root / "pack"
            a, b = "a" * 64, "b" * 64
            feed.write_text(
                f"{a}|HIGH|Family.A\n{a}|HIGH|Family.A\n{b}|CRITICAL|Family.B\n",
                encoding="utf-8",
            )
            old_argv = sys.argv
            try:
                sys.argv = [
                    "pack_signatures.py", "--input", str(feed),
                    "--output", str(output), "--shards", "16",
                ]
                self.assertEqual(main(), 0)
            finally:
                sys.argv = old_argv

            manifest = json.loads((output / "manifest.json").read_text(encoding="utf-8"))
            self.assertEqual(manifest["unique_indicators"], 2)
            self.assertFalse(manifest["generated_signatures"])
            self.assertEqual(manifest["trust_state"], "UNSIGNED_REQUIRES_BAV_ED25519_SIGNING")
            lines = []
            for shard in manifest["shards"].values():
                with gzip.open(output / shard["path"], "rt", encoding="utf-8") as stream:
                    lines.extend(stream.read().splitlines())
            self.assertEqual(len(lines), 2)
            self.assertEqual(lines, sorted(lines))

    def test_existing_output_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            feed = root / "feed.txt"
            output = root / "pack"
            feed.write_text(f"{'c' * 64}|HIGH|Test\n", encoding="utf-8")
            output.mkdir()
            (output / "manifest.json").write_text("{}", encoding="utf-8")
            old_argv = sys.argv
            try:
                sys.argv = ["pack_signatures.py", "--input", str(feed), "--output", str(output)]
                with self.assertRaises(SystemExit):
                    main()
            finally:
                sys.argv = old_argv


if __name__ == "__main__":
    unittest.main()
