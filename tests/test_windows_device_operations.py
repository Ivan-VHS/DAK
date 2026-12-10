from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from agent import duckos_hardware_agent as hardware


class WindowsDeviceOperationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.journal = Path(self.temp.name) / "operations.jsonl"
        self.instance = r"PCI\VEN_1234&DEV_5678\DEVICE_01"
        self.current = {
            "instance_id": self.instance,
            "status": "OK",
            "device_class": "MEDIA",
            "friendly_name": "Test Audio Device",
            "problem_code": 0,
            "present": True,
        }

    def tearDown(self) -> None:
        self.temp.cleanup()

    def _run(self, states, *, operation="restart", admin=True, return_code=0):
        observed = list(states)
        calls = []

        def query(instance_id):
            self.assertEqual(instance_id, self.instance)
            return observed.pop(0) if observed else None

        def runner(argv, **kwargs):
            calls.append((argv, kwargs))
            return type("Completed", (), {
                "returncode": return_code,
                "stdout": "PnPUtil completed",
                "stderr": "",
            })()

        confirmation = f"{operation.upper()} {self.instance}"
        result = hardware.set_windows_device_state(
            operation,
            self.instance,
            confirmation=confirmation,
            is_windows=True,
            admin_check=lambda: admin,
            device_query=query,
            command_runner=runner,
            journal_path=self.journal,
        )
        return result, calls

    def test_restart_requires_exact_instance_and_verifies_afterward(self):
        result, calls = self._run([self.current, self.current])
        self.assertEqual(result["status"], "completed")
        self.assertEqual(calls[0][0][-2:], ["/restart-device", self.instance])
        self.assertFalse(calls[0][1]["shell"])
        self.assertTrue(self.journal.is_file())

    def test_enable_disable_and_remove_use_exact_device_actions(self):
        for operation, after in (
            ("enable", self.current),
            ("disable", {**self.current, "status": "Error", "problem_code": 22}),
            ("remove", None),
        ):
            with self.subTest(operation=operation):
                result, calls = self._run([self.current, after], operation=operation)
                self.assertEqual(result["status"], "completed")
                expected = {
                    "enable": "/enable-device",
                    "disable": "/disable-device",
                    "remove": "/remove-device",
                }[operation]
                self.assertEqual(calls[0][0][-2:], [expected, self.instance])

    def test_wrong_phrase_and_non_admin_never_run_pnputil(self):
        calls = []
        def query(_instance):
            return self.current
        def runner(argv, **kwargs):
            calls.append(argv)
            return type("Completed", (), {"returncode": 0, "stdout": "", "stderr": ""})()

        with self.assertRaisesRegex(ValueError, "exact confirmation"):
            hardware.set_windows_device_state(
                "disable", self.instance, confirmation="yes",
                is_windows=True, admin_check=lambda: True,
                device_query=query, command_runner=runner, journal_path=self.journal,
            )
        with self.assertRaisesRegex(PermissionError, "administrator"):
            hardware.set_windows_device_state(
                "disable", self.instance, confirmation=f"DISABLE {self.instance}",
                is_windows=True, admin_check=lambda: False,
                device_query=query, command_runner=runner, journal_path=self.journal,
            )
        self.assertEqual(calls, [])

    def test_changed_or_missing_target_is_rejected_before_mutation(self):
        calls = []
        def runner(argv, **kwargs):
            calls.append(argv)
            return type("Completed", (), {"returncode": 0, "stdout": "", "stderr": ""})()

        with self.assertRaisesRegex(RuntimeError, "exact PnP instance"):
            hardware.set_windows_device_state(
                "restart", self.instance, confirmation=f"RESTART {self.instance}",
                is_windows=True, admin_check=lambda: True,
                device_query=lambda _instance: {"instance_id": "PCI\\OTHER", "status": "OK", "present": True},
                command_runner=runner, journal_path=self.journal,
            )
        self.assertEqual(calls, [])

    def test_failed_device_state_verification_attempts_inverse_action(self):
        observed = [
            self.current,
            self.current,  # Disable did not take effect.
            self.current,  # Inverse enable is verified.
        ]
        calls = []
        def query(_instance):
            return observed.pop(0)
        def runner(argv, **kwargs):
            calls.append(argv)
            return type("Completed", (), {"returncode": 0, "stdout": "ok", "stderr": ""})()

        result = hardware.set_windows_device_state(
            "disable", self.instance, confirmation=f"DISABLE {self.instance}",
            is_windows=True, admin_check=lambda: True,
            device_query=query, command_runner=runner, journal_path=self.journal,
        )
        self.assertEqual(result["status"], "rolled_back")
        self.assertEqual(calls[0][-2], "/disable-device")
        self.assertEqual(calls[1][-2], "/enable-device")


    def test_system_device_class_is_denied_before_any_platform_write(self):
        calls = []
        device = {**self.current, "device_class": "DiskDrive", "friendly_name": "System Disk"}
        def runner(argv, **kwargs):
            calls.append(argv)
            return type("Completed", (), {"returncode": 0, "stdout": "", "stderr": ""})()
        with self.assertRaisesRegex(PermissionError, "peripheral allow-list"):
            hardware.set_windows_device_state(
                "disable", self.instance, confirmation=f"DISABLE {self.instance}",
                is_windows=True, admin_check=lambda: True,
                device_query=lambda _instance: device,
                command_runner=runner, journal_path=self.journal,
            )
        self.assertEqual(calls, [])

    def test_pnputil_failure_is_not_reported_as_success(self):
        with self.assertRaisesRegex(RuntimeError, "PnPUtil failed"):
            self._run([self.current], return_code=5)


if __name__ == "__main__":
    unittest.main()
