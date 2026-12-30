from __future__ import annotations

import importlib.util
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

MODULE_PATH = Path(__file__).parents[1] / "native" / "security" / "dak-agent-workbench.py"
SPEC = importlib.util.spec_from_file_location("dak_agent_workbench", MODULE_PATH)
assert SPEC is not None and SPEC.loader is not None
workbench = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(workbench)


def valid_manifest() -> dict:
    return {
        "schema": "dak.agent-task.v1",
        "task_id": "refactor-check",
        "description": "Run a task in a disposable workspace.",
        "inputs": ["src", "tests"],
        "command": ["python3", "-m", "tool", "--fix"],
        "checks": [
            {"name": "unit", "command": ["python3", "-m", "unittest", "discover"]},
            {"name": "lint", "command": ["python3", "-m", "ruff", "check", "."]},
        ],
        "limits": {"wall_seconds": 120, "cpu_seconds": 60},
    }


class ManifestTests(unittest.TestCase):
    def test_accepts_valid_manifest_and_fills_safe_defaults(self):
        result = workbench.validate_manifest(valid_manifest())
        self.assertEqual(result["schema"], "dak.agent-task.v1")
        self.assertEqual(result["limits"]["memory_mib"], 2048)
        self.assertEqual(len(result["checks"]), 2)

    def test_rejects_path_traversal_absolute_and_overlapping_inputs(self):
        for inputs in (["../outside"], ["/etc/passwd"], ["src", "src/private.py"]):
            with self.subTest(inputs=inputs):
                document = valid_manifest()
                document["inputs"] = inputs
                with self.assertRaises(workbench.WorkbenchError):
                    workbench.validate_manifest(document)

    def test_rejects_shell_string_and_unknown_fields(self):
        document = valid_manifest()
        document["command"] = "python3 -m pytest"
        with self.assertRaises(workbench.WorkbenchError):
            workbench.validate_manifest(document)
        document = valid_manifest()
        document["network"] = True
        with self.assertRaises(workbench.WorkbenchError):
            workbench.validate_manifest(document)

    def test_rejects_missing_evaluation_and_unbounded_limits(self):
        document = valid_manifest()
        document["checks"] = []
        with self.assertRaises(workbench.WorkbenchError):
            workbench.validate_manifest(document)
        document = valid_manifest()
        document["limits"] = {"memory_mib": 999999}
        with self.assertRaises(workbench.WorkbenchError):
            workbench.validate_manifest(document)

    def test_rejects_cpu_budget_larger_than_wall_budget(self):
        document = valid_manifest()
        document["limits"] = {"wall_seconds": 10, "cpu_seconds": 11}
        with self.assertRaises(workbench.WorkbenchError):
            workbench.validate_manifest(document)


class WorkspaceTests(unittest.TestCase):
    def test_copies_only_allowlisted_inputs(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            proposal = root / "proposal"
            (source / "src").mkdir(parents=True)
            (source / "tests").mkdir()
            (source / ".git").mkdir()
            (source / "src" / "app.py").write_text("original", encoding="utf-8")
            (source / "tests" / "test_app.py").write_text("pass", encoding="utf-8")
            (source / ".git" / "config").write_text("private", encoding="utf-8")
            (source / ".env").write_text("secret", encoding="utf-8")
            stats = workbench.prepare_workspace(source, proposal, ["src", "tests"])
            self.assertTrue((proposal / "src" / "app.py").is_file())
            self.assertFalse((proposal / ".git").exists())
            self.assertFalse((proposal / ".env").exists())
            self.assertEqual(stats["entries"], 4)

    def test_rejects_symlinks_inside_input_tree(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            proposal = root / "proposal"
            source.mkdir()
            outside = root / "outside.txt"
            outside.write_text("not allowed", encoding="utf-8")
            (source / "link.txt").symlink_to(outside)
            with self.assertRaises(workbench.WorkbenchError):
                workbench.prepare_workspace(source, proposal, ["link.txt"])

    def test_rejects_credentials_in_nested_input_tree(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            proposal = root / "proposal"
            (source / "src").mkdir(parents=True)
            (source / "src" / "id_rsa").write_text("private key", encoding="utf-8")
            with self.assertRaises(workbench.WorkbenchError):
                workbench.prepare_workspace(source, proposal, ["src"])


class RunTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.root = Path(self.temporary.name)
        self.source = self.root / "source"
        self.runs = self.root / "runs"
        self.sandbox = self.root / "dak-sandbox.py"
        self.sandbox.write_text("# mocked by subprocess.run in tests\n", encoding="utf-8")
        (self.source / "src").mkdir(parents=True)
        (self.source / "tests").mkdir()
        (self.source / "src" / "app.py").write_text("original\n", encoding="utf-8")
        (self.source / "tests" / "test_app.py").write_text("assert True\n", encoding="utf-8")
        self.manifest = workbench.validate_manifest(valid_manifest())

    def tearDown(self):
        self.temporary.cleanup()

    def test_passed_run_keeps_proposal_separate_and_evaluates_read_only(self):
        calls: list[list[str]] = []

        def fake_run(argv, **kwargs):
            calls.append(argv)
            if len(calls) == 1:
                workspace = Path(argv[argv.index("--workspace") + 1])
                (workspace / "src" / "app.py").write_text("proposed\n", encoding="utf-8")
            return subprocess.CompletedProcess(argv, 0)

        with patch.object(workbench.subprocess, "run", side_effect=fake_run):
            code, run_dir, report = workbench.run_task(self.manifest, self.source, self.runs, self.sandbox)

        self.assertEqual(code, 0)
        self.assertEqual(report["status"], "passed")
        self.assertEqual(len(calls), 3)
        self.assertNotIn("--read-only", calls[0])
        self.assertIn("--read-only", calls[1])
        self.assertIn("--read-only", calls[2])
        self.assertEqual((self.source / "src" / "app.py").read_text(encoding="utf-8"), "original\n")
        self.assertEqual((run_dir / "workspace" / "src" / "app.py").read_text(encoding="utf-8"), "proposed\n")
        self.assertTrue((run_dir / "report.json").is_file())
        self.assertEqual(len(report["outputs"]), 2)
        self.assertFalse(report["execution"]["source_workspace_modified"])

    def test_failed_task_skips_evaluations(self):
        with patch.object(workbench.subprocess, "run", return_value=subprocess.CompletedProcess([], 7)) as runner:
            code, _, report = workbench.run_task(self.manifest, self.source, self.runs, self.sandbox)
        self.assertEqual(code, 1)
        self.assertEqual(report["status"], "failed")
        self.assertEqual(report["task"]["exit_code"], 7)
        self.assertEqual(report["checks"], [])
        self.assertEqual(runner.call_count, 1)

    def test_failed_evaluation_fails_run_and_stops_later_checks(self):
        results = [subprocess.CompletedProcess([], 0), subprocess.CompletedProcess([], 4)]
        with patch.object(workbench.subprocess, "run", side_effect=results) as runner:
            code, _, report = workbench.run_task(self.manifest, self.source, self.runs, self.sandbox)
        self.assertEqual(code, 1)
        self.assertEqual(report["status"], "failed")
        self.assertEqual(len(report["checks"]), 1)
        self.assertFalse(report["checks"][0]["passed"])
        self.assertEqual(runner.call_count, 2)

    def test_rejects_nested_runs_directory(self):
        with self.assertRaises(workbench.WorkbenchError):
            workbench.run_task(self.manifest, self.source, self.source / "agent-runs", self.sandbox)


if __name__ == "__main__":
    unittest.main()
