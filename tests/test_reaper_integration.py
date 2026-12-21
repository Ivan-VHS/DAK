from __future__ import annotations

import io
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from dakos.desktop.reaper import ReaperIntegrationError, ReaperWorkbench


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
        (apps / "manifest.json").write_text(json.dumps({"schema": "reaper.application-suite.v1", "version": 1, "applications": [{"id": "application_forge"}]}), encoding="utf-8")
        (package / "apps_cli.py").write_text("def main():\n    pass\n", encoding="utf-8")
        (self.root / "pyproject.toml").write_text("[project]\nname='reaper'\n", encoding="utf-8")
        (package / "__main__.py").write_text("from .cli import main\n", encoding="utf-8")
        (package / "cli.py").write_text(
            'if arguments and arguments[0] == "typecheck":\n    pass\n'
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
        (package / "native_compiler.py").write_text("COMPILER = True\n", encoding="utf-8")
        target = self.root / "targets" / "duckos"
        target.mkdir(parents=True)
        (target / "boot_contract_v1.rpr").write_text("emit 0\n", encoding="utf-8")
        self.source = self.root / "example.rpr"
        self.source.write_text("emit 42\n", encoding="utf-8")
        self.workbench = ReaperWorkbench(self.root, python_executable="python-test")

    def test_default_repository_discovery_prefers_managed_reaper_submodule(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / ".gitmodules").write_text("", encoding="utf-8")
            module = root / "tools" / "compat" / "duckos" / "desktop"
            module.mkdir(parents=True)
            fake_file = module / "reaper.py"
            fake_file.write_text("", encoding="utf-8")
            for relative in ("ecosystem/Reaper", "federation/Reaper", "projects/reaper"):
                candidate = root / relative
                (candidate / "reaper").mkdir(parents=True)
                (candidate / "pyproject.toml").write_text("[project]\nname='reaper'\n", encoding="utf-8")
                (candidate / "reaper" / "__main__.py").write_text("", encoding="utf-8")
                (candidate / "reaper" / "cli.py").write_text("", encoding="utf-8")
            with patch("duckos.desktop.reaper.__file__", str(fake_file)):
                with patch.dict("os.environ", {}, clear=True):
                    workbench = ReaperWorkbench()
            self.assertEqual(workbench.repository_root, root / "ecosystem" / "Reaper")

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
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.check(self.source)
        self.assertTrue(result["ok"])
        self.assertEqual(result["result"], response)
        arguments = run.call_args.args[0]
        self.assertEqual(arguments[:4], ["python-test", "-m", "reaper", "--check"])
        self.assertIn("--json", arguments)
        self.assertEqual(run.call_args.kwargs["shell"], False)
        self.assertEqual(run.call_args.kwargs["cwd"], self.root)

    def test_application_catalog_reads_registered_first_party_apps(self):
        catalog = self.workbench.application_catalog()
        self.assertEqual(catalog["schema"], "reaper.application-suite.v1")
        self.assertEqual([item["id"] for item in catalog["applications"]], ["application_forge"])

    def test_application_forge_uses_bounded_stdin_and_atomic_result_file(self):
        request = {
            "task": "analyze",
            "project": {"id": "sample", "name": "Sample", "domain": "visual"},
            "requirements": [{"id": "svg", "title": "SVG export", "description": "Create safe SVG", "acceptance": ["valid output"]}],
        }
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
            result = self.workbench.run_application_forge(request)
        self.assertEqual(result, application_result)
        command = run.call_args.args[0]
        self.assertEqual(
            command[2:7],
            ["reaper", "apps", "run", "application_forge", "--input"],
        )
        self.assertEqual(command[7], "-")
        self.assertIn("--output", command)
        self.assertEqual(json.loads(run.call_args.kwargs["input"]), request)
        self.assertEqual(run.call_args.kwargs["cwd"], self.root)
        self.assertEqual(run.call_args.kwargs["timeout"], 30)
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_application_bridge_rejects_unregistered_or_unsafe_payloads(self):
        with self.assertRaisesRegex(ReaperIntegrationError, "not installed"):
            self.workbench.run_application("shell", {"task": "catalog"})
        with self.assertRaisesRegex(ReaperIntegrationError, "finite JSON"):
            self.workbench.run_application_forge({"number": float("nan")})
        with self.assertRaisesRegex(ReaperIntegrationError, "JSON object"):
            self.workbench.run_application_forge(["not", "an", "object"])

    def test_application_bridge_rejects_invalid_result_envelopes(self):
        def fake_run(command, **kwargs):
            output_path = Path(command[command.index("--output") + 1])
            output_path.write_text('{"ok": true}', encoding="utf-8")
            completion = {"ok": True, "app_id": "application_forge", "written": str(output_path.resolve())}
            return subprocess.CompletedProcess(args=command, returncode=0, stdout=json.dumps(completion), stderr="")
        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run):
            with self.assertRaisesRegex(ReaperIntegrationError, "invalid result envelope"):
                self.workbench.run_application_forge({"task": "catalog"})

    def test_typecheck_invokes_the_shared_reaper_checker(self):
        response = {"ok": True, "diagnostics": [], "summary": {"errors": 0}}
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps(response, ensure_ascii=False), stderr="",
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.typecheck(self.source)
        self.assertTrue(result["ok"])
        self.assertEqual(run.call_args.args[0][2:4], ["reaper", "typecheck"])
        self.assertIn(str(self.source.resolve()), run.call_args.args[0])

    def test_syntax_registry_uses_the_local_reaper_checkout(self):
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"syntaxes": [{"name": "brainfuck"}]}), stderr="",
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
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
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.check_syntax(source, syntax="python")
        self.assertTrue(result["ok"])
        command = run.call_args.args[0]
        self.assertEqual(command[:4], ["python-test", "-m", "reaper", str(self.source.resolve())])
        self.assertEqual(command[command.index("--native") + 1], str(output.resolve()))
        self.assertEqual(command[command.index("--optimization") + 1], "s")
        self.assertFalse(run.call_args.kwargs["shell"])
        self.assertEqual(run.call_args.kwargs["timeout"], 150)

    def test_polyglot_run_preserves_steps_and_uses_the_shared_runtime(self):
        source = self.root / "demo.polyglot"
        source.write_text("%% brainfuck\n+.", encoding="utf-8")
        completed = subprocess.CompletedProcess(
            args=[], returncode=0,
            stdout=json.dumps({"block_count": 1, "steps": 2}), stderr="",
        )
        with patch("dakos.desktop.reaper.subprocess.run", return_value=completed) as run:
            result = self.workbench.run_syntax(source, polyglot=True, max_steps=500)
        self.assertEqual(result["result"]["block_count"], 1)
        self.assertIn("--polyglot", run.call_args.args[0])
        self.assertIn("500", run.call_args.args[0])

    def test_duckos_target_check_compares_reference_and_native_output(self):
        expected = "0\\n0\\n-2\\n-3\\n-4\\n-5\\n-6\\n-6\\n-7\\n"

        def fake_run(command, **kwargs):
            if command[0] == "python-test":
                if "--native" in command:
                    native_output = Path(command[command.index("--native") + 1])
                    native_output.write_text("native test executable", encoding="utf-8")
                    return subprocess.CompletedProcess(command, 0, "", "")
                if "--check" in command:
                    return subprocess.CompletedProcess(command, 0, "", "")
                return subprocess.CompletedProcess(command, 0, expected, "")
            return subprocess.CompletedProcess(command, 0, expected, "")

        with patch("duckos.desktop.reaper.subprocess.run", side_effect=fake_run) as run:
            result = self.workbench.check_duckos_target()
        self.assertTrue(result["valid"])
        self.assertEqual(result["fixtures"], 9)
        self.assertEqual(result["reference_runtime"], "pass")
        self.assertEqual(result["native_aot"], "pass")
        self.assertTrue(result["native_program_executed"])
        self.assertFalse(result["hardware_accessed"])
        self.assertEqual(run.call_count, 4)
        self.assertTrue(all(call.kwargs["shell"] is False for call in run.call_args_list))
        self.assertTrue(any("--syntax-only" in call.args[0] for call in run.call_args_list))

    def test_duckos_target_check_rejects_a_missing_target(self):
        (self.root / "targets" / "duckos" / "boot_contract_v1.rpr").unlink()
        with self.assertRaisesRegex(ReaperIntegrationError, "does not contain"):
            self.workbench.check_duckos_target()

    def test_studio_launch_uses_a_separate_process(self):
        fake_process = object()
        with patch("dakos.desktop.reaper.subprocess.Popen", return_value=fake_process) as launch:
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
            "dakos.desktop.reaper.subprocess.run",
            side_effect=subprocess.TimeoutExpired(cmd=["python"], timeout=1),
        ):
            with self.assertRaisesRegex(ReaperIntegrationError, "time limit"):
                self.workbench.check(self.source)
        self.assertTrue(process.killed)



    def test_run_uses_explicit_interpreter_limits_and_keeps_native_ffi_disabled(self):
        response = {"ok": True, "result": 42}
        completed = subprocess.CompletedProcess(args=[], returncode=0, stdout=json.dumps(response), stderr="")
        process = FakeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            result = self.workbench.run(self.source, limits={"steps": 500, "heap_bytes": 1024})
        self.assertTrue(result["ok"])
        command = run.call_args.args[0]
        self.assertIn("--steps", command)
        self.assertEqual(command[command.index("--steps") + 1], "500")
        self.assertEqual(command[command.index("--heap-bytes") + 1], "1024")
        self.assertIn("--json", command)
        self.assertNotIn("--allow-native-ffi", command)
        self.assertEqual(process.wait_timeout, 60)
        self.assertEqual(run.call_args.kwargs["stdin"], subprocess.DEVNULL)
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_run_rejects_resource_limits_above_the_bridge_policy(self):
        with self.assertRaisesRegex(ReaperIntegrationError, "steps"):
            self.workbench.run(self.source, limits={"steps": 10_000_001})

    def test_module_graph_uses_reaper_read_only_inspection_mode(self):
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout='{"modules": []}', stderr=""
        )
        process = FakeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            result = self.workbench.module_graph(self.source)
        self.assertTrue(result["ok"])
        self.assertEqual(result["result"], {"modules": []})
        self.assertIn("--module-graph", run.call_args.args[0])
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_native_build_invokes_only_the_experimental_aot_subset(self):
        destination = self.root / "program"
        response = {"ok": True, "mode": "native", "executable": str(destination)}
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout=json.dumps(response), stderr=""
        )
        process = FakeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            result = self.workbench.native_build(self.source, destination, optimization="s")
        self.assertTrue(result["ok"])
        command = run.call_args.args[0]
        self.assertEqual(command[2:4], ["reaper", "--native"])
        self.assertIn(str(destination), command)
        self.assertIn("--optimization", command)
        self.assertEqual(command[command.index("--optimization") + 1], "s")
        self.assertEqual(process.wait_timeout, 120)
        self.assertFalse(run.call_args.kwargs["shell"])

    def test_emit_c_uses_a_distinct_destination_and_never_overwrites_source(self):
        destination = self.root / "program.c"
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout='{"ok": true, "mode": "emit-c"}', stderr=""
        )
        process = FakeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            result = self.workbench.emit_c(self.source, destination)
        self.assertTrue(result["ok"])
        self.assertIn("--emit-c", run.call_args.args[0])
        with self.assertRaisesRegex(ReaperIntegrationError, "overwrite"):
            self.workbench.emit_c(self.source, self.source)

    def test_toolchain_inventory_uses_the_read_only_inventory_module(self):
        (self.root / "reaper" / "toolchain_inventory.py").write_text(
            'def main():\\n    pass\\n', encoding="utf-8"
        )
        response = {"schema": "reaper.toolchain-inventory.v1", "tools": []}
        completed = subprocess.CompletedProcess(
            args=[], returncode=0, stdout=json.dumps(response), stderr=""
        )
        process = FakeProcess(
            returncode=completed.returncode,
            stdout=completed.stdout or "",
            stderr=completed.stderr or "",
        )
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process) as run:
            result = self.workbench.toolchain_inventory(search_path="/usr/bin")
        self.assertTrue(result["ok"])
        command = run.call_args.args[0]
        self.assertEqual(command[2:4], ["reaper.toolchain_inventory", "--path"])
        self.assertEqual(command[4], "/usr/bin")
        self.assertEqual(run.call_args.kwargs["stdin"], subprocess.DEVNULL)

    def test_lsp_and_dap_are_passed_through_without_capturing_protocol_streams(self):
        (self.root / "reaper" / "lsp.py").write_text("def serve():\\n    pass\\n", encoding="utf-8")
        (self.root / "reaper" / "dap.py").write_text("def serve():\\n    pass\\n", encoding="utf-8")
        with patch(
            "duckos.desktop.reaper.subprocess.run",
            return_value=subprocess.CompletedProcess(args=[], returncode=7),
        ) as run:
            code = self.workbench.serve_protocol("lsp")
        self.assertEqual(code, 7)
        self.assertEqual(run.call_args.args[0], ["python-test", "-m", "reaper", "lsp"])
        self.assertEqual(run.call_args.kwargs["cwd"], self.root)
        self.assertFalse(run.call_args.kwargs["shell"])
        self.assertNotIn("capture_output", run.call_args.kwargs)
        with self.assertRaisesRegex(ReaperIntegrationError, "protocol"):
            self.workbench.serve_protocol("http")

    def test_missing_lsp_module_is_not_advertised_or_started(self):
        state = self.workbench.inspect()
        self.assertNotIn("language_server", state["capabilities"])
        with self.assertRaisesRegex(ReaperIntegrationError, "LSP"):
            self.workbench.serve_protocol("lsp")

    def test_source_size_is_bounded_before_subprocess_launch(self):
        large_source = self.root / "large.rpr"
        large_source.write_bytes(b"x" * (4 * 1024 * 1024 + 1))
        with self.assertRaisesRegex(ReaperIntegrationError, "input limit"):
            self.workbench.check(large_source)


    def test_output_capture_is_bounded_before_text_decoding(self):
        large_output = "x" * (MAX_OUTPUT_BYTES + 4096)
        process = FakeProcess(stdout=large_output)
        with patch("duckos.desktop.reaper.subprocess.Popen", return_value=process):
            result = self.workbench.check(self.source)
        self.assertTrue(result["truncated"])
        self.assertEqual(len(result["stdout"].encode("utf-8")), MAX_OUTPUT_BYTES)

    def test_capability_status_matches_the_versioned_duckos_contract(self):
        schema_path = Path(__file__).resolve().parents[1] / "schemas" / "reaper-workbench.v1.schema.json"
        schema = json.loads(schema_path.read_text(encoding="utf-8"))
        report = self.workbench.inspect()
        self.assertEqual(schema["properties"]["schema"]["const"], report["schema"])
        self.assertEqual(schema["properties"]["runtime_boundary"]["const"], report["runtime_boundary"])
        self.assertFalse(report["execution_is_os_sandboxed"])
        self.assertEqual(report["capability_states"]["native_aot_subset"], "experimental")

if __name__ == "__main__":
    unittest.main()
