from __future__ import annotations
import importlib.util
from pathlib import Path
import tempfile
import unittest

MODULE_PATH = Path(__file__).resolve().parents[1] / "apply_overlay.py"
spec = importlib.util.spec_from_file_location("apply_overlay", MODULE_PATH)
assert spec and spec.loader
apply_overlay = importlib.util.module_from_spec(spec)
spec.loader.exec_module(apply_overlay)


class OverlayInstallerTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.overlay = self.root / "overlay"
        self.repo = self.root / "repo"
        self.overlay.mkdir()
        self.repo.mkdir()

    def tearDown(self) -> None:
        self.temp.cleanup()

    def make_layout(self, existing: bool = False) -> None:
        for relative in apply_overlay.OVERLAY_FILES:
            source = self.overlay / relative
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_text(f"overlay:{relative}\n", encoding="utf-8")
            if existing or relative in apply_overlay.REPLACED_BASE_BLOBS:
                target = self.repo / relative
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_text(f"original:{relative}\n", encoding="utf-8")

    def test_collects_expected_new_and_replacement_files(self) -> None:
        self.make_layout()
        changes = apply_overlay.collect_changes(self.overlay, self.repo)
        self.assertEqual(len(changes), len(apply_overlay.OVERLAY_FILES))
        replacements = {path for path, _, old in changes if old is not None}
        self.assertEqual(replacements, set(apply_overlay.REPLACED_BASE_BLOBS))

    def test_refuses_to_overwrite_untracked_new_file(self) -> None:
        self.make_layout()
        extra = "ecosystem-calibration.v1.json"
        (self.repo / extra).write_text("locally authored\n", encoding="utf-8")
        with self.assertRaisesRegex(apply_overlay.ApplyError, "already exists with different content"):
            apply_overlay.collect_changes(self.overlay, self.repo)

    def test_apply_writes_files_and_backs_up_replacements(self) -> None:
        self.make_layout()
        changes = apply_overlay.collect_changes(self.overlay, self.repo)
        backup = self.root / "backup"
        apply_overlay.apply_changes(self.repo, changes, backup)
        for relative in apply_overlay.OVERLAY_FILES:
            self.assertEqual((self.repo / relative).read_text(encoding="utf-8"),
                             f"overlay:{relative}\n")
        for relative in apply_overlay.REPLACED_BASE_BLOBS:
            self.assertEqual((backup / relative).read_text(encoding="utf-8"),
                             f"original:{relative}\n")


if __name__ == "__main__":
    unittest.main()
