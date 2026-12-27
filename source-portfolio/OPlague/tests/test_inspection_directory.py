from __future__ import annotations

from pathlib import Path
import tempfile
import unittest

from tools.inspection_batch import (
    BatchInspectionBudget,
    discover_package_files,
    inspect_directory,
)


class DirectoryInspectionTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        (self.root / "z-last.zip").write_bytes(b"zip")
        (self.root / "a-first.inf").write_bytes(b"inf")
        (self.root / "notes.txt").write_text("not a package", encoding="utf-8")
        nested = self.root / "nested"
        nested.mkdir()
        (nested / "middle.INF").write_bytes(b"nested")

    def tearDown(self):
        self.temp.cleanup()

    def test_discovery_is_sorted_case_insensitive_and_ignores_other_files(self):
        result = discover_package_files(self.root)
        relative = [item.relative_to(self.root).as_posix() for item in result]
        self.assertEqual(relative, ["a-first.inf", "nested/middle.INF", "z-last.zip"])

    def test_directory_inspection_uses_batch_preflight_and_sorted_order(self):
        seen = []
        reports = inspect_directory(
            self.root,
            lambda path: seen.append(Path(path).name) or {"file": Path(path).name},
        )
        self.assertEqual(seen, ["a-first.inf", "middle.INF", "z-last.zip"])
        self.assertEqual([item["file"] for item in reports], seen)

    def test_package_limit_is_enforced_during_discovery(self):
        with self.assertRaisesRegex(ValueError, "more than 2"):
            discover_package_files(self.root, max_packages=2)

    def test_max_depth_bounds_recursion(self):
        result = discover_package_files(self.root, max_depth=0)
        self.assertEqual(
            [item.name for item in result],
            ["a-first.inf", "z-last.zip"],
        )

    def test_symlink_directories_are_rejected(self):
        link = self.root / "linked"
        try:
            link.symlink_to(self.root / "nested", target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("directory symlinks are unavailable")
        with self.assertRaisesRegex(ValueError, "symbolic-link directory"):
            discover_package_files(self.root)

    def test_empty_directory_fails_closed(self):
        empty = self.root / "empty"
        empty.mkdir()
        with self.assertRaisesRegex(ValueError, "no .inf or .zip"):
            discover_package_files(empty)


if __name__ == "__main__":
    unittest.main()
