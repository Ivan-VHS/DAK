from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from oplague.reaper_platform import ReaperPlatformPolicy, ReaperPlatformPolicyError


class ReaperPlatformPolicyTests(unittest.TestCase):
    def test_inspection_grants_are_narrow(self) -> None:
        policy_path = Path(__file__).resolve().parents[1] / "integrations" / "reaper" / "platform-runtime.v1.json"
        policy = ReaperPlatformPolicy.from_file(policy_path)
        self.assertEqual(policy.authorize("device.enumerate"), "device.discovery")
        self.assertEqual(policy.authorize("clock.monotonic"), "clock")

    def test_driver_write_and_process_launch_are_denied(self) -> None:
        policy_path = Path(__file__).resolve().parents[1] / "integrations" / "reaper" / "platform-runtime.v1.json"
        policy = ReaperPlatformPolicy.from_file(policy_path)
        for operation in ("driver.bind", "device.mmio_write", "kernel.syscall", "process.spawn"):
            with self.subTest(operation=operation), self.assertRaises(ReaperPlatformPolicyError):
                policy.authorize(operation)

    def test_unknown_contract_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.json"
            path.write_text('{"contract":"reaper.platform-runtime/v9"}', encoding="utf-8")
            with self.assertRaises(ReaperPlatformPolicyError):
                ReaperPlatformPolicy.from_file(path)


if __name__ == "__main__":
    unittest.main()
