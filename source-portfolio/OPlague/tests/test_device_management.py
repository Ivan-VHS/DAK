from __future__ import annotations

import ctypes
import hashlib
import os
import shutil
import subprocess
import tempfile
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from unittest.mock import patch

from oplague.device_management import (
    DeviceManagementError,
    DeviceManagementService,
    ManagementPlan,
    PLAN_SCHEMA,
)


class DeviceManagementTests(unittest.TestCase):
    def setUp(self) -> None:
        self.device = {
            "name": "Example network adapter",
            "status": "OK",
            "manufacturer": "Example Vendor",
            "class": "Net",
            "instance_id": r"PCI\VEN_1234&DEV_5678\DEVICE-A",
            "pnp_id": r"PCI\VEN_1234&DEV_5678\DEVICE-A",
            "problem_code": 0,
            "present": True,
            "hardware_ids": [r"PCI\VEN_1234&DEV_5678"],
            "compatible_ids": [r"PCI\VEN_1234"],
            "driver_version": "1.0.0",
            "driver_provider": "Example Vendor",
        }
        self.devices = [dict(self.device)]
        self.driver_state = {
            "drivers": [
                {
                    "published_name": "oem1.inf",
                    "provider": "Example Vendor",
                    "class": "Net",
                    "version": "1.0.0",
                    "boot_critical": False,
                }
            ],
            "bindings": [
                {
                    "device_id": self.device["instance_id"],
                    "inf_name": "oem1.inf",
                    "version": "1.0.0",
                    "provider": "Example Vendor",
                    "is_signed": True,
                }
            ],
        }
        self.commands: list[list[str]] = []
        self.now = datetime(2026, 12, 13, 12, 0, tzinfo=timezone.utc)

        def runner(command: list[str], **kwargs):
            self.commands.append(list(command))
            class Result:
                returncode = 0
                stdout = "Command completed successfully."
                stderr = ""
            return Result()

        self.runner = runner
        self.service = DeviceManagementService(
            device_provider=lambda: [dict(item) for item in self.devices],
            driver_provider=lambda: {
                "drivers": [dict(item) for item in self.driver_state["drivers"]],
                "bindings": [dict(item) for item in self.driver_state["bindings"]],
            },
            runner=self.runner,
            admin_check=lambda: True,
            platform_name="nt",
            guard=lambda *_args: None,
            pnputil_path="pnputil.exe",
            state_dir=Path(tempfile.gettempdir()) / f"oplague-test-{os.getpid()}",
            clock=lambda: self.now,
        )

    def tearDown(self) -> None:
        shutil.rmtree(self.service.state_dir, ignore_errors=True)

    def test_device_plan_is_exact_and_expires(self) -> None:
        plan = self.service.prepare_device_action(
            "device.disable", self.device["instance_id"]
        )
        self.assertEqual(plan.schema, PLAN_SCHEMA)
        self.assertEqual(plan.target_instance_id, self.device["instance_id"])
        self.assertEqual(plan.operation, "device.disable")
        self.assertTrue(plan.confirmation.startswith("APPLY "))
        self.assertGreater(
            datetime.fromisoformat(plan.expires_utc.replace("Z", "+00:00")),
            self.now,
        )

    def test_invalid_confirmation_never_runs_a_command(self) -> None:
        plan = self.service.prepare_device_action(
            "device.disable", self.device["instance_id"]
        )
        with self.assertRaisesRegex(DeviceManagementError, "confirmation"):
            self.service.apply_plan(plan, "APPLY WRONG")
        self.assertEqual(self.commands, [])

    def test_non_admin_cannot_apply_a_plan(self) -> None:
        service = DeviceManagementService(
            device_provider=lambda: [dict(self.device)],
            runner=self.runner,
            admin_check=lambda: False,
            platform_name="nt",
            guard=lambda *_args: None,
            clock=lambda: self.now,
        )
        plan = service.prepare_device_action(
            "device.enable", self.device["instance_id"]
        )
        with self.assertRaisesRegex(DeviceManagementError, "elevated Windows session"):
            service.apply_plan(plan, plan.confirmation)
        self.assertEqual(self.commands, [])

    def test_expired_plan_is_rejected(self) -> None:
        plan = self.service.prepare_device_action(
            "device.disable", self.device["instance_id"]
        )
        self.now += timedelta(seconds=PLAN_TTL_SECONDS_FOR_TEST + 1)
        with self.assertRaisesRegex(DeviceManagementError, "expired"):
            self.service.apply_plan(plan, plan.confirmation)
        self.assertEqual(self.commands, [])

    def test_device_change_after_plan_invalidates_it(self) -> None:
        plan = self.service.prepare_device_action(
            "device.disable", self.device["instance_id"]
        )
        self.devices[0]["driver_version"] = "2.0.0"
        with self.assertRaisesRegex(DeviceManagementError, "changed after planning"):
            self.service.apply_plan(plan, plan.confirmation)
        self.assertEqual(self.commands, [])

    def test_critical_device_classes_cannot_be_disabled_or_restarted(self) -> None:
        self.devices[0]["class"] = "System"
        for operation in ("device.disable", "device.restart"):
            with self.subTest(operation=operation):
                with self.assertRaisesRegex(DeviceManagementError, "critical system"):
                    self.service.prepare_device_action(operation, self.device["instance_id"])

    def test_device_disable_uses_one_exact_pnputil_target_and_verifies(self) -> None:
        def runner(command: list[str], **kwargs):
            self.commands.append(list(command))
            self.devices[0]["problem_code"] = 22
            self.devices[0]["status"] = "Error"
            class Result:
                returncode = 0
                stdout = "Device disabled."
                stderr = ""
            return Result()

        self.service.runner = runner
        plan = self.service.prepare_device_action(
            "device.disable", self.device["instance_id"]
        )
        result = self.service.apply_plan(plan, plan.confirmation)
        self.assertEqual(
            self.commands[0],
            ["pnputil.exe", "/disable-device", self.device["instance_id"]],
        )
        self.assertTrue(result["verified"])
        self.assertEqual(result["status"], "completed")
        self.assertNotIn("/force", self.commands[0])

    def test_replayed_plan_is_rejected(self) -> None:
        plan = self.service.prepare_device_action(
            "device.restart", self.device["instance_id"]
        )
        self.service._consumed_plans.add(plan.transaction_id)
        with self.assertRaisesRegex(DeviceManagementError, "already been consumed"):
            self.service.apply_plan(plan, plan.confirmation)
        self.assertEqual(self.commands, [])

    def test_invalid_platform_cannot_prepare_or_apply_device_actions(self) -> None:
        service = DeviceManagementService(platform_name="posix")
        with self.assertRaisesRegex(DeviceManagementError, "Windows-only"):
            service.prepare_device_action(
                "device.enable", self.device["instance_id"]
            )

    def test_driver_removal_refuses_in_use_package(self) -> None:
        with self.assertRaisesRegex(DeviceManagementError, "still bound"):
            self.service.prepare_driver_removal("oem1.inf")

    def test_driver_removal_refuses_boot_critical_package(self) -> None:
        self.driver_state["bindings"] = []
        self.driver_state["drivers"][0]["boot_critical"] = True
        with self.assertRaisesRegex(DeviceManagementError, "Boot-critical"):
            self.service.prepare_driver_removal("oem1.inf")

    def test_driver_install_requires_one_device_candidate(self) -> None:
        package = {
            "path": r"C:\Drivers\example\example.inf",
            "root": r"C:\Drivers\example",
            "sha256": "a" * 64,
            "file_count": 2,
            "total_bytes": 4096,
            "catalog_path": r"C:\Drivers\example\example.cat",
            "catalog_sha256": "b" * 64,
            "inf_sha256": "c" * 64,
            "device_ids": [r"PCI\VEN_1234&DEV_5678"],
            "metadata": {"provider": "Example Vendor"},
        }
        self.service._inspect_driver_package = lambda _path: package
        self.devices.append({
            **self.device,
            "instance_id": r"PCI\VEN_1234&DEV_5678\DEVICE-B",
            "pnp_id": r"PCI\VEN_1234&DEV_5678\DEVICE-B",
        })
        with self.assertRaisesRegex(DeviceManagementError, "exactly one"):
            self.service.prepare_driver_install(package["path"])

    def test_driver_store_identity_requires_matching_inf_and_catalog_bytes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            store = root / "driver.inf"
            catalog = root / "driver.cat"
            inf_bytes = b"[Version]\nCatalogFile=driver.cat\n"
            cat_bytes = b"signed catalog fixture"
            store.write_bytes(inf_bytes)
            catalog.write_bytes(cat_bytes)
            package = {
                "inf_sha256": hashlib.sha256(inf_bytes).hexdigest(),
                "catalog_sha256": hashlib.sha256(cat_bytes).hexdigest(),
                "metadata": {"catalogfile": "driver.cat"},
            }
            driver_state = {
                "drivers": [{
                    "published_name": "oem7.inf",
                    "original_file_name": str(store),
                }],
                "bindings": [],
            }
            self.assertTrue(
                self.service._driver_store_package_matches(
                    driver_state, "oem7.inf", package
                )
            )
            catalog.write_bytes(b"different catalog")
            self.assertFalse(
                self.service._driver_store_package_matches(
                    driver_state, "oem7.inf", package
                )
            )

    def test_completed_transaction_is_recovered_from_jsonl_audit(self) -> None:
        plan = self.service.prepare_device_action(
            "device.restart", self.device["instance_id"]
        )
        result = self.service.apply_plan(plan, plan.confirmation)
        restored = DeviceManagementService(
            device_provider=lambda: [dict(item) for item in self.devices],
            driver_provider=lambda: self.driver_state,
            runner=self.runner,
            admin_check=lambda: True,
            platform_name="nt",
            guard=lambda *_args: None,
            pnputil_path="pnputil.exe",
            state_dir=self.service.state_dir,
            clock=lambda: self.now,
        )
        recent = restored.recent_transactions(limit=10)
        recovered = next(
            item for item in recent
            if item.get("transaction_id") == result["transaction_id"]
        )
        self.assertEqual(recovered["operation"], "device.restart")
        self.assertEqual(recovered["status"], "completed")

    def test_driver_plan_is_immutable_and_uses_typed_confirmation(self) -> None:
        plan = self.service.prepare_device_action(
            "device.enable", self.device["instance_id"]
        )
        self.assertIsInstance(plan, ManagementPlan)
        with self.assertRaisesRegex(DeviceManagementError, "confirmation"):
            self.service.apply_plan(plan, "APPLY 000000")
        self.assertEqual(self.commands, [])


