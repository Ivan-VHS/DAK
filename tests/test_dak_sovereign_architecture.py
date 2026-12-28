from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class DAKSovereignArchitectureTests(unittest.TestCase):
    def test_primary_architecture_uses_canonical_os_identity(self) -> None:
        architecture = (ROOT / "ARCHITECTURE.md").read_text(encoding="utf-8")
        self.assertTrue(architecture.startswith("# DAK — System Core"))
        self.assertNotRegex(
            architecture,
            re.compile(r"\bDuck(?:\s+OS|Kernel|Boot|Bridge)\b", re.IGNORECASE),
        )
        self.assertIn("OS identity is **DAK**.", architecture)
        self.assertIn("Mora", architecture)
        self.assertIn("DAKBoot", architecture)

    def test_readme_points_to_the_sovereign_integration_contract(self) -> None:
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        self.assertIn("## DAK platform-federation contracts", readme)
        self.assertIn("docs/DAK_SOVEREIGN_2027_INTEGRATION.md", readme)

    def test_integration_contract_covers_all_twelve_blocks(self) -> None:
        spec = (ROOT / "docs/DAK_SOVEREIGN_2027_INTEGRATION.md").read_text(
            encoding="utf-8"
        )
        for block in (
            "NSS", "TFS-Ω", "MPG", "SUIF", "CRI", "ZPS",
            "OCSL", "AOC", "HIDV", "RAVP", "SDB", "BSHT",
        ):
            with self.subTest(block=block):
                self.assertIn(block, spec)

    def test_contract_preserves_existing_ownership_and_maturity_boundaries(self) -> None:
        spec = (ROOT / "docs/DAK_SOVEREIGN_2027_INTEGRATION.md").read_text(
            encoding="utf-8"
        )
        self.assertIn("not a declaration that every subsystem is implemented", spec)
        self.assertIn("VentuSample", spec)
        self.assertIn("Reaper", spec)
        self.assertIn("policy-tested", spec)
        self.assertIn("target-verified", spec)
        self.assertIn("not persistent snapshot storage", spec)
        self.assertIn("live telemetry and qualified hardware adapters", spec)

    def test_primary_ci_display_names_use_dak_identity(self) -> None:
        workflow_paths = (
            ".github/workflows/duck-dualboot-qemu.yml",
            ".github/workflows/duck-ecosystem-map.yml",
            ".github/workflows/duck-everyday.yml",
            ".github/workflows/duck-installer-qa.yml",
            ".github/workflows/duck-native-desktop-core.yml",
            ".github/workflows/abi.yml",
            ".github/workflows/dabi64.yml",
            ".github/workflows/full-system-roadmap.yml",
        )
        for relative_path in workflow_paths:
            with self.subTest(path=relative_path):
                workflow = (ROOT / relative_path).read_text(encoding="utf-8")
                display_name = next(
                    line for line in workflow.splitlines() if line.startswith("name:")
                )
                self.assertIn("DAK", display_name)
                self.assertNotRegex(
                    display_name, re.compile(r"\\bDuck", re.IGNORECASE)
                )

    def test_integration_references_resolve_to_existing_sources(self) -> None:
        paths = (
            "foundation/product_identity.h",
            "foundation/product_identity.c",
            "tests/test_product_identity.c",
            "DAK/security/capabilities.rpr",
            "DAK/security/capability_broker.rpr",
            "DAK/storage/journal.rpr",
            "docs/DAK_RECOVERY_POINT_V1.md",
            "docs/DAK_EVENT_JOURNAL_V1.md",
            "docs/DAK_AETHER2X_POWER_SUBSYSTEM_V1.md",
            "docs/DAK_GPU_FAULT_GUARD_V1.md",
            "docs/DAKBOOT_CORE.md",
            "docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md",
        )
        for relative_path in paths:
            with self.subTest(path=relative_path):
                self.assertTrue((ROOT / relative_path).is_file(), relative_path)


if __name__ == "__main__":
    unittest.main()
