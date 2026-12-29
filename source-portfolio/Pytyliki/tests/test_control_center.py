"""Headless tests for the native Workbench Control Center adapter."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "desktop"))

from control_center import (  # noqa: E402
    _catalog_root,
    _fallback_path_check,
    _load_catalog,
    _repository_root,
)


class ControlCenterAdapterTests(unittest.TestCase):
    def test_catalog_has_expected_product_identity(self) -> None:
        self.assertEqual(_catalog_root([ROOT]), ROOT)
        self.assertEqual(_repository_root([ROOT]), ROOT)
        catalog = _load_catalog(_catalog_root([ROOT]))
        self.assertEqual(catalog["schema"], "ivhs.control-center.v1")
        self.assertEqual(catalog["repo"], "Ivan-VHS/Pytyliki")
        self.assertTrue(catalog["groups"])

    def test_portable_extraction_is_not_mistaken_for_a_checkout(self) -> None:
        self.assertIsNone(_repository_root([ROOT / "control-center"]))

    def test_relative_paths_are_accepted(self) -> None:
        for path in (
            "src/workbench_cli.c",
            "control-center/catalog.json",
            ".github/workflows/desktop-build.yml",
            "docs/Українська.md",
        ):
            with self.subTest(path=path):
                _fallback_path_check(path)

    def test_dangerous_paths_are_rejected(self) -> None:
        for path in (
            "",
            "../outside.txt",
            "src/../outside.txt",
            "./src/workbench_cli.c",
            "src//workbench_cli.c",
            "/etc/passwd",
            "C:/Windows/system.ini",
            "\\\\server\\share",
            "src\\workbench_cli.c",
            "src/file:name.c",
            "src/file\nname.c",
        ):
            with self.subTest(path=path):
                with self.assertRaises(ValueError):
                    _fallback_path_check(path)

    def test_oversized_paths_are_rejected(self) -> None:
        with self.assertRaises(ValueError):
            _fallback_path_check("a" * 4097)


if __name__ == "__main__":
    unittest.main()