PLAN_TTL_SECONDS_FOR_TEST = 601


class NativeMutationGuardTests(unittest.TestCase):
    def test_c_guard_accepts_exact_requests_and_rejects_command_injection(self) -> None:
        if os.name == "nt":
            self.skipTest("The Windows build workflow compiles the native guard with MSVC")
        compiler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
        if compiler is None:
            self.skipTest("A C11 compiler is not installed on this runner")

        root = Path(__file__).resolve().parents[1]
        source = root / "native" / "oplague_driver_guard.c"
        with tempfile.TemporaryDirectory() as directory:
            library_path = Path(directory) / ("guard.dll" if os.name == "nt" else "guard.so")
            arguments = [compiler, "-std=c11", "-Wall", "-Wextra", "-Werror"]
            arguments.extend(["-shared", "-fPIC", str(source), "-o", str(library_path)])
            completed = subprocess.run(
                arguments, capture_output=True, text=True, check=False
            )
            self.assertEqual(
                completed.returncode, 0,
                msg=completed.stdout + completed.stderr,
            )
            library = ctypes.CDLL(str(library_path))
            validate = library.oplague_validate_mutation_request
            validate.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
            validate.restype = ctypes.c_int

            def check(operation: str, target: str, package: str = "") -> int:
                return validate(
                    operation.encode(), target.encode(), package.encode()
                )

            device = r"PCI\VEN_1234&DEV_5678\DEVICE-A"
            self.assertEqual(check("device.disable", device), 0)
            self.assertEqual(check("device.restart", device), 0)
            self.assertNotEqual(check("device.disable", "*"), 0)
            self.assertNotEqual(
                check("device.disable", device + "&" + "&& whoami"), 0
            )
            self.assertEqual(
                check("driver.remove", "", "oem42.inf"), 0
            )
            self.assertEqual(
                check("driver.stage", "", r"C:\Drivers\Example\driver.inf"), 0
            )
            self.assertNotEqual(
                check("driver.remove", "", "oem42.inf /force"), 0
            )
            self.assertNotEqual(
                check("driver.stage", "", r"C:\Drivers\..\evil.inf"), 0
            )
            self.assertNotEqual(
                check("device.remove", device), 0
            )


if __name__ == "__main__":
    unittest.main()
