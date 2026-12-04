from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from dakos.desktop.application_forge import (
    ScaffoldMaterializationError,
    materialize_scaffold,
)


def scaffold_with(*items: tuple[str, str]) -> dict:
    files = []
    for path, text in items:
        encoded = text.encode("utf-8")
        files.append({
            "path": path,
            "content": text,
            "sha256": hashlib.sha256(encoded).hexdigest(),
        })
    return {
        "schema": "reaper.application-forge.scaffold.v1",
        "project_id": "sample-project",
        "files": files,
    }


class ScaffoldMaterializationTests(unittest.TestCase):
    def test_write_requires_explicit_approval(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaisesRegex(ScaffoldMaterializationError, "explicit"):
                materialize_scaffold(
                    scaffold_with(("README.md", "hello")),
                    folder,
                    workspace_name="sample",
                )
            self.assertEqual(list(Path(folder).iterdir()), [])

    def test_scaffold_is_staged_verified_and_published_as_a_new_directory(self):
        with tempfile.TemporaryDirectory() as folder:
            existing = Path(folder) / "sample-existing"
            existing.mkdir()
            marker = existing / "keep.txt"
            marker.write_text("do not overwrite", encoding="utf-8")
            result = materialize_scaffold(
                scaffold_with(
                    ("README.md", "# Sample\n"),
                    ("docs/requirements.md", "requirements\n"),
                    ("tests/test_sample.py", "assert True\n"),
                ),
                folder,
                workspace_name="sample",
                approved=True,
            )
            workspace = Path(result["workspace_path"])
            self.assertTrue(workspace.is_dir())
            self.assertEqual(result["schema"], "dakos.application-forge.materialization.v1")
            self.assertEqual(result["file_count"], 3)
            self.assertEqual((workspace / "README.md").read_text(encoding="utf-8"), "# Sample\n")
            self.assertEqual(
                (workspace / "docs" / "requirements.md").read_text(encoding="utf-8"),
                "requirements\n",
            )
            self.assertEqual(marker.read_text(encoding="utf-8"), "do not overwrite")
            self.assertFalse(result["generated_code_executed"])
            self.assertFalse(result["existing_workspace_overwritten"])
            self.assertEqual(result["publish_mode"], "staged-and-atomically-renamed")

    def test_path_traversal_absolute_paths_and_windows_paths_are_rejected(self):
        for unsafe in ("../escape.txt", "/absolute.txt", "C:/escape.txt", "folder\\escape.txt", "folder//file.txt"):
            with self.subTest(path=unsafe), tempfile.TemporaryDirectory() as folder:
                with self.assertRaises(ScaffoldMaterializationError):
                    materialize_scaffold(
                        scaffold_with((unsafe, "bad")),
                        folder,
                        workspace_name="sample",
                        approved=True,
                    )
                self.assertEqual(list(Path(folder).iterdir()), [])

    def test_duplicate_paths_and_hash_mismatch_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            duplicate = scaffold_with(("README.md", "one"), ("README.md", "two"))
            with self.assertRaisesRegex(ScaffoldMaterializationError, "duplicate"):
                materialize_scaffold(duplicate, folder, workspace_name="sample", approved=True)
            mismatch = scaffold_with(("README.md", "one"))
            mismatch["files"][0]["sha256"] = "0" * 64
            with self.assertRaisesRegex(ScaffoldMaterializationError, "SHA-256"):
                materialize_scaffold(mismatch, folder, workspace_name="sample", approved=True)
            self.assertEqual(list(Path(folder).iterdir()), [])

    def test_invalid_workspace_name_and_non_scaffold_payload_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            valid = scaffold_with(("README.md", "hello"))
            for name in ("../escape", "a/b", "", ".."):
                with self.subTest(name=name), self.assertRaises(ScaffoldMaterializationError):
                    materialize_scaffold(valid, folder, workspace_name=name, approved=True)
            with self.assertRaisesRegex(ScaffoldMaterializationError, "only a Reaper"):
                materialize_scaffold({"schema": "other"}, folder, workspace_name="sample", approved=True)
            self.assertEqual(list(Path(folder).iterdir()), [])


if __name__ == "__main__":
    unittest.main()
