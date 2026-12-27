from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path

from oplague.driver_operations import (
    CONFIRMATION_PHRASE,
    DriverOperationError,
    execute_device_action,
    execute_driver_plan,
)
from tools.dry_run import build_dry_run_plan


class FakeBackend:
    def __init__(self, *, elevated: bool = True, verify_status: str = "OK") -> None:
        self.elevated = elevated
        self.verify_status = verify_status
        self.events: list[tuple[str, object]] = []
        self.device = {
            "instance_id": r"PCI\VEN_1234&DEV_5678",
            "name": "USB Audio Adapter",
            "class": "MEDIA",
            "status": "OK",
            "hardware_ids": [r"PCI\VEN_1234&DEV_5678"],
            "compatible_ids": [],
        }

    def is_elevated(self) -> bool:
        return self.elevated

    def find_device(self, instance_id: str):
        return dict(self.device) if instance_id.casefold() == self.device["instance_id"].casefold() else None

    def verify_package(self, package_root: Path, inf_path: Path):
        self.events.append(("verify_package", str(inf_path)))
        return {"trusted": True, "catalog": "driver.cat", "signer": "Test signer"}

    def export_current_driver(self, instance_id: str, destination: Path):
        destination.mkdir(parents=True, exist_ok=True)
        (destination / "previous.inf").write_text("[Version]\n", encoding="utf-8")
        self.events.append(("backup", instance_id))
        return {"created": True, "path": str(destination)}

    def apply_driver(self, inf_path: Path, instance_id: str):
        self.events.append(("apply", (str(inf_path), instance_id)))
        return {"exit_code": 0, "published_inf": "oem42.inf"}

    def apply_device_action(self, operation: str, instance_id: str):
        self.events.append(("device_action", (operation, instance_id)))
        return {"exit_code": 0}

    def find_devices_for_ids(self, device_ids: list[str]):
        expected = {value.casefold() for value in device_ids}
        observed = {value.casefold() for value in self.device["hardware_ids"]}
        return [dict(self.device)] if expected.intersection(observed) else []

    def verify_device(self, instance_id: str):
        return {"instance_id": instance_id, "status": self.verify_status, "driver_version": "2.0"}

    def rollback_driver(self, backup_path: Path, instance_id: str):
        self.events.append(("rollback", (str(backup_path), instance_id)))
        return {"restored": True}

    def write_event(self, event):
        self.events.append(("journal", event["state"]))


class DriverOperationTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.package = self.root / "package"
        self.package.mkdir()
        (self.package / "driver.inf").write_text("[Version]\nCatalogFile=driver.cat\n[Manufacturer]\n%Vendor%=Models\n[Models]\n%Adapter%=Install, PCI\\VEN_1234&DEV_5678\n", encoding="utf-8")
        (self.package / "driver.cat").write_bytes(b"test-catalog")
        (self.package / "driver.sys").write_bytes(b"test-driver")
        self.backups = self.root / "backups"
        self.device = {
            "instance_id": r"PCI\VEN_1234&DEV_5678",
            "name": "USB Audio Adapter",
            "class": "MEDIA",
            "hardware_ids": [r"PCI\VEN_1234&DEV_5678"],
            "compatible_ids": [],
        }
        self.package_info = {
            "package_id": "vendor.net",
            "version": "2.0",
            "sha256": self._package_digest(),
            "device_ids": [r"PCI\VEN_1234&DEV_5678"],
            "path": str(self.package),
            "inf_path": str(self.package / "driver.inf"),
        }
        self.match = {
            "matched": True,
            "match_type": "hardware-id",
            "matched_device_id": r"PCI\VEN_1234&DEV_5678",
            "matched_inf_id": r"PCI\VEN_1234&DEV_5678",
        }
        self.plan = build_dry_run_plan(
            device=self.device,
            package=self.package_info,
            match=self.match,
            audit_status="passed",
            signature_status="trusted",
            inventory_revision=1,
            created_at="2026-12-10T00:00:00Z",
        )

    def tearDown(self):
        self.temp.cleanup()

    def _package_digest(self):
        digest = hashlib.sha256()
        for path in sorted(self.package.rglob("*")):
            if path.is_file():
                relative = path.relative_to(self.package).as_posix().encode("utf-8")
                data = path.read_bytes()
                digest.update(len(relative).to_bytes(4, "big"))
                digest.update(relative)
                digest.update(len(data).to_bytes(8, "big"))
                digest.update(data)
        return digest.hexdigest()

    def test_trusted_plan_executes_and_commits_after_verification(self):
        backend = FakeBackend()
        result = execute_driver_plan(
            self.plan,
            backup_dir=self.backups,
            confirmation=CONFIRMATION_PHRASE,
            backend=backend,
        )
        self.assertEqual(result["status"], "committed")
        self.assertTrue(result["verification"]["passed"])
        self.assertIn(("apply", (str(self.package / "driver.inf"), self.device["instance_id"])), backend.events)
        self.assertEqual(backend.events[-1][0], "journal")

    def test_missing_confirmation_or_elevation_prevents_any_mutation(self):
        backend = FakeBackend()
        with self.assertRaises(DriverOperationError):
            execute_driver_plan(
                self.plan, backup_dir=self.backups, confirmation="yes", backend=backend
            )
        self.assertFalse(any(name in {"backup", "apply"} for name, _ in backend.events))

        denied = FakeBackend(elevated=False)
        with self.assertRaises(DriverOperationError):
            execute_driver_plan(
                self.plan,
                backup_dir=self.backups,
                confirmation=CONFIRMATION_PHRASE,
                backend=denied,
            )
        self.assertFalse(any(name in {"backup", "apply"} for name, _ in denied.events))

    def test_compatible_id_only_plan_is_not_executable(self):
        compatible = dict(self.plan)
        compatible["compatibility_evidence"] = {
            "matched": True,
            "match_type": "compatible-id",
            "matched_device_id": r"PCI\\VEN_1234",
            "matched_inf_id": r"PCI\\VEN_1234",
        }
        from oplague.driver_operations import _canonical
        compatible["plan_sha256"] = hashlib.sha256(_canonical({k: v for k, v in compatible.items() if k != "plan_sha256"})).hexdigest()
        with self.assertRaisesRegex(DriverOperationError, "Hardware ID"):
            execute_driver_plan(compatible, backup_dir=self.backups, confirmation=CONFIRMATION_PHRASE, backend=FakeBackend())

    def test_changed_package_or_tampered_plan_is_rejected(self):
        backend = FakeBackend()
        (self.package / "driver.sys").write_bytes(b"changed")
        with self.assertRaisesRegex(DriverOperationError, "SHA-256"):
            execute_driver_plan(
                self.plan,
                backup_dir=self.backups,
                confirmation=CONFIRMATION_PHRASE,
                backend=backend,
            )
        self.assertFalse(any(name in {"backup", "apply"} for name, _ in backend.events))

        tampered = dict(self.plan)
        tampered["target"] = {**tampered["target"], "package_version": "99.0"}
        with self.assertRaisesRegex(DriverOperationError, "digest"):
            execute_driver_plan(
                tampered,
                backup_dir=self.backups,
                confirmation=CONFIRMATION_PHRASE,
                backend=FakeBackend(),
            )

    def test_failed_post_apply_verification_rolls_back(self):
        backend = FakeBackend(verify_status="Error")
        result = execute_driver_plan(
            self.plan,
            backup_dir=self.backups,
            confirmation=CONFIRMATION_PHRASE,
            backend=backend,
        )
        self.assertEqual(result["status"], "rolled_back")
        self.assertTrue(any(name == "rollback" for name, _ in backend.events))

    def test_unsupported_device_class_is_rejected_before_mutation(self):
        backend = FakeBackend()
        backend.device["class"] = "Net"
        with self.assertRaisesRegex(DriverOperationError, "peripheral allow-list"):
            execute_device_action(
                "disable",
                self.device["instance_id"],
                confirmation=CONFIRMATION_PHRASE,
                backend=backend,
            )
        self.assertFalse(any(name == "device_action" for name, _ in backend.events))

    def test_device_lifecycle_action_requires_confirmation_and_exact_target(self):
        backend = FakeBackend()
        result = execute_device_action(
            "restart",
            self.device["instance_id"],
            confirmation=CONFIRMATION_PHRASE,
            backend=backend,
        )
        self.assertEqual(result["status"], "completed")
        self.assertIn(
            ("device_action", ("restart", self.device["instance_id"])),
            backend.events,
        )
        with self.assertRaises(DriverOperationError):
            execute_device_action(
                "disable", "PCI\\OTHER", confirmation=CONFIRMATION_PHRASE, backend=backend
            )


if __name__ == "__main__":
    unittest.main()
