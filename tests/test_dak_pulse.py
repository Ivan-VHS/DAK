from __future__ import annotations

import argparse
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from unittest.mock import patch

from tools.dak_pulse import (
    _watch_interval, collect_snapshot, main,
    parse_loadavg, parse_meminfo, parse_uptime,
)


class ProcfsParsersTests(unittest.TestCase):
    def test_meminfo_uses_available_memory_and_converts_kib_to_bytes(self) -> None:
        parsed = parse_meminfo(
            "MemTotal:       4096 kB\n"
            "MemFree:         512 kB\n"
            "MemAvailable:   2048 kB\n"
        )
        self.assertEqual(parsed, {"total_bytes": 4_194_304, "available_bytes": 2_097_152})

    def test_meminfo_rejects_missing_or_impossible_available_memory(self) -> None:
        with self.assertRaises(ValueError):
            parse_meminfo("MemTotal: 1024 kB\nMemFree: 512 kB\n")
        with self.assertRaises(ValueError):
            parse_meminfo("MemTotal: 1024 kB\nMemAvailable: 2048 kB\n")

    def test_loadavg_reads_exactly_the_three_system_averages(self) -> None:
        self.assertEqual(parse_loadavg("0.50 0.25 0.10 1/42 1234\n"), (0.5, 0.25, 0.1))

    def test_loadavg_rejects_nan_and_negative_values(self) -> None:
        with self.assertRaises(ValueError):
            parse_loadavg("nan 0.25 0.10 1/42 1234")
        with self.assertRaises(ValueError):
            parse_loadavg("0.50 -0.25 0.10 1/42 1234")

    def test_uptime_returns_the_monotonic_seconds_field(self) -> None:
        self.assertEqual(parse_uptime("86400.50 123456.00\n"), 86400.5)

    def test_uptime_rejects_invalid_values(self) -> None:
        with self.assertRaises(ValueError):
            parse_uptime("-1.0 2.0")


class SnapshotTests(unittest.TestCase):
    def test_snapshot_reports_only_aggregate_host_metrics(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            proc = Path(temporary) / "proc"
            proc.mkdir()
            (proc / "meminfo").write_text(
                "MemTotal: 4096 kB\nMemAvailable: 1024 kB\n", encoding="utf-8"
            )
            (proc / "uptime").write_text("123.45 678.90\n", encoding="utf-8")
            (proc / "loadavg").write_text("0.50 0.25 0.10 1/42 1234\n", encoding="utf-8")
            with patch("tools.dak_pulse.platform.system", return_value="Linux"), \
                 patch("tools.dak_pulse.platform.release", return_value="test-kernel"), \
                 patch("tools.dak_pulse.platform.machine", return_value="x86_64"), \
                 patch("tools.dak_pulse.os.cpu_count", return_value=8):
                snapshot = collect_snapshot(proc_root=proc, disk_path=Path(temporary))
        self.assertEqual(snapshot["schema"], "dak.pulse.snapshot.v1")
        self.assertEqual(snapshot["host"]["system"], "Linux")
        self.assertEqual(snapshot["cpu"]["logical_count"], 8)
        self.assertEqual(snapshot["cpu"]["load_average"], [0.5, 0.25, 0.1])
        self.assertEqual(snapshot["uptime_seconds"], 123.45)
        self.assertEqual(snapshot["memory"]["total_bytes"], 4_194_304)
        self.assertEqual(snapshot["memory"]["available_bytes"], 1_048_576)
        self.assertEqual(snapshot["memory"]["used_permille"], 750)
        self.assertGreater(snapshot["filesystem"]["total_bytes"], 0)
        self.assertNotIn("processes", snapshot)
        self.assertNotIn("network", snapshot)

    def test_missing_procfs_data_is_unavailable_not_fabricated_as_zero(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            with patch("tools.dak_pulse.platform.system", return_value="Linux"):
                snapshot = collect_snapshot(
                    proc_root=Path(temporary) / "missing-proc",
                    disk_path=Path(temporary),
                )
        self.assertIsNone(snapshot["memory"])
        self.assertIsNone(snapshot["uptime_seconds"])
        self.assertIsNone(snapshot["cpu"]["load_average"])

    def test_cli_json_emits_a_versioned_snapshot(self) -> None:
        output = StringIO()
        with redirect_stdout(output):
            exit_code = main(["--json"])
        snapshot = json.loads(output.getvalue())
        self.assertEqual(exit_code, 0)
        self.assertEqual(snapshot["schema"], "dak.pulse.snapshot.v1")
        self.assertEqual(snapshot["collection"]["mode"], "read_only")
        self.assertFalse(snapshot["collection"]["network_access"])

    def test_watch_interval_is_bounded(self) -> None:
        self.assertEqual(_watch_interval("5"), 5.0)
        with self.assertRaises(argparse.ArgumentTypeError):
            _watch_interval("0.5")
        with self.assertRaises(argparse.ArgumentTypeError):
            _watch_interval("61")


if __name__ == "__main__":
    unittest.main()
