from __future__ import annotations

import io
import json
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from unittest.mock import patch

from dakos.cli import main


class ReaperCliTests(unittest.TestCase):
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
            'if arguments and arguments[0] == "typecheck":\n    pass\n'
            'if arguments and arguments[0] == "apps":\n    pass\n'
            'if arguments and arguments[0] == "jora":\n    pass\n',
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
        target = self.root / "targets" / "duckos"
        target.mkdir(parents=True)
        (target / "boot_contract_v1.rpr").write_text("emit 0\n", encoding="utf-8")
        self.source = self.root / "app.rpr"
        self.source.write_text("emit 1\n", encoding="utf-8")

    def invoke(self, *arguments: str) -> tuple[int, str]:
        output = StringIO()
        with redirect_stdout(output):
            result = main(list(arguments))
        return result, output.getvalue()

    def test_reaper_status_is_machine_readable(self):
        code, output = self.invoke("reaper", "--root", str(self.root), "status")
        payload = json.loads(output)
        self.assertEqual(code, 0)
        self.assertTrue(payload["available"])
        self.assertIn("native_studio", payload["capabilities"])
        self.assertIn("static_typecheck", payload["capabilities"])

    def test_reaper_check_returns_the_child_exit_status(self):
        payload = {"ok": False, "diagnostics": [{"code": "RPR-T0004"}]}
        completed = subprocess.CompletedProcess(
            args=[], returncode=1,
            stdout=json.dumps(payload), stderr="",
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed):
            code, output = self.invoke("reaper", "--root", str(self.root), "check", str(self.source))
        self.assertEqual(code, 1)
        self.assertEqual(json.loads(output)["result"], payload)


    def test_reaper_build_dispatches_a_bounded_native_build(self):
        completed = subprocess.CompletedProcess(args=[], returncode=0, stdout="", stderr="")
        with tempfile.TemporaryDirectory() as folder:
            output_path = str(Path(folder) / "app")
            with patch("duckos.desktop.reaper.subprocess.run", return_value=completed) as run:
                code, output = self.invoke(
                    "reaper", "--root", str(self.root), "build",
                    str(self.source), "--output", output_path, "--optimization", "1",
                )
        payload = json.loads(output)
        self.assertEqual(code, 0)
        self.assertTrue(payload["ok"])
        command = run.call_args.args[0]
        self.assertIn("--native", command)
        self.assertIn("--optimization", command)
        self.assertEqual(command[command.index("--optimization") + 1], "1")
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_reaper_target_check_runs_the_fixed_reference_and_native_fixture(self):
        expected = "0\\n0\\n-2\\n-3\\n-4\\n-5\\n-6\\n-6\\n-7\\n"

        def fake_run(command, **kwargs):
            if command[0] == sys.executable:
                if "--native" in command:
                    Path(command[command.index("--native") + 1]).write_text("test executable", encoding="utf-8")
                    return subprocess.CompletedProcess(command, 0, "", "")
                if "--check" in command:
                    return subprocess.CompletedProcess(command, 0, "", "")
                return subprocess.CompletedProcess(command, 0, expected, "")
            return subprocess.CompletedProcess(command, 0, expected, "")

        import sys
        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run):
            code, output = self.invoke("reaper", "--root", str(self.root), "target-check")
        payload = json.loads(output)
        self.assertEqual(code, 0)
        self.assertTrue(payload["valid"])
        self.assertEqual(payload["fixtures"], 9)
        self.assertTrue(payload["native_program_executed"])
        self.assertFalse(payload["hardware_accessed"])

    def test_reaper_forge_scans_workspace_and_replaces_untrusted_inventory(self):
        import shutil
        if not shutil.which("git"):
            self.skipTest("git executable is unavailable")
        manifest = self.root / "reaper" / "apps" / "manifest.json"
        manifest.write_text(json.dumps({
            "schema": "reaper.application-suite.v1",
            "version": 1,
            "applications": [{"id": "application_forge"}],
        }), encoding="utf-8")
        workspace = self.root / "workspace"
        workspace.mkdir()
        real_run = subprocess.run
        real_run(["git", "-C", str(workspace), "init", "-q"], check=True, shell=False)
        real_run(["git", "-C", str(workspace), "config", "user.name", "DAK CLI Test"], check=True, shell=False)
        real_run(["git", "-C", str(workspace), "config", "user.email", "dak-cli-test@example.invalid"], check=True, shell=False)

        source = workspace / "src" / "module.py"
        source.parent.mkdir()
        source.write_text("def feature():\n    return 1\n", encoding="utf-8")
        real_run(["git", "-C", str(workspace), "add", "src/module.py"], check=True, shell=False)
        real_run(["git", "-C", str(workspace), "commit", "-q", "-m", "fixture"], check=True, shell=False)
        head = real_run(
            ["git", "-C", str(workspace), "rev-parse", "--verify", "HEAD"],
            check=True, capture_output=True, text=True, shell=False,
        ).stdout.strip()
        evidence = workspace / ".reaper" / "application-forge-evidence.json"
        evidence.parent.mkdir()
        evidence.write_text(json.dumps({
            "schema": "reaper.application-forge.evidence.v1",
            "version": 1,
            "artifacts": [{
                "path": "src/module.py",
                "kind": "source",
                "requirement_ids": ["feature"],
            }],
            "checks": [{
                "id": "linux-test",
                "kind": "test",
                "outcome": "passed",
                "commit_sha": head,
                "targets": ["linux-x86_64"],
                "requirement_ids": ["feature"],
            }],
        }), encoding="utf-8")
        request = {
            "task": "analyze",
            "project": {
                "id": "sample", "name": "Sample", "domain": "visual",
                "targets": ["linux-x86_64"],
            },
            "requirements": [{
                "id": "feature", "title": "Feature",
                "description": "Implement a source feature.",
                "acceptance": ["Returns one."],
            }],
            "inventory": {
                "head_commit": "0" * 40,
                "artifacts": [{
                    "path": "fake.py", "kind": "source",
                    "sha256": "0" * 64, "requirement_ids": ["feature"],
                }],
                "checks": [],
            },
        }
        request_path = self.root / "forge-request.json"
        request_path.write_text(json.dumps(request), encoding="utf-8")
        application_result = {
            "schema": "reaper.application-result.v1",
            "app_id": "application_forge",
            "ok": True,
            "result": {"schema": "reaper.application-forge.analysis.v1", "release_decision": "not-certified"},
        }
        captured = {}

        def fake_run(command, **kwargs):
            if command[0] == "git":
                return real_run(command, **kwargs)
            captured["request"] = json.loads(kwargs["input"])
            output_path = Path(command[command.index("--output") + 1])
            output_path.write_text(json.dumps(application_result), encoding="utf-8")
            completion = {"ok": True, "app_id": "application_forge", "written": str(output_path.resolve())}
            return subprocess.CompletedProcess(args=command, returncode=0, stdout=json.dumps(completion), stderr="")

        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run):
            code, output = self.invoke(
                "reaper", "--root", str(self.root), "forge",
                "--input", str(request_path), "--workspace-root", str(workspace),
            )
        self.assertEqual(code, 0)
        response = json.loads(output)
        self.assertEqual(response["schema"], "dakos.application-forge.workspace-analysis.v1")
        self.assertEqual(response["application_result"], application_result)
        scan = response["workspace_scan"]
        self.assertEqual(scan["inventory"]["head_commit"], head)
        self.assertEqual(len(scan["inventory"]["artifacts"]), 1)
        self.assertEqual(captured["request"]["inventory"]["head_commit"], head)
        self.assertNotEqual(captured["request"]["inventory"]["head_commit"], "0" * 40)
        self.assertEqual(
            captured["request"]["inventory"]["artifacts"][0]["sha256"],
            hashlib.sha256(source.read_bytes()).hexdigest(),
        )
        self.assertEqual(captured["request"]["inventory"]["checks"][0]["commit_sha"], head)

    def test_reaper_forge_dispatches_a_bounded_application_request(self):
        manifest = self.root / "reaper" / "apps" / "manifest.json"
        manifest.write_text(json.dumps({
            "schema": "reaper.application-suite.v1",
            "version": 1,
            "applications": [{"id": "application_forge"}],
        }), encoding="utf-8")
        request = {
            "task": "analyze",
            "project": {"id": "sample", "name": "Sample", "domain": "visual"},
            "requirements": [{"id": "svg", "title": "SVG export", "description": "Create safe SVG", "acceptance": ["valid output"]}],
        }
        input_path = self.root / "forge-request.json"
        input_path.write_text(json.dumps(request), encoding="utf-8")
        application_result = {
            "schema": "reaper.application-result.v1",
            "app_id": "application_forge",
            "ok": True,
            "result": {"schema": "reaper.application-forge.analysis.v1", "release_decision": "not-certified"},
        }

        def fake_run(command, **kwargs):
            output_path = Path(command[command.index("--output") + 1])
            output_path.write_text(json.dumps(application_result), encoding="utf-8")
            completion = {"ok": True, "app_id": "application_forge", "written": str(output_path.resolve())}
            return subprocess.CompletedProcess(args=command, returncode=0, stdout=json.dumps(completion), stderr="")

        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run) as run:
            code, output = self.invoke(
                "reaper", "--root", str(self.root), "forge", "--input", str(input_path)
            )
        self.assertEqual(code, 0)
        self.assertEqual(json.loads(output), application_result)
        command = run.call_args.args[0]
        self.assertEqual(command[2:7], ["reaper", "apps", "run", "application_forge", "--input"])
        self.assertEqual(command[7], "-")
        self.assertIn("--output", command)
        self.assertEqual(json.loads(run.call_args.kwargs["input"]), request)
        self.assertEqual(run.call_args.kwargs["cwd"], self.root)
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_reaper_forge_materializes_only_after_explicit_approval(self):
        manifest = self.root / "reaper" / "apps" / "manifest.json"
        manifest.write_text(json.dumps({
            "schema": "reaper.application-suite.v1",
            "version": 1,
            "applications": [{"id": "application_forge"}],
        }), encoding="utf-8")
        request = {
            "task": "scaffold",
            "project": {"id": "visual-suite", "name": "Visual Suite", "domain": "visual"},
            "requirements": [{"id": "svg", "title": "SVG export", "description": "Create safe SVG", "acceptance": ["valid output"]}],
        }
        input_path = self.root / "forge-scaffold.json"
        input_path.write_text(json.dumps(request), encoding="utf-8")
        import hashlib
        readme = "# Generated Visual Suite\n"
        scaffold_result = {
            "schema": "reaper.application-forge.scaffold.v1",
            "project_id": "visual-suite",
            "file_count": 1,
            "total_bytes": len(readme.encode("utf-8")),
            "write_policy": "no-write-performed",
            "files": [{
                "path": "README.md",
                "content": readme,
                "sha256": hashlib.sha256(readme.encode("utf-8")).hexdigest(),
            }],
        }
        application_result = {
            "schema": "reaper.application-result.v1",
            "app_id": "application_forge",
            "ok": True,
            "result": scaffold_result,
        }

        def fake_run(command, **kwargs):
            output_path = Path(command[command.index("--output") + 1])
            output_path.write_text(json.dumps(application_result), encoding="utf-8")
            completion = {"ok": True, "app_id": "application_forge", "written": str(output_path.resolve())}
            return subprocess.CompletedProcess(args=command, returncode=0, stdout=json.dumps(completion), stderr="")

        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run):
            code, output = self.invoke(
                "reaper", "--root", str(self.root), "forge",
                "--input", str(input_path),
                "--write-to", str(self.root),
                "--workspace-name", "visual-suite",
                "--approve-write",
            )
        payload = json.loads(output)
        self.assertEqual(code, 0)
        self.assertEqual(payload["schema"], "dakos.application-forge.execution.v1")
        workspace = Path(payload["materialization"]["workspace_path"])
        self.assertEqual((workspace / "README.md").read_text(encoding="utf-8"), readme)
        self.assertTrue(payload["materialization"]["existing_workspace_overwritten"] is False)

    def test_reaper_forge_rejects_write_without_approval_before_process_start(self):
        request_path = self.root / "request.json"
        request_path.write_text("{}", encoding="utf-8")
        destination = self.root / "generated"
        with patch("duckos.desktop.reaper.subprocess.run") as run:
            with self.assertRaises(SystemExit):
                self.invoke(
                    "reaper", "--root", str(self.root), "forge",
                    "--input", str(request_path), "--write-to", str(self.root),
                )
        run.assert_not_called()
        self.assertFalse(destination.exists())

    def test_reaper_forge_rejects_symlink_request_before_launch(self):
        target = self.root / "request.json"
        target.write_text("{}", encoding="utf-8")
        link = self.root / "request-link.json"
        try:
            link.symlink_to(target)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")
        with patch("duckos.desktop.reaper.subprocess.run") as run:
            with self.assertRaises(SystemExit):
                self.invoke("reaper", "--root", str(self.root), "forge", "--input", str(link))
        run.assert_not_called()

    def test_reaper_studio_command_starts_the_native_app(self):
        process = type("Process", (), {"pid": 4812})()
        with patch("dakos.desktop.reaper.subprocess.Popen", return_value=process):
            code, output = self.invoke("reaper", "--root", str(self.root), "studio")
        payload = json.loads(output)
        self.assertEqual(code, 0)
        self.assertTrue(payload["started"])
        self.assertEqual(payload["pid"], 4812)
        self.assertFalse(payload["shell"])



    def test_reaper_run_forwards_limits_and_returns_program_status(self):
        completed = subprocess.CompletedProcess(
            args=[], returncode=4, stdout='{"ok": false, "exit_code": 4}', stderr=""
        )
        process = FakePipeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            code, output = self.invoke(
                "reaper", "--root", str(self.root), "run", str(self.source),
                "--steps", "700", "--heap-bytes", "4096",
            )
        self.assertEqual(code, 4)
        self.assertEqual(json.loads(output)["exit_code"], 4)
        command = run.call_args.args[0]
        self.assertEqual(command[command.index("--steps") + 1], "700")
        self.assertEqual(command[command.index("--heap-bytes") + 1], "4096")

    def test_reaper_native_build_is_an_explicit_output_operation(self):
        (self.root / "reaper" / "native_compiler.py").write_text(
            "COMPILER = True\\n", encoding="utf-8"
        )
        destination = self.root / "compiled-program"
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"ok": True, "mode": "native", "executable": str(destination)}),
            stderr="",
        )
        process = FakePipeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            code, output = self.invoke(
                "reaper", "--root", str(self.root), "native",
                str(self.source), "--output", str(destination),
            )
        self.assertEqual(code, 0)
        self.assertEqual(json.loads(output)["result"]["mode"], "native")
        self.assertIn("--native", run.call_args.args[0])
        self.assertIn(str(destination), run.call_args.args[0])

    def test_reaper_toolchain_inventory_uses_the_upstream_read_only_module(self):
        (self.root / "reaper" / "toolchain_inventory.py").write_text(
            "def main():\\n    pass\\n", encoding="utf-8"
        )
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout='{"schema":"reaper.toolchain-inventory.v1","tools":[]}',
            stderr="",
        )
        process = FakePipeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            code, output = self.invoke("reaper", "--root", str(self.root), "toolchain")
        self.assertEqual(code, 0)
        self.assertEqual(json.loads(output)["result"]["schema"], "reaper.toolchain-inventory.v1")
        self.assertEqual(run.call_args.args[0][2], "reaper.toolchain_inventory")

    def test_reaper_lsp_protocol_uses_inherited_stdio(self):
        (self.root / "reaper" / "lsp.py").write_text("def serve():\\n    pass\\n", encoding="utf-8")
        completed = subprocess.CompletedProcess(args=[], returncode=0)
        process = FakePipeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            code, output = self.invoke("reaper", "--root", str(self.root), "lsp")
        self.assertEqual(code, 0)
        self.assertEqual(output, "")
        self.assertEqual(run.call_args.args[0], [sys.executable, "-m", "reaper", "lsp"])
        self.assertNotIn("capture_output", run.call_args.kwargs)
        self.assertFalse(run.call_args.kwargs["shell"])

if __name__ == "__main__":
    unittest.main()
