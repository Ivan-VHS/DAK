from __future__ import annotations

import json
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

from dak.moontreach import (
    MoonTreachError,
    analyze_change_set,
    analyze_snapshot,
    build_merge_waves,
    evaluate_pull_request,
    write_report,
)


def policy() -> dict:
    return {
        "schema": "dak.moontreach.policy.v1",
        "version": 1,
        "repository": "Ivan-VHS/DAK",
        "base_branch": "main",
        "required_checks": ["DAK CI", "DAK Verify"],
        "required_reviewers": ["copilot-pull-request-reviewer[bot]"],
        "max_parallel_merges": 3,
        "baseline_tests": ["tests/test_manifest.py"],
        "full_suite_tests": ["cmake --build build --parallel", "ctest --test-dir build --output-on-failure"],
        "release_requirements": {
            "signature_verified": True,
            "provenance_verified": True,
            "target_profile_verified": True,
            "qemu_boot_passed": True,
            "rollback_test_passed": True,
        },
        "components": [
            {"id": "boot", "paths": ["boot/**", "dakboot/**"], "criticality": 5, "priority": 10,
             "depends_on": [], "tests": ["tests/test_boot.py"], "full_suite": True},
            {"id": "kernel", "paths": ["kernel/**", "native/kernel/**", "include/dak/kernel/**"],
             "criticality": 5, "priority": 9, "depends_on": ["boot"],
             "tests": ["tests/test_kernel_invariants.c"], "full_suite": True},
            {"id": "desktop", "paths": ["desktop/**", "mora/**"], "criticality": 2, "priority": 3,
             "depends_on": ["runtime", "kernel"], "tests": ["tests/test_mora.py"], "full_suite": False},
            {"id": "runtime", "paths": ["python/dak/**", "runtime/**"], "criticality": 3, "priority": 5,
             "depends_on": [], "tests": ["tests/test_runtime.py"], "full_suite": False},
        ],
    }


def sha(character: str) -> str:
    return character * 40


def snapshot_pr(number: int, path: str = "mora/window.py") -> dict:
    head = sha(str((number % 9) + 1))
    return {
        "number": number, "title": f"Change {number}",
        "url": f"https://github.com/Ivan-VHS/DAK/pull/{number}",
        "state": "open", "draft": False, "head_repository": "Ivan-VHS/DAK",
        "base_branch": "main", "head_sha": head, "verified_head_sha": head,
        "mergeable": True, "mergeable_state": "clean",
        "changed_files": [{"filename": path}],
        "checks": [
            {"name": name, "head_sha": head, "status": "completed", "conclusion": "success"}
            for name in ("DAK CI", "DAK Verify")
        ],
        "reviews": [{
            "login": "copilot-pull-request-reviewer[bot]", "state": "APPROVED",
            "commit_id": head, "submitted_at": "2026-12-26T12:00:00Z",
        }],
        "unresolved_review_threads": 0, "depends_on_prs": [],
    }


def snapshot(prs: list[dict] | None = None, evidence: dict | None = None) -> dict:
    return {
        "schema": "dak.moontreach.snapshot.v1", "version": 1,
        "repository": "Ivan-VHS/DAK", "generated_at": "2026-12-26T12:00:00Z",
        "main_sha": sha("a"), "pull_requests": prs or [], "release_evidence": evidence,
    }


