from __future__ import annotations

import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
AUR = ROOT / "aur"


class DAKUpdateIntegrationTests(unittest.TestCase):
    def test_aur_is_the_single_update_owner_in_root_build(self) -> None:
        root_cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("add_subdirectory(aur)", root_cmake)
        self.assertNotIn("add_subdirectory(src/dak_upgrade)", root_cmake)
        self.assertTrue((AUR / "src" / "update.c").is_file())

    def test_persistent_journal_has_fixed_wire_contract_and_crc32c(self) -> None:
        header = (AUR / "include" / "dak" / "aur" / "update.h").read_text(encoding="utf-8")
        source = (AUR / "src" / "update.c").read_text(encoding="utf-8")
        self.assertIn("DAK_AUR_JOURNAL_V1_BYTES 64u", header)
        self.assertIn("uint8_t bytes[DAK_AUR_JOURNAL_V1_BYTES]", header)
        self.assertIn("dak_aur_journal_record_validate_v1", header)
        self.assertIn("0x82f63b78", source)
        self.assertIn("persist_journal_v1", source)

    def test_scheduler_graphics_and_memory_checks_keep_existing_owners(self) -> None:
        self.assertTrue((ROOT / "kernel" / "processor" / "scheduler.c").is_file())
        self.assertTrue((ROOT / "kernel" / "graphics" / "framebuffer_compositor.c").is_file())
        invariants = (ROOT / "kernel" / "core" / "invariants.c").read_text(encoding="utf-8")
        self.assertIn("DAK_kernel_aligned_range_valid", invariants)
        self.assertIn("DAK_kernel_ranges_overlap", invariants)
        self.assertFalse((ROOT / "src" / "dak_upgrade").exists())

    def test_win32_harness_is_opt_in_qa_and_calls_the_real_aur_state_machine(self) -> None:
        cmake = (AUR / "CMakeLists.txt").read_text(encoding="utf-8")
        harness = (AUR / "tests" / "win32_update_harness.c").read_text(encoding="utf-8")
        self.assertIn("DAK_BUILD_WIN32_UPDATE_HARNESS", cmake)
        self.assertIn("dak_aur_update user32 gdi32", cmake)
        self.assertIn("dak_aur_stage_and_arm", harness)
        self.assertIn("dak_aur_confirm_boot", harness)
        self.assertIn("dak_aur_report_boot_failure", harness)

    def test_documentation_does_not_claim_the_qa_harness_is_a_kernel_updater(self) -> None:
        docs = (ROOT / "docs" / "DAK_SOVEREIGN_2027_INTEGRATION.md").read_text(encoding="utf-8")
        self.assertIn("AUR (aur/) is the single owner", docs)
        self.assertIn("does not flash storage", docs)
        self.assertIn("not a signature or publisher-authentication mechanism", docs)


if __name__ == "__main__":
    unittest.main()
