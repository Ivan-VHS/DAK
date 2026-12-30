from __future__ import annotations

import hashlib
import io
import json
import os
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

from reaper import Interpreter
from reaper.errors import ReaperRuntimeError
from reaper.parser import parse
from reaper.typecheck import TypeChecker


def quote(value: str) -> str:
    return json.dumps(value, ensure_ascii=False)


class ReaperHostApiTests(unittest.TestCase):
    def execute(self, source: str, **options):
        output: list[str] = []
        interpreter = Interpreter(output=output.append, **options)
        interpreter.run(source, "host_api_test.rpr")
        return output

    def test_json_parse_encode_and_map_operations(self) -> None:
        document_json = quote('{"name":"Reaper","items":[3,5,8]}')
        source = (
            "make document := json_parse(" + document_json + ")\n"
            'vary metadata := map_new()\n'
            'change metadata := map_set(metadata, "name", document["name"])\n'
            'change metadata := map_set(metadata, "count", size(document["items"]))\n'
            'assert(map_has(metadata, "count"))\n'
            'assert(map_get(metadata, "missing", "fallback") == "fallback")\n'
            'emit map_get(metadata, "name")\n'
            'emit json_encode(metadata)\n'
            'emit map_keys(metadata)\n'
        )
        self.assertEqual(
            self.execute(source),
            ["Reaper", '{"count":3,"name":"Reaper"}', '["count", "name"]'],
        )

    def test_json_rejects_duplicate_keys_and_non_finite_constants(self) -> None:
        for value in ('{"x":1,"x":2}', '{"x":NaN}', '{"x":Infinity}'):
            with self.subTest(value=value):
                with self.assertRaisesRegex(ReaperRuntimeError, "json_parse"):
                    self.execute("emit json_parse(" + quote(value) + ")")

    def test_json_encoder_rejects_non_json_values(self) -> None:
        interpreter = Interpreter(output=lambda _line: None)
        interpreter.globals.define("opaque", object())
        with self.assertRaisesRegex(ReaperRuntimeError, "JSON-compatible"):
            interpreter.run("emit json_encode(opaque)")

    def test_environment_arguments_and_host_inventory_are_read_only(self) -> None:
        with patch.dict(os.environ, {"REAPER_HOST_API_TEST": "ready"}):
            output = self.execute(
                '''
emit env_get("REAPER_HOST_API_TEST")
emit program_args()
make host := host_info()
assert(host["host_os"] != "")
assert(host["host_architecture"] != "")
assert(host["network_access_performed"] == false)
assert(host["commands_executed"] == false)
emit host["schema"]
''',
                program_arguments=["alpha", "two words"],
            )
        self.assertEqual(
            output,
            ["ready", '["alpha", "two words"]', "reaper.host-capabilities.v1"],
        )

    def test_bounded_file_api_and_atomic_write(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-") as directory:
            root = Path(directory)
            source = root / "sample.bin"
            source.write_bytes(b"Reaper-host-api")
            destination = root / "state.json"
            expected_digest = hashlib.sha256(source.read_bytes()).hexdigest()
            script = (
                f"make info := path_info({quote(str(source))})\n"
                'assert(info["exists"])\n'
                'assert(info["is_file"])\n'
                'assert(info["size_bytes"] == 15)\n'
                f"emit sha256_file({quote(str(source))})\n"
                f"emit file_read_bytes({quote(str(source))}, 0, 6)\n"
                f"emit path_write_atomic({quote(str(destination))}, {quote('{"state":"ready"}')})\n"
                f"emit path_read({quote(str(destination))})\n"
            )
            output = self.execute(script)
            self.assertEqual(output[0], expected_digest)
            self.assertEqual(output[1], "[82, 101, 97, 112, 101, 114]")
            self.assertEqual(output[2], str(destination))
            self.assertEqual(output[3], '{"state":"ready"}')
            self.assertEqual(
                json.loads(destination.read_text(encoding="utf-8")),
                {"state": "ready"},
            )

    def test_path_read_rejects_symlinks(self) -> None:
        if os.name == "nt":
            self.skipTest("creating symlinks may require elevated Windows privileges")
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-links-") as directory:
            root = Path(directory)
            real = root / "real.txt"
            link = root / "link.txt"
            real.write_text("safe", encoding="utf-8")
            link.symlink_to(real)
            with self.assertRaisesRegex(ReaperRuntimeError, "symbolic link"):
                self.execute(f"emit path_read({quote(str(link))})")

    def test_path_remove_tree_is_confined_to_allowed_root(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-remove-") as directory:
            root = Path(directory)
            managed = root / "managed"
            target = managed / "game-cache"
            target.mkdir(parents=True)
            (target / "cache.bin").write_bytes(b"cache")
            outside = root / "outside"
            outside.mkdir()
            (outside / "keep.bin").write_bytes(b"keep")
            output = self.execute(
                f"emit path_remove_tree({quote(str(target))}, {quote(str(managed))})",
                allow_destructive_filesystem=True,
            )
            self.assertEqual(output, ["true"])
            self.assertFalse(target.exists())
            self.assertTrue((outside / "keep.bin").is_file())
            with self.assertRaisesRegex(ReaperRuntimeError, "escapes the allowed root"):
                self.execute(
                    f"emit path_remove_tree({quote(str(outside))}, {quote(str(managed))})"
                )

    def test_recursive_delete_requires_explicit_destructive_capability(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-delete-gate-") as directory:
            root = Path(directory)
            target = root / "cache"
            target.mkdir()
            (target / "cache.bin").write_bytes(b"cache")
            with self.assertRaisesRegex(ReaperRuntimeError, "path_remove_tree is disabled"):
                self.execute(
                    f"emit path_remove_tree({quote(str(target))}, {quote(str(root))})"
                )
            self.assertTrue(target.is_dir())

    def test_process_api_requires_explicit_capability(self) -> None:
        with self.assertRaisesRegex(ReaperRuntimeError, "process_spawn is disabled"):
            self.execute('make child := process_spawn(["never-run"])')

    def test_process_api_uses_literal_argv_and_returns_opaque_handle(self) -> None:
        command = [sys.executable, "-c", "pass"]
        source = (
            "make child := process_spawn(" + json.dumps(command) + ")\n"
            'make result := process_wait(child["handle"], 5000)\n'
            'assert(result["state"] == "exited")\n'
            'assert(result["exit_code"] == 0)\n'
            'emit result["state"]\n'
        )
        self.assertEqual(
            self.execute(source, allow_process_execution=True),
            ["exited"],
        )

    def test_path_read_and_json_operations_obey_text_limits(self) -> None:
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-limits-") as directory:
            path = Path(directory) / "long.txt"
            path.write_text("0123456789", encoding="utf-8")
            with self.assertRaisesRegex(ReaperRuntimeError, "larger than"):
                self.execute(f"path_read({quote(str(path))}, 4)")

    def test_host_api_builtin_signatures_and_types_are_registered(self) -> None:
        source = '''
make document := json_parse("{}")
make state := map_set(map_new(), "enabled", true)
make program := find_program("python")
make report := host_info()
make bytes := file_read_bytes("sample.bin", 0, 4)
make child := process_spawn(["python", "-c", "pass"])
'''
        result = TypeChecker("host_api_test.rpr").check(
            parse(source, "host_api_test.rpr")
        )
        codes = [item.code for item in result.diagnostics]
        self.assertNotIn("RPR-T0007", codes)
        self.assertNotIn("RPR-T0010", codes)

    def test_cli_passes_program_arguments(self) -> None:
        from reaper.cli import main
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-cli-") as directory:
            path = Path(directory) / "args.rpr"
            path.write_text("emit program_args()\n", encoding="utf-8")
            stdout = io.StringIO()
            with redirect_stdout(stdout):
                code = main([
                    "--program-arg", "first",
                    "--program-arg", "two words",
                    str(path),
                ])
            self.assertEqual(code, 0)
            self.assertIn('["first", "two words"]', stdout.getvalue())

    def test_cli_requires_explicit_process_permission(self) -> None:
        from reaper.cli import main
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-cli-process-") as directory:
            path = Path(directory) / "spawn.rpr"
            command = json.dumps([sys.executable, "-c", "pass"])
            path.write_text(
                "make child := process_spawn(" + command + ")\n",
                encoding="utf-8",
            )
            stderr = io.StringIO()
            with redirect_stderr(stderr):
                code = main([str(path)])
            self.assertEqual(code, 1)
            self.assertIn("process_spawn is disabled", stderr.getvalue())

    def test_cli_process_permission_runs_literal_argv_only(self) -> None:
        from reaper.cli import main
        with tempfile.TemporaryDirectory(prefix="reaper-host-api-cli-process-") as directory:
            path = Path(directory) / "spawn.rpr"
            command = json.dumps([sys.executable, "-c", "pass"])
            path.write_text(
                "make child := process_spawn(" + command + ")\n"
                'make result := process_wait(child["handle"], 5000)\n'
                'assert(result["exit_code"] == 0)\n',
                encoding="utf-8",
            )
            code = main(["--allow-process", str(path)])
            self.assertEqual(code, 0)


if __name__ == "__main__":
    unittest.main()
