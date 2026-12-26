from __future__ import annotations

import unittest
from pathlib import Path
import tempfile

from tools.dak_system_lens import build_report, validate_atlas, validate_cmake_contract


class SystemLensContractTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "docs").mkdir()
        (self.root / "docs" / "overview.md").write_text("overview", encoding="utf-8")
        self.atlas = {
            "schema": "project-atlas.v1",
            "version": 1,
            "repository": {
                "name": "DAK", "full_name": "Ivan-VHS/DAK",
                "kind": "Operating-system integration host",
                "subtitle": "Boot / Kernel / DABI64 / Mora",
            },
            "summary": "A connected operating-system project.",
            "flow": [{"label": "Kernel", "detail": "Privileged core."}],
            "modules": [{"id": "kernel", "path": "docs/overview.md"}],
            "sources": [{"path": "docs/overview.md"}],
            "verification": [{"label": "Tests", "command": "python -m unittest"}],
            "boundaries": [{"title": "Authority", "detail": "Capabilities are explicit."}],
            "ecosystem": [{"name": "Reaper", "full_name": "Ivan-VHS/Reaper", "role": "Language."}],
        }

    def tearDown(self):
        self.temp.cleanup()

    def test_valid_atlas_resolves_its_references(self):
        self.assertEqual(validate_atlas(self.atlas, self.root), [])

    def test_path_traversal_is_rejected(self):
        self.atlas["modules"][0]["path"] = "../outside.md"
        self.assertTrue(any("unsafe or invalid path" in e for e in validate_atlas(self.atlas, self.root)))

    def test_missing_reference_is_rejected(self):
        self.atlas["sources"][0]["path"] = "docs/missing.md"
        self.assertTrue(any("missing path" in e for e in validate_atlas(self.atlas, self.root)))

    def test_duplicate_module_ids_are_rejected(self):
        self.atlas["modules"].append(dict(self.atlas["modules"][0]))
        self.assertTrue(any("duplicate module id" in e for e in validate_atlas(self.atlas, self.root)))

    def test_wrong_product_identity_is_rejected(self):
        self.atlas["repository"]["name"] = "Duck"
        self.assertTrue(any("repository.name must be DAK" in e for e in validate_atlas(self.atlas, self.root)))

    def test_cmake_accepts_explicit_c11_contract(self):
        cmake = """
        project(DAK LANGUAGES C)
        add_library(dak_core STATIC core.c)
        set(CMAKE_C_STANDARD 11)
        set(CMAKE_C_STANDARD_REQUIRED ON)
        set(CMAKE_C_EXTENSIONS OFF)
        """
        self.assertEqual(validate_cmake_contract(cmake), [])

    def test_cmake_rejects_implicit_language_defaults(self):
        self.assertGreaterEqual(len(validate_cmake_contract("project(DAK LANGUAGES C)")), 4)

    def test_live_repository_audit_has_no_failures(self):
        report = build_report()
        self.assertEqual(report["summary"]["fail"], 0, report)


if __name__ == "__main__":
    unittest.main()