class MoonTreachTests(unittest.TestCase):
    def test_path_dependency_closure_selects_dependents(self) -> None:
        result = analyze_change_set([{"filename": "python/dak/runtime/scheduler.py"}], policy())
        self.assertEqual(result["direct_components"], ["runtime"])
        self.assertEqual(result["affected_components"], ["desktop", "runtime"])
        self.assertIn("tests/test_runtime.py", result["selected_tests"])
        self.assertIn("tests/test_mora.py", result["selected_tests"])

    def test_kernel_change_requires_full_suite_and_critical_risk(self) -> None:
        result = analyze_change_set([{"filename": "kernel/mm/page_table.c"}], policy())
        self.assertTrue(result["full_suite_required"])
        self.assertIn("ctest --test-dir build --output-on-failure", result["selected_tests"])
        self.assertEqual(result["risk_band"], "critical")

    def test_unmapped_path_requires_full_suite(self) -> None:
        result = analyze_change_set([{"filename": "mystery/new-subsystem.c"}], policy())
        self.assertEqual(result["unmapped_files"], ["mystery/new-subsystem.c"])
        self.assertTrue(result["full_suite_required"])
        self.assertIn("cmake --build build --parallel", result["selected_tests"])

    def test_path_traversal_is_rejected(self) -> None:
        with self.assertRaises(MoonTreachError):
            analyze_change_set([{"filename": "../outside.c"}], policy())

    def test_pr_needs_exact_head_checks_and_approval(self) -> None:
        item = snapshot_pr(21)
        item["checks"][0]["head_sha"] = sha("f")
        evaluated = evaluate_pull_request(item, policy())
        self.assertFalse(evaluated["ready_for_verified_merge_conveyor"])
        self.assertTrue(any("current head SHA" in value for value in evaluated["blockers"]))

    def test_draft_and_fork_are_not_privileged_candidates(self) -> None:
        item = snapshot_pr(22)
        item["draft"] = True
        item["head_repository"] = "contributor/DAK"
        evaluated = evaluate_pull_request(item, policy())
        self.assertFalse(evaluated["ready_for_verified_merge_conveyor"])
        self.assertEqual(len(evaluated["blockers"]), 2)

    def test_conflicting_changes_are_separated(self) -> None:
        items = [
            evaluate_pull_request(snapshot_pr(1, "mora/window.py"), policy()),
            evaluate_pull_request(snapshot_pr(2, "mora/theme.py"), policy()),
            evaluate_pull_request(snapshot_pr(3, "desktop/compositor.c"), policy()),
        ]
        waves = build_merge_waves(items, policy())
        self.assertEqual(len(waves), 3)
        self.assertTrue(all(len(wave) == 1 for wave in waves))

    def test_transitive_dependency_conflict_is_separated(self) -> None:
        items = [
            evaluate_pull_request(snapshot_pr(1, "mora/window.py"), policy()),
            evaluate_pull_request(snapshot_pr(2, "kernel/mm/page_table.c"), policy()),
        ]
        waves = build_merge_waves(items, policy())
        self.assertEqual(len(waves), 2)

    def test_release_requires_signature_provenance_boot_and_rollback(self) -> None:
        report = analyze_snapshot(snapshot([snapshot_pr(1)]), policy())
        self.assertEqual(report["release_admission"]["status"], "blocked")
        self.assertFalse(report["release_admission"]["stable_update_admission"])
        self.assertTrue(any("signature" in value for value in report["release_admission"]["blockers"]))

    def test_release_evidence_must_match_current_main_sha(self) -> None:
        evidence = {
            "repository": "Ivan-VHS/DAK", "source_branch": "main", "source_sha": sha("b"),
            "artifact_sha256": "c" * 64, "signature_verified": True,
            "provenance_verified": True, "target_profile_verified": True,
            "qemu_boot_passed": True, "rollback_test_passed": True,
            "release_state": "candidate", "workflow_identity": "trusted-dak-release",
        }
        p = policy()
        p["trusted_workflow_identity"] = "trusted-dak-release"
        report = analyze_snapshot(snapshot([], evidence), p)
        self.assertFalse(report["release_admission"]["stable_update_admission"])
        self.assertTrue(any("main SHA" in value for value in report["release_admission"]["blockers"]))

    def test_good_release_evidence_is_admitted(self) -> None:
        evidence = {
            "repository": "Ivan-VHS/DAK", "source_branch": "main", "source_sha": sha("a"),
            "artifact_sha256": "c" * 64, "signature_verified": True,
            "provenance_verified": True, "target_profile_verified": True,
            "qemu_boot_passed": True, "rollback_test_passed": True,
            "release_state": "candidate", "workflow_identity": "trusted-dak-release",
        }
        p = policy()
        p["trusted_workflow_identity"] = "trusted-dak-release"
        report = analyze_snapshot(snapshot([], evidence), p)
        self.assertTrue(report["release_admission"]["stable_update_admission"])

    def test_report_write_is_atomic_and_parseable(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "nested" / "report.json"
            payload = {"schema": "dak.moontreach.report.v1", "system_seller": {"name": "MoonTreach"}}
            write_report(path, payload)
            self.assertEqual(json.loads(path.read_text(encoding="utf-8")), payload)
            self.assertEqual(list(path.parent.glob("*.tmp")), [])

    @patch("dak.moontreach._collect_unresolved_threads", return_value=0)
    @patch("dak.moontreach._github_list")
    @patch("dak.moontreach._github_request_json")
    def test_live_collector_binds_reviews_and_checks_to_exact_head(
        self, request_json, list_json, unresolved_threads
    ) -> None:
        head = sha("7")
        request_json.side_effect = [
            {"commit": {"sha": sha("a")}},
            {
                "number": 5,
                "title": "Mora window improvement",
                "html_url": "https://github.com/Ivan-VHS/DAK/pull/5",
                "state": "open",
                "draft": False,
                "head": {"sha": head, "repo": {"full_name": "Ivan-VHS/DAK"}},
                "base": {"ref": "main"},
                "mergeable": True,
                "mergeable_state": "clean",
            },
        ]

        def list_side_effect(path, **kwargs):
            if "/pulls?state=open" in path:
                return [{
                    "number": 5,
                    "head": {"sha": head, "repo": {"full_name": "Ivan-VHS/DAK"}},
                    "base": {"ref": "main"},
                }]
            if path.endswith("/pulls/5/files"):
                return [{"filename": "mora/window.py", "status": "modified"}]
            if path.endswith("/check-runs"):
                return [
                    {"name": "DAK CI", "app": {"id": 1}, "completed_at": "2026-12-26T10:00:00Z",
                     "status": "completed", "conclusion": "failure"},
                    {"name": "DAK CI", "app": {"id": 1}, "completed_at": "2026-12-26T11:00:00Z",
                     "status": "completed", "conclusion": "success"},
                    {"name": "DAK Verify", "app": {"id": 2}, "completed_at": "2026-12-26T11:00:00Z",
                     "status": "completed", "conclusion": "success"},
                ]
            if path.endswith("/statuses"):
                return [
                    {"context": "legacy", "updated_at": "2026-12-26T10:00:00Z", "state": "failure"},
                    {"context": "legacy", "updated_at": "2026-12-26T11:00:00Z", "state": "success"},
                ]
            if path.endswith("/reviews"):
                return [{
                    "user": {"login": "copilot-pull-request-reviewer[bot]"},
                    "state": "APPROVED", "commit_id": head,
                    "submitted_at": "2026-12-26T11:00:00Z",
                }]
            raise AssertionError(f"Unexpected GitHub list endpoint: {path}")

        list_json.side_effect = list_side_effect
        collected = __import__("dak.moontreach", fromlist=["collect_live_snapshot"]).collect_live_snapshot(
            policy(), token="read-only-test-token"
        )
        self.assertEqual(collected["main_sha"], sha("a"))
        self.assertEqual(len(collected["pull_requests"]), 1)
        pr = collected["pull_requests"][0]
        self.assertEqual(pr["head_sha"], head)
        self.assertEqual(pr["verified_head_sha"], head)
        self.assertEqual(pr["unresolved_review_threads"], 0)
        evaluated = evaluate_pull_request(pr, policy())
        self.assertTrue(evaluated["ready_for_verified_merge_conveyor"])
        unresolved_threads.assert_called_once()

    def test_snapshot_repository_must_match_policy(self) -> None:
        value = snapshot()
        value["repository"] = "attacker/DAK"
        with self.assertRaises(MoonTreachError):
            analyze_snapshot(value, policy())


if __name__ == "__main__":
    unittest.main()
