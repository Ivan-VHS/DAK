from __future__ import annotations

import hashlib
import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from dakos.desktop.application_forge import (
    ScaffoldMaterializationError,
    materialize_scaffold,
    scan_workspace,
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


class WorkspaceEvidenceScannerTests(unittest.TestCase):
    def _git_workspace(self, root: Path) -> str:
        if not shutil.which("git"):
            self.skipTest("git executable is unavailable")
        subprocess.run(["git", "-C", str(root), "init", "-q"], check=True, shell=False)
        subprocess.run(["git", "-C", str(root), "config", "user.name", "DAK Tests"], check=True, shell=False)
        subprocess.run(["git", "-C", str(root), "config", "user.email", "dak-tests@example.invalid"], check=True, shell=False)
        (root / "README.md").write_text("Workspace fixture\n", encoding="utf-8")
        subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True, shell=False)
        subprocess.run(
            ["git", "-C", str(root), "commit", "-q", "-m", "fixture"],
            check=True,
            shell=False,
        )
        return subprocess.run(
            ["git", "-C", str(root), "rev-parse", "--verify", "HEAD"],
            check=True, capture_output=True, text=True, shell=False,
        ).stdout.strip()

    def test_scanner_recomputes_hashes_and_reads_current_commit_evidence(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            head = self._git_workspace(root)
            source = root / "src" / "feature.py"
            source.parent.mkdir()
            source.write_text("def generated_feature():\n    return 42\n", encoding="utf-8")
            tests = root / "tests" / "test_feature.py"
            tests.parent.mkdir()
            tests.write_text("assert True\n", encoding="utf-8")
            docs = root / "docs" / "feature.md"
            docs.parent.mkdir()
            docs.write_text("# Feature\n", encoding="utf-8")
            contract = root / "schemas" / "feature.json"
            contract.parent.mkdir()
            contract.write_text('{"schema":"feature.v1"}\n', encoding="utf-8")
            evidence = root / ".reaper" / "application-forge-evidence.json"
            evidence.parent.mkdir()
            evidence.write_text(json.dumps({
                "schema": "reaper.application-forge.evidence.v1",
                "version": 1,
                "artifacts": [
                    {"path": "src/feature.py", "kind": "source", "requirement_ids": ["gimp.cap-01"]},
                    {"path": "tests/test_feature.py", "kind": "test", "requirement_ids": ["gimp.cap-01"]},
                    {"path": "docs/feature.md", "kind": "docs", "requirement_ids": ["gimp.cap-01"]},
                    {"path": "schemas/feature.json", "kind": "contract", "requirement_ids": ["gimp.cap-01"]}
                ],
                "checks": [
                    {"id": "linux-tests", "kind": "test", "outcome": "passed", "commit_sha": head,
                     "targets": ["linux-x86_64"], "requirement_ids": ["gimp.cap-01"]}
                ]
            }), encoding="utf-8")
            result = scan_workspace(root)
            inventory = result["inventory"]
            self.assertEqual(inventory["head_commit"], head)
            self.assertEqual(len(inventory["artifacts"]), 4)
            self.assertEqual(len(inventory["checks"]), 1)
            expected = hashlib.sha256(source.read_bytes()).hexdigest()
            source_row = next(item for item in inventory["artifacts"] if item["path"] == "src/feature.py")
            self.assertEqual(source_row["sha256"], expected)
            self.assertEqual(source_row["requirement_ids"], ["gimp.cap-01"])
            self.assertEqual(result["trust_level"], "locally-hashed-artifacts-caller-reported-checks")
            self.assertIn("no signed CI attestation", " ".join(result["warnings"]))

    def test_missing_evidence_map_returns_empty_inventory_not_fake_evidence(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            head = self._git_workspace(root)
            result = scan_workspace(root)
            self.assertFalse(result["manifest_present"])
            self.assertEqual(result["inventory"]["head_commit"], head)
            self.assertEqual(result["inventory"]["artifacts"], [])
            self.assertEqual(result["inventory"]["checks"], [])

    def test_scanner_rejects_traversal_symlinks_and_malformed_kinds(self):
        cases = [
            {"path": "../outside", "kind": "source", "requirement_ids": ["req"]},
            {"path": "src/link.py", "kind": "source", "requirement_ids": ["req"]},
            {"path": "src/file.py", "kind": [], "requirement_ids": ["req"]},
        ]
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            self._git_workspace(root)
            (root / "outside.py").write_text("outside\n", encoding="utf-8")
            (root / "src").mkdir()
            (root / "src" / "file.py").write_text("safe\n", encoding="utf-8")
            try:
                (root / "src" / "link.py").symlink_to(root / "src" / "file.py")
            except (OSError, NotImplementedError):
                pass
            evidence = root / ".reaper" / "application-forge-evidence.json"
            evidence.parent.mkdir()
            for case in cases:
                evidence.write_text(json.dumps({
                    "schema": "reaper.application-forge.evidence.v1", "version": 1,
                    "artifacts": [case], "checks": []
                }), encoding="utf-8")
                with self.subTest(case=case), self.assertRaises(ScaffoldMaterializationError):
                    scan_workspace(root)


if __name__ == "__main__":
    unittest.main()
