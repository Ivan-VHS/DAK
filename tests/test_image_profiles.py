from __future__ import annotations

import unittest

from dak.image_layout import plan_image
from dak.image_profiles import evaluate_image_profile


class DuckImageProfileTests(unittest.TestCase):
    def _plan(self, *, efi=300, boot=80, rootfs=2048, sector_size=512):
        mib = 1024 * 1024
        return plan_image(
            [
                {"name": "efi", "type": "system", "size_bytes": efi * mib},
                {"name": "boot", "type": "boot", "size_bytes": boot * mib},
                {"name": "rootfs", "type": "linux", "size_bytes": rootfs * mib},
            ],
            sector_size=sector_size,
        )

    def test_workstation_profile_accepts_complete_minimum_layout(self):
        report = evaluate_image_profile(self._plan())
        self.assertTrue(report["passed"])
        self.assertTrue(all(item["passed"] for item in report["checks"]))
        self.assertFalse(report["write_performed"])
        self.assertFalse(report["gpt_created"])
        self.assertFalse(report["bootability_verified"])

    def test_profile_reports_each_missing_or_undersized_partition(self):
        report = evaluate_image_profile(self._plan(efi=64, boot=32, rootfs=512))
        self.assertFalse(report["passed"])
        failed = {item["id"] for item in report["checks"] if not item["passed"]}
        self.assertEqual(failed, {"partition:efi", "partition:boot", "partition:rootfs"})

    def test_installed_dak_cli_exposes_named_image_profile(self):
        import json
        from contextlib import redirect_stdout
        from io import StringIO
        from pathlib import Path
        import tempfile
        from dak.cli import main

        mib = 1024 * 1024
        plan = plan_image([
            {"name": "efi", "type": "system", "size_bytes": 300 * mib},
            {"name": "boot", "type": "boot", "size_bytes": 80 * mib},
            {"name": "rootfs", "type": "linux", "size_bytes": 2048 * mib},
        ])
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "plan.json"
            path.write_text(json.dumps(plan), encoding="utf-8")
            output = StringIO()
            with redirect_stdout(output):
                result = main(["image-profile", str(path)])
        self.assertEqual(result, 0)
        self.assertTrue(json.loads(output.getvalue())["passed"])

    def test_unknown_profile_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "unknown image profile"):
            evaluate_image_profile(self._plan(), "invented")

    def test_malformed_layout_is_rejected_before_profile_checks(self):
        plan = self._plan()
        plan["partitions"][1]["start_byte"] = plan["partitions"][0]["start_byte"]
        with self.assertRaises(ValueError):
            evaluate_image_profile(plan)


if __name__ == "__main__":
    unittest.main()
