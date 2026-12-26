from __future__ import annotations

import json
import subprocess
import tempfile
import unittest
from pathlib import Path

from dak import repository_sync as sync


class RepositorySyncTests(unittest.TestCase):
    def make_git_repo(self, root: Path) -> Path:
        work = root / "work"
        work.mkdir()
        subprocess.run(["git", "init", "-b", "main", str(work)], check=True, capture_output=True)
        subprocess.run(["git", "-C", str(work), "config", "user.name", "DAK Test"], check=True)
        subprocess.run(["git", "-C", str(work), "config", "user.email", "dak-test@example.invalid"], check=True)
        for index in range(3):
            (work / "state.txt").write_text(f"revision {index}\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(work), "add", "state.txt"], check=True)
            subprocess.run(
                ["git", "-C", str(work), "commit", "-m", f"revision {index}"],
                check=True,
                capture_output=True,
            )
        subprocess.run(["git", "-C", str(work), "branch", "feature/live-sync"], check=True)
        return work / ".git"

    def test_revision_record_indexes_tip_and_reachable_history(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            git_dir = self.make_git_repo(Path(temporary))
            record = sync.build_revision_record(
                git_dir,
                ref="refs/heads/feature/live-sync",
                name="feature/live-sync",
                kind="branch",
            )
        self.assertEqual(record["kind"], "branch")
        self.assertEqual(record["name"], "feature/live-sync")
        self.assertEqual(record["commit_count_reachable"], 3)
        self.assertEqual(len(record["history"]), 3)
        self.assertTrue(sync._SHA_RE.fullmatch(record["sha"]))
        self.assertEqual(record["execution_status"], "indexed_not_executed")

    def test_pull_request_validation_keeps_only_open_head_metadata(self) -> None:
        payload = {
            "number": 42,
            "state": "open",
            "title": "Add a feature",
            "html_url": "https://github.com/Ivan-VHS/DAK/pull/42",
            "draft": True,
            "updated_at": "2026-12-26T10:00:00Z",
            "head": {
                "sha": "a" * 40,
                "ref": "feature/example",
                "repo": {"full_name": "Ivan-VHS/DAK"},
            },
            "base": {"ref": "main"},
        }
        result = sync.validate_pull_request(payload)
        self.assertEqual(result["number"], 42)
        self.assertTrue(result["draft"])
        self.assertEqual(result["head_sha"], "a" * 40)
        self.assertEqual(result["head_repository"], "Ivan-VHS/DAK")

    def test_closed_pull_request_is_rejected(self) -> None:
        with self.assertRaises(sync.SyncError):
            sync.validate_pull_request(
                {"number": 7, "state": "closed", "head": {}, "base": {}}
            )

    def test_invalid_commit_sha_is_rejected(self) -> None:
        with self.assertRaises(sync.SyncError):
            sync.validate_pull_request(
                {
                    "number": 7,
                    "state": "open",
                    "head": {"sha": "not-a-sha", "ref": "feature/x"},
                    "base": {"ref": "main"},
                }
            )

    def test_catalog_reports_branches_and_prs_without_claiming_activation(self) -> None:
        branches = [
            {"name": "main", "sha": "1" * 40, "history": [], "kind": "branch"},
            {"name": "feature/x", "sha": "2" * 40, "history": [], "kind": "branch"},
        ]
        prs = [{"number": 11, "sha": "3" * 40, "history": [], "kind": "pull_request"}]
        catalog = sync.assemble_catalog(
            branches=branches,
            pull_requests=prs,
            commit_objects_reachable=9,
        )
        self.assertEqual(catalog["counts"]["branches"], 2)
        self.assertEqual(catalog["counts"]["open_pull_requests"], 1)
        self.assertEqual(catalog["counts"]["unique_reachable_commits"], 9)
        self.assertEqual(catalog["stable_candidate"]["sha"], "1" * 40)
        self.assertFalse(catalog["safety"]["repository_code_executed"])
        self.assertEqual(catalog["activation"]["status"], "not_connected")

    def test_catalog_write_is_atomic_and_parseable(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            catalog = {
                "schema": sync.SCHEMA,
                "schema_version": 1,
                "synced_at": "2026-12-26T00:00:00+00:00",
                "note": "DAK — live sync",
            }
            path = sync.write_catalog(directory, catalog)
            self.assertEqual(json.loads(path.read_text(encoding="utf-8")), catalog)
            self.assertFalse(list(directory.glob(".catalog-*.tmp")))

    def test_concurrent_sync_lock_fails_closed_and_releases_after_exit(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            with sync.sync_lock(directory):
                with self.assertRaises(sync.SyncError):
                    with sync.sync_lock(directory):
                        pass
            # The persistent lock file is safe: the kernel releases flock on
            # process exit, and later sync runs can acquire it again.
            with sync.sync_lock(directory):
                pass
            self.assertTrue((directory / "sync.lock").exists())


if __name__ == "__main__":
    unittest.main()
