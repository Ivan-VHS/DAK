from __future__ import annotations

import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HARNESS = ROOT / "src" / "dak_upgrade"


class DAKUpgradeHarnessIntegrationTests(unittest.TestCase):
    def test_c17_harness_is_part_of_the_root_build(self) -> None:
        root_cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        harness_cmake = (HARNESS / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("add_subdirectory(src/dak_upgrade)", root_cmake)
        self.assertIn("C_STANDARD 17", harness_cmake)
        self.assertIn("add_library(dak_upgrade STATIC", harness_cmake)

    def test_win32_target_is_optional_and_links_only_system_libraries(self) -> None:
        harness_cmake = (HARNESS / "CMakeLists.txt").read_text(encoding="utf-8")
        self.assertIn("if(WIN32)", harness_cmake)
        self.assertIn("dak_win32_harness WIN32 dak_win32_harness.c", harness_cmake)
        self.assertIn("dak_upgrade user32 gdi32", harness_cmake)

    def test_epoch_contract_has_crc32c_and_explicit_undo(self) -> None:
        rollback = (HARNESS / "dak_rollback.c").read_text(encoding="utf-8")
        self.assertIn("0x82f63b78", rollback)
        self.assertIn("dak_rb_undo_last", rollback)
        self.assertIn("previous_sequence", rollback)

    def test_workbench_does_not_claim_a_durable_os_update_path(self) -> None:
        readme = (HARNESS / "README.md").read_text(encoding="utf-8")
        self.assertIn("not the DAK kernel update path", readme)
        self.assertIn("does not write disks", readme)
        self.assertIn("budget_us is metadata", readme)

    def test_release_tests_remain_active_without_assert(self) -> None:
        tests = (HARNESS / "tests" / "test_dak_upgrade.c").read_text(encoding="utf-8")
        self.assertIn("#define CHECK(expression)", tests)
        self.assertNotIn("assert(", tests)


if __name__ == "__main__":
    unittest.main()
