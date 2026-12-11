"""Validate the source-preserving DAK OS component inventory."""
from __future__ import annotations

import csv
import gzip
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INVENTORY = ROOT / "contracts" / "os" / "os_component_inventory.v1.csv.gz"

ALLOWED_OWNERS = {
    "kernel", "system-service", "desktop-session", "desktop-service",
    "application", "userland-tool", "ui_toolkit", "compatibility",
}
ALLOWED_DOMAINS = {
    "kernel_mechanism", "kernel_service", "filesystem_storage", "desktop_shell",
    "settings_and_preferences", "input_and_peripherals", "identity_security",
    "media_and_capture", "command_line_and_admin", "system_app_or_utility",
    "desktop_or_user_service", "ui_control",
}
ALLOWED_BOUNDARIES = {
    "privileged-mechanism", "capability-mediated-service", "vfs-or-storage-service",
    "device-service", "media-service", "security-service", "user-session", "settings-service", "not-kernel",
}


class ComponentInventoryTests(unittest.TestCase):
    def test_inventory_is_complete_and_ordered(self) -> None:
        with gzip.open(INVENTORY, mode="rt", encoding="utf-8", newline="") as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual(len(rows), 1853)
        self.assertEqual([row["id"] for row in rows], [f"OS-{i:04d}" for i in range(1, 1854)])
        self.assertEqual([int(row["source_index"]) for row in rows], list(range(1, 1854)))
        self.assertTrue(all(row["name"].strip() for row in rows))

    def test_every_record_has_a_known_owner_and_boundary(self) -> None:
        with gzip.open(INVENTORY, mode="rt", encoding="utf-8", newline="") as stream:
            rows = list(csv.DictReader(stream))
        for row in rows:
            with self.subTest(component=row["id"]):
                self.assertIn(row["owner_layer"], ALLOWED_OWNERS)
                self.assertIn(row["domain"], ALLOWED_DOMAINS)
                self.assertIn(row["kernel_boundary"], ALLOWED_BOUNDARIES)

    def test_kernel_records_are_privileged_mechanisms_only(self) -> None:
        with gzip.open(INVENTORY, mode="rt", encoding="utf-8", newline="") as stream:
            rows = list(csv.DictReader(stream))
        for row in rows:
            if row["owner_layer"] == "kernel":
                self.assertEqual(row["domain"], "kernel_mechanism")
                self.assertEqual(row["kernel_boundary"], "privileged-mechanism")
            if row["owner_layer"] in {"application", "userland-tool", "ui_toolkit", "compatibility"}:
                self.assertEqual(row["kernel_boundary"], "not-kernel")


if __name__ == "__main__":
    unittest.main()
