from __future__ import annotations

import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from DAK.desktop.reaper import ReaperIntegrationError, ReaperWorkbench


class ReaperWorkbenchTests(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        package = self.root / "reaper"
        package.mkdir()
        apps = package / "apps"
        apps.mkdir()
        (apps / "__init__.py").write_text("", encoding="utf-8")
        (apps / "manifest.json").write_text('{"schema":"reaper.application-suite.v1","applications":[]}', encoding="utf-8")
        (package / "apps_cli.py").write_text("def main():\n    pass\n", encoding="utf-8")
        (self.root / "pyproject.toml").write_text("[project]\nname='reaper'\n", encoding="utf-8")
        (package / "__main__.py").write_text("from .cli import main\n", encoding="utf-8")
        (package / "cli.py").write_text(
            'if arguments and arguments[0] == "typecheck":\n    pass\n',
            encoding="utf-8",
        )
        (package / "jora.py").write_text(
            'def main(argv=None):\n'
            '    if argv and argv[0] in {"audit", "repair"}:\n'
            '        return 0\n',
            encoding="utf-8",
        )
        (package / "jora_quality.py").write_text("QUALITY_ENGINE = True\n", encoding="utf-8")
        (package / "desktop.py").write_text("def main():\n    pass\n", encoding="utf-8")
        (package / "typecheck.py").write_text("def main():\n    pass\n", encoding="utf-8")
        (package / "native_compiler.py").write_text("COMPILER = True\n", encoding="utf-8")
        (package / "multisyntax.py").write_text("FRONTENDS = ('reaper', 'brainfuck')\n", encoding="utf-8")
        self.source = self.root / "example.rpr"
        self.source.write_text("emit 42\n", encoding="utf-8")
        self.workbench = ReaperWorkbench(self.root, python_executable="python-test")

    def test_inspect_reports_available_native_capabilities(self):
        result = self.workbench.inspect()
        self.assertTrue(result["available"])
        self.assertEqual(result["status"], "ready")
        self.assertEqual(result["repository"], str(self.root))
        self.assertEqual(
            result["capabilities"],
            [
                "reference_runtime", "cli", "native_studio", "static_typecheck",
                "native_aot_subset", "jora_app_factory", "jora_completeness_engine",
            ],
        )

    def test_inspect_does_not_advertise_jora_completeness_without_quality_dispatch(self):
        (self.root / "reaper" / "jora.py").write_text(
            "def main(argv=None):\n    return 0\n",
            encoding="utf-8",
        )
        self.assertNotIn("jora_completeness_engine", self.workbench.inspect()["capabilities"])

    def test_jora_audit_uses_bounded_non_shell_cli(self):
        project = self.root / "generated"
        project.mkdir()
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout='{"schema":"reaper.jora.quality-report.v1"}', stderr=""
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.jora_audit(project)
        self.assertTrue(result["ok"])
        command = run.call_args.args[0]
        self.assertEqual(command[2:6], ["reaper", "jora", "audit", "--project"])
        self.assertEqual(command[6], str(project.resolve()))
        self.assertFalse(run.call_args.kwargs["shell"])
        self.assertEqual(run.call_args.kwargs["timeout"], 120)

    def test_jora_repair_is_dry_run_unless_apply_is_explicit(self):
        project = self.root / "generated"
        project.mkdir()
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout='{"schema":"reaper.jora.repair-result.v1"}', stderr=""
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            self.workbench.jora_repair(project)
        self.assertNotIn("--apply", run.call_args.args[0])
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            self.workbench.jora_repair(project, apply=True)
        self.assertIn("--apply", run.call_args.args[0])
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_jora_bridge_rejects_a_symbolic_link_project_path(self):
        target = self.root / "generated"
        target.mkdir()
        link = self.root / "generated-link"
        try:
            link.symlink_to(target, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable")
        with self.assertRaisesRegex(ReaperIntegrationError, "symbolic links"):
            self.workbench.jora_audit(link)

    def test_inspect_does_not_advertise_jora_without_generator_and_dispatch(self):
        (self.root / "reaper" / "jora.py").unlink()
        (self.root / "reaper" / "cli.py").write_text(
            'if arguments and arguments[0] == "typecheck":\n    pass\n',
            encoding="utf-8",
        )
        self.assertNotIn("jora_app_factory", self.workbench.inspect()["capabilities"])

    def test_check_invokes_reaper_cli_without_a_shell(self):
        response = {"ok": True, "mode": "static-check", "diagnostics": []}
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps(response, ensure_ascii=False), stderr="",
        )
        with patch("DAK.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.check(self.source)
        self.assertTrue(result["ok"])
        self.assertEqual(result["result"], response)
        arguments = run.call_args.args[0]
        self.assertEqual(arguments[:4], ["python-test", "-m", "reaper", "--check"])
        self.assertIn("--json", arguments)
        self.assertEqual(run.call_args.kwargs["shell"], False)
        self.assertEqual(run.call_args.kwargs["cwd"], self.root)

    def test_typecheck_invokes_the_shared_reaper_checker(self):
        response = {"ok": True, "diagnostics": [], "summary": {"errors": 0}}
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps(response, ensure_ascii=False), stderr="",
        )
        with patch("DAK.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.typecheck(self.source)
        self.assertTrue(result["ok"])
        self.assertEqual(run.call_args.args[0][2:4], ["reaper", "typecheck"])
        self.assertIn(str(self.source.resolve()), run.call_args.args[0])

    def test_syntax_registry_uses_the_local_reaper_checkout(self):
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"syntaxes": [{"name": "brainfuck"}]}), stderr="",
        )
        with patch("DAK.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.syntax_registry()
        self.assertEqual(result["result"]["syntaxes"][0]["name"], "brainfuck")
        self.assertEqual(run.call_args.args[0][2:], ["reaper", "syntax", "--list", "--json"])
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_syntax_check_accepts_python_subset_and_uses_validation_only(self):
        source = self.root / "sample.py"
        source.write_text("print(42)\n", encoding="utf-8")
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"valid": True, "execution_performed": False}), stderr="",
        )
        with patch("DAK.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.check_syntax(source, syntax="python")
        self.assertTrue(result["ok"])
        arguments = run.call_args.args[0]
        self.assertEqual(arguments[2:7], ["reaper", "syntax", "--check", "--json", "--syntax"])
        self.assertIn("python", arguments)
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_polyglot_run_preserves_steps_and_uses_the_shared_runtime(self):
        source = self.root / "demo.polyglot"
        source.write_text("%% brainfuck\n+.", encoding="utf-8")
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"block_count": 1, "steps": 2}), stderr="",
        )
        with patch("DAK.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.run_syntax(source, polyglot=True, max_steps=500)
        self.assertEqual(result["result"]["block_count"], 1)
        self.assertIn("--polyglot", run.call_args.args[0])
        self.assertIn("500", run.call_args.args[0])

    def test_syntax_source_extensions_are_validated_without_trusting_symlinks(self):
        unsupported = self.root / "sample.exe"
        unsupported.write_text("not source", encoding="utf-8")
        with self.assertRaisesRegex(ReaperIntegrationError, "supported syntax extension"):
            self.workbench.check_syntax(unsupported)
        link = self.root / "linked.py"
        link.symlink_to(self.root / "sample.py")
        with self.assertRaisesRegex(ReaperIntegrationError, "symbolic links"):
            self.workbench.run_syntax(link)

    def test_studio_launch_uses_a_separate_process(self):
        fake_process = object()
        with patch("DAK.desktop.reaper.subprocess.Popen", return_value=fake_process) as launch:
            result = self.workbench.open_studio()
        self.assertIs(result, fake_process)
        self.assertEqual(launch.call_args.args[0], ["python-test", "-m", "reaper.desktop"])
        self.assertFalse(launch.call_args.kwargs["shell"])

    def test_missing_repository_is_reported_without_launching(self):
        workbench = ReaperWorkbench(self.root / "not-a-repository")
        result = workbench.inspect()
        self.assertFalse(result["available"])
        self.assertEqual(result["status"], "not_found")
        with self.assertRaises(ReaperIntegrationError):
            workbench.open_studio()

    def test_invalid_environment_override_does_not_fall_back_to_checkout(self):
        with patch.dict("os.environ", {"DAK_REAPER_ROOT": str(self.root / "not-a-repository")}):
            workbench = ReaperWorkbench()
        self.assertFalse(workbench.inspect()["available"])
        self.assertEqual(workbench.inspect()["status"], "not_found")

    def test_typecheck_requires_a_checkout_with_the_checker(self):
        (self.root / "reaper" / "typecheck.py").unlink()
        result = self.workbench.inspect()
        self.assertNotIn("static_typecheck", result["capabilities"])
        with self.assertRaisesRegex(ReaperIntegrationError, "predates"):
            self.workbench.typecheck(self.source)

    def test_source_file_extension_and_file_kind_are_checked(self):
        wrong = self.root / "notes.txt"
        wrong.write_text("not source", encoding="utf-8")
        with self.assertRaisesRegex(ReaperIntegrationError, r"\.rpr or \.most"):
            self.workbench.check(wrong)
        with self.assertRaises(ReaperIntegrationError):
            self.workbench.check(self.root)

    def test_timeout_is_reported_as_an_integration_error(self):
        with patch(
            "DAK.desktop.reaper.subprocess.run",
            side_effect=subprocess.TimeoutExpired(cmd=["python"], timeout=1),
        ):
            with self.assertRaisesRegex(ReaperIntegrationError, "time limit"):
                self.workbench.check(self.source)


if __name__ == "__main__":
    unittest.main()
