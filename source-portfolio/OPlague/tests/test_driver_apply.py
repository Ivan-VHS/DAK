from __future__ import annotations

import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch

from tools.dry_run import build_dry_run_plan
from tools.driver_apply import DriverApplyError, apply_driver_plan


INF_TEXT = """[Version]
Signature="$Windows NT$"

[Manufacturer]
%Vendor%=Models,NTamd64

[Models.NTamd64]
%NetworkAdapter%=Install,PCI\\VEN_1234&DEV_5678
"""


class DriverApplyTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.package = self.root / "network-driver.zip"
        self.package.write_bytes(b"trusted-package-fixture")
        self.extracted = self.root / "extracted"
        self.extracted.mkdir()
        self.inf = self.extracted / "net.inf"
        self.inf.write_text(INF_TEXT, encoding="utf-8")
        device = {
            "instance_id": r"PCI\VEN_1234&DEV_5678",
            "name": "Network Adapter",
            "hardware_ids": [r"PCI\VEN_1234&DEV_5678"],
            "compatible_ids": [r"PCI\VEN_1234"],
        }
        package = {
            "package_id": "vendor.net",
            "version": "2.0",
            "sha256": hashlib.sha256(self.package.read_bytes()).hexdigest(),
            "device_ids": [r"PCI\VEN_1234&DEV_5678"],
        }
        match = {
            "matched": True,
            "match_type": "hardware-id",
            "matched_device_id": r"PCI\VEN_1234&DEV_5678",
            "matched_inf_id": r"PCI\VEN_1234&DEV_5678",
        }
        self.plan = build_dry_run_plan(
            device=device,
            package=package,
            match=match,
            audit_status="passed",
            signature_status="trusted",
            inf_sha256=hashlib.sha256(self.inf.read_bytes()).hexdigest(),
        )
        self.confirmation = f"INSTALL DRIVER {self.plan['plan_sha256']}"
        self.calls: list[tuple[list[str], dict[str, object]]] = []
        self.pnputil = self.root / "System32" / "pnputil.exe"
        self.pnputil.parent.mkdir()
        self.pnputil.write_bytes(b"test executable placeholder")

    def _runner(self, argv: list[str], **kwargs: object) -> SimpleNamespace:
        self.calls.append((argv, kwargs))
        return SimpleNamespace(returncode=0, stdout="Driver package added successfully", stderr="")

    def _execute(self, **overrides: object) -> dict[str, object]:
        arguments: dict[str, object] = {
            "plan": self.plan,
            "package_path": self.package,
            "package_root": self.extracted,
            "inf_path": self.inf,
            "current_devices": [{
                "pnp_id": r"PCI\VEN_1234&DEV_5678",
                "hardware_ids": [r"PCI\VEN_1234&DEV_5678"],
                "compatible_ids": [r"PCI\VEN_1234"],
            }],
            "confirmation": self.confirmation,
            "is_windows": True,
            "is_admin": True,
            "process_runner": self._runner,
        }
        arguments.update(overrides)
        with patch("tools.driver_apply._system_pnputil", return_value=self.pnputil):
            return apply_driver_plan(**arguments)  # type: ignore[arg-type]

    def test_install_executes_fixed_pnputil_argv_after_explicit_confirmation(self) -> None:
        result = self._execute()
        self.assertEqual(result["status"], "applied")
        self.assertTrue(result["executed"])
        self.assertEqual(result["inf_sha256"], self.plan["preconditions"]["inf_sha256"])
        self.assertEqual(
            self.calls[0][0],
            [str(self.pnputil), "/add-driver", str(self.inf.resolve()), "/install"],
        )
        self.assertFalse(self.calls[0][1]["shell"])
        self.assertFalse(result["policy"]["package_payload_executed"])  # type: ignore[index]

    def test_wrong_confirmation_never_launches_system_tool(self) -> None:
        with self.assertRaisesRegex(DriverApplyError, "explicit confirmation"):
            self._execute(confirmation="INSTALL DRIVER")
        self.assertEqual(self.calls, [])

    def test_changed_package_or_inf_blocks_execution(self) -> None:
        self.package.write_bytes(b"changed")
        with self.assertRaisesRegex(DriverApplyError, "stale"):
            self._execute()
        self.assertEqual(self.calls, [])
        self.package.write_bytes(b"trusted-package-fixture")
        self.inf.write_text(INF_TEXT + "\n; changed after review\n", encoding="utf-8")
        with self.assertRaisesRegex(DriverApplyError, "INF SHA-256 changed"):
            self._execute()
        self.assertEqual(self.calls, [])

    def test_target_must_remain_present_with_exact_live_hardware_id(self) -> None:
        with self.assertRaisesRegex(DriverApplyError, "no longer present"):
            self._execute(current_devices=[{"pnp_id": r"PCI\VEN_9999", "hardware_ids": []}])
        self.assertEqual(self.calls, [])
        with self.assertRaisesRegex(DriverApplyError, "live PnP hardware IDs"):
            self._execute(current_devices=[{
                "pnp_id": r"PCI\VEN_1234&DEV_5678",
                "hardware_ids": [r"PCI\VEN_9999&DEV_0001"],
                "compatible_ids": [],
            }])
        self.assertEqual(self.calls, [])

    def test_selected_inf_must_contain_the_exact_hardware_id(self) -> None:
        self.inf.write_text(
            INF_TEXT.replace(r"PCI\VEN_1234&DEV_5678", r"PCI\VEN_9999&DEV_0001"),
            encoding="utf-8",
        )
        with self.assertRaisesRegex(DriverApplyError, "INF SHA-256 changed"):
            self._execute()
        self.assertEqual(self.calls, [])

    def test_platform_and_elevation_are_required(self) -> None:
        with self.assertRaisesRegex(DriverApplyError, "only on Windows"):
            self._execute(is_windows=False)
        with self.assertRaisesRegex(DriverApplyError, "administrator elevation"):
            self._execute(is_admin=False)
        self.assertEqual(self.calls, [])

    def test_compatible_id_match_is_not_auto_applied(self) -> None:
        bad_plan = dict(self.plan)
        bad_plan["compatibility_evidence"] = {
            **bad_plan["compatibility_evidence"], "match_type": "compatible-id"
        }
        bad_plan.pop("plan_sha256")
        bad_plan["plan_sha256"] = hashlib.sha256(json.dumps(
            bad_plan, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
        ).encode("utf-8")).hexdigest()
        with self.assertRaisesRegex(DriverApplyError, "exact Hardware ID"):
            self._execute(plan=bad_plan, confirmation=f"INSTALL DRIVER {bad_plan['plan_sha256']}")
        self.assertEqual(self.calls, [])

    def test_inf_must_stay_inside_package_root(self) -> None:
        outside = self.root / "outside.inf"
        outside.write_text(INF_TEXT, encoding="utf-8")
        with self.assertRaisesRegex(DriverApplyError, "inside"):
            self._execute(inf_path=outside)
        self.assertEqual(self.calls, [])

    def test_nonzero_pnputil_result_is_reported(self) -> None:
        def failed_runner(argv: list[str], **kwargs: object) -> SimpleNamespace:
            self.calls.append((argv, kwargs))
            return SimpleNamespace(returncode=1, stdout="", stderr="Windows rejected the package")
        result = self._execute(process_runner=failed_runner)
        self.assertEqual(result["status"], "failed")
        self.assertEqual(result["return_code"], 1)


if __name__ == "__main__":
    unittest.main()
