from __future__ import annotations

import contextlib
import hashlib
import io
import json
import os
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

from oplague.lang import compile_source
from oplague.lang.cli import main
from oplague.lang.ir import RequireInstruction
from oplague.lang.diagnostics import OplDiagnostic
from oplague.lang.lexer import MAX_TOKENS, tokenize
from oplague.lang.parser import parse
from oplague.lang.runtime import _canonical_architecture, run_file
from test_opl_pe_symbols import make_pe_with_symbols


def write_program(root: Path, source: str) -> Path:
    path = root / "audit.opl"
    path.write_text(source, encoding="utf-8")
    return path


def config_program(path: str = "settings.json", predicate: str = 'settings.format == "json"') -> str:
    return f'''oplague 1;
workspace "test" {{
    root ".";
    max_files 4;
    max_file_bytes 1048576;
}}
inspect config "{path}" as settings;
require {predicate};
report json;
'''


class OplLexerTests(unittest.TestCase):
    def test_tokenizes_keywords_strings_numbers_comments_and_end(self) -> None:
        tokens = tokenize('oplague 1; # comment\ninspect dll "a.dll" as image;')
        kinds = [token.kind for token in tokens]
        self.assertEqual(kinds[:5], ["OPLAGUE", "INTEGER", "SEMICOLON", "INSPECT", "DLL"])
        self.assertEqual(kinds[-1], "EOF")
        self.assertEqual(next(token.value for token in tokens if token.kind == "STRING"), "a.dll")

    def test_rejects_unterminated_string(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "unterminated string"):
            tokenize('oplague 1; inspect dll "broken')

    def test_rejects_invalid_escape(self) -> None:
        with self.assertRaises(OplDiagnostic):
            tokenize(r'oplague 1; inspect dll "\q" as image;')

    def test_rejects_oversized_source(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "source exceeds"):
            tokenize(" " * (1024 * 1024 + 1))

    def test_token_budget_includes_eof(self) -> None:
        accepted = tokenize("x " * (MAX_TOKENS - 1))
        self.assertEqual(len(accepted), MAX_TOKENS)
        self.assertEqual(accepted[-1].kind, "EOF")

        with self.assertRaisesRegex(OplDiagnostic, "token count exceeds"):
            tokenize("x " * MAX_TOKENS)

    def test_tokenizes_negative_integer_literals(self) -> None:
        ir = compile_source("oplague 1; require -42 < 0;")
        self.assertEqual(ir.instructions[0].expression.left.value, -42)

    def test_rejects_integer_literals_outside_signed_64_bit_range(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "signed 64-bit range"):
            compile_source("oplague 1; require 9223372036854775808 > 0;")


class OplParserTests(unittest.TestCase):
    def test_parses_complete_v1_program(self) -> None:
        program = parse(config_program())
        self.assertEqual(program.version, 1)
        self.assertEqual(program.workspace.max_files, 4)
        self.assertEqual(len(program.statements), 3)

    def test_parses_boolean_precedence(self) -> None:
        program = parse('oplague 1; require true or false and not false;')
        self.assertEqual(len(program.statements), 1)

    def test_rejects_unsupported_language_version(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "unsupported OPL version"):
            parse("oplague 2;")

    def test_rejects_duplicate_workspace_keys(self) -> None:
        source = 'oplague 1; workspace "x" { root "."; root "other"; }'
        with self.assertRaisesRegex(OplDiagnostic, "duplicate workspace key"):
            parse(source)

    def test_not_binds_after_comparison_and_before_and(self) -> None:
        expression = parse(
            'oplague 1; inspect config "x.json" as settings; '
            'require not settings.format == "json" and true;'
        ).statements[1].expression
        self.assertEqual(expression.operator, "and")
        self.assertEqual(expression.left.operator, "not")
        self.assertEqual(expression.left.operand.operator, "==")

    def test_rejects_unknown_declaration(self) -> None:
        with self.assertRaises(OplDiagnostic):
            parse("oplague 1; execute 'something';")


class OplCompilerTests(unittest.TestCase):
    def test_lowers_source_to_versioned_typed_ir(self) -> None:
        ir = compile_source(config_program())
        self.assertEqual(ir.version, 1)
        self.assertEqual(ir.instructions[0].kind, "config")
        self.assertEqual(ir.instructions[1].expression.value_type, "bool")

    def test_rejects_artifact_path_traversal_during_check(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "parent path components"):
            compile_source('oplague 1; inspect config "../outside.json" as settings;')

    def test_rejects_absolute_workspace_root_during_check(self) -> None:
        source = 'oplague 1; workspace "x" { root "/etc"; }'
        with self.assertRaisesRegex(OplDiagnostic, "relative POSIX path"):
            compile_source(source)

    def test_rejects_unknown_alias(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "unknown artifact alias"):
            compile_source('oplague 1; require missing.format == "json";')

    def test_rejects_unknown_field_for_artifact_kind(self) -> None:
        source = 'oplague 1; inspect config "x.json" as settings; require settings.is_dll == true;'
        with self.assertRaisesRegex(OplDiagnostic, "unknown field"):
            compile_source(source)

    def test_rejects_non_boolean_requirement(self) -> None:
        with self.assertRaisesRegex(OplDiagnostic, "require expression must be boolean"):
            compile_source('oplague 1; require 42;')

    def test_rejects_duplicate_alias(self) -> None:
        source = 'oplague 1; inspect config "a.json" as item; inspect config "b.json" as item;'
        with self.assertRaisesRegex(OplDiagnostic, "duplicate artifact alias"):
            compile_source(source)

    def test_dll_import_exports_are_typed_string_arrays(self) -> None:
        source = 'oplague 1; inspect dll "native.dll" as native; require "kernel32.dll!CreateFileW" in native.imports;'
        ir = compile_source(source)
        self.assertEqual(ir.instructions[1].expression.value_type, "bool")

    def test_compiles_closed_typed_config_accessors(self) -> None:
        source = (
            'oplague 1; inspect config "x.json" as settings; '
            'require settings.string("graphics.quality") == "high"; '
            'require settings.integer("graphics.refresh_hz") >= 120; '
            'require settings.boolean("features.hdr") == true;'
        )
        ir = compile_source(source)
        self.assertEqual(
            [item.expression.value_type for item in ir.instructions if isinstance(item, RequireInstruction)],
            ["bool", "bool", "bool"],
        )

    def test_rejects_ambiguous_typed_config_key_paths(self) -> None:
        source = 'oplague 1; inspect config "x.json" as settings; require settings.string("graphics..quality") == "high";'
        with self.assertRaisesRegex(OplDiagnostic, "without empty segments"):
            compile_source(source)

    def test_rejects_typed_config_accessors_on_non_config_artifacts(self) -> None:
        source = 'oplague 1; inspect dll "x.dll" as image; require image.string("name") == "x";'
        with self.assertRaisesRegex(OplDiagnostic, "only on config artifacts"):
            compile_source(source)

    def test_rejects_unknown_typed_config_accessor(self) -> None:
        source = 'oplague 1; inspect config "x.json" as settings; require settings.number("x") > 0;'
        with self.assertRaisesRegex(OplDiagnostic, "must be string, integer or boolean"):
            compile_source(source)


class OplRuntimeTests(unittest.TestCase):
    def test_runs_json_config_and_emits_workspace_relative_report(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"graphics":{"quality":"high"},"enabled":true}', encoding="utf-8")
            program = write_program(root, config_program())
            report = run_file(program)
        self.assertEqual(report["schema"], "oplague.opl-report.v1")
        self.assertEqual(report["result"], "passed")
        self.assertEqual(report["artifacts"][0]["path"], "settings.json")
        self.assertEqual(report["artifacts"][0]["format"], "json")
        self.assertEqual(report["summary"]["checks_passed"], 1)

    def test_reads_typed_json_config_values_without_exporting_values(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text(
                '{"graphics":{"quality":"high","refresh_hz":144},"features":{"hdr":true}}',
                encoding="utf-8",
            )
            source = (
                'oplague 1; inspect config "settings.json" as settings; '
                'require settings.string("graphics.quality") == "high"; '
                'require settings.integer("graphics.refresh_hz") >= 120; '
                'require settings.boolean("features.hdr") == true;'
            )
            report = run_file(write_program(root, source))
        self.assertEqual(report["summary"]["checks_passed"], 3)
        self.assertNotIn("_config_values", report["artifacts"][0])
        self.assertNotIn("high", json.dumps(report))

    def test_typed_config_accessor_rejects_wrong_runtime_type(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"graphics":{"refresh_hz":"144"}}', encoding="utf-8")
            source = (
                'oplague 1; inspect config "settings.json" as settings; '
                'require settings.integer("graphics.refresh_hz") > 120;'
            )
            program = write_program(root, source)
            with self.assertRaisesRegex(OplDiagnostic, "is not a integer"):
                run_file(program)

    def test_typed_config_accessor_rejects_missing_key(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"graphics":{}}', encoding="utf-8")
            source = (
                'oplague 1; inspect config "settings.json" as settings; '
                'require settings.string("graphics.quality") == "high";'
            )
            program = write_program(root, source)
            with self.assertRaisesRegex(OplDiagnostic, "is missing"):
                run_file(program)

    def test_typed_config_accessors_parse_ini_scalars_without_interpolation(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.ini").write_text(
                "[graphics]\nquality=high\nrefresh_hz=144\n[features]\nhdr=true\n",
                encoding="utf-8",
            )
            source = (
                'oplague 1; inspect config "settings.ini" as settings; '
                'require settings.string("graphics.quality") == "high"; '
                'require settings.integer("graphics.refresh_hz") == 144; '
                'require settings.boolean("features.hdr") == true;'
            )
            report = run_file(write_program(root, source))
        self.assertEqual(report["summary"]["checks_passed"], 3)

    def test_fails_when_requirement_is_false(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"enabled":true}', encoding="utf-8")
            program = write_program(root, config_program(predicate="settings.value_count > 20"))
            with self.assertRaisesRegex(OplDiagnostic, "requirement failed"):
                run_file(program)

    def test_rejects_non_regular_config_artifact(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").mkdir()
            program = write_program(root, config_program())
            with self.assertRaisesRegex(OplDiagnostic, "regular file"):
                run_file(program)

    def test_enforces_per_file_byte_limit(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"a":1}', encoding="utf-8")
            source = (
                'oplague 1; workspace "bounded" { root "."; max_files 4; max_file_bytes 2; } '
                'inspect config "settings.json" as settings;'
            )
            with self.assertRaisesRegex(OplDiagnostic, "exceeds max_file_bytes"):
                run_file(write_program(root, source))

    def test_enforces_aggregate_byte_limit(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"a":1}', encoding="utf-8")
            program = write_program(root, config_program())
            with patch("oplague.lang.runtime.MAX_TOTAL_INSPECTED_BYTES", 3):
                with self.assertRaisesRegex(OplDiagnostic, "aggregate inspection limit"):
                    run_file(program)

    def test_rejects_invalid_utf8_config(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_bytes(b"\xff\xfe")
            program = write_program(root, config_program())
            with self.assertRaisesRegex(OplDiagnostic, "valid UTF-8"):
                run_file(program)

    def test_rejects_path_traversal(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            outside = root.parent / "outside.json"
            outside.write_text("{}", encoding="utf-8")
            program = write_program(root, config_program(path="../outside.json"))
            with self.assertRaisesRegex(OplDiagnostic, "parent path components"):
                run_file(program)
            outside.unlink()

    def test_rejects_ambiguous_dotted_json_keys(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text(
                '{"graphics.quality":"low","graphics":{"quality":"high"}}',
                encoding="utf-8",
            )
            program = write_program(root, config_program())
            with self.assertRaisesRegex(OplDiagnostic, "cannot be empty or contain dot"):
                run_file(program)

    def test_typed_accessor_does_not_flatten_array_values_into_scalars(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"labels":["alpha","beta"]}', encoding="utf-8")
            source = (
                'oplague 1; inspect config "settings.json" as settings; '
                'require settings.string("labels") == "alpha";'
            )
            with self.assertRaisesRegex(OplDiagnostic, "is missing"):
                run_file(write_program(root, source))

    def test_rejects_duplicate_json_keys(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"a":1,"a":2}', encoding="utf-8")
            program = write_program(root, config_program())
            with self.assertRaisesRegex(OplDiagnostic, "duplicate JSON key"):
                run_file(program)

    def test_rejects_nested_symlink(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            outside = root.parent / "outside-opl.json"
            outside.write_text("{}", encoding="utf-8")
            (root / "nested").mkdir()
            try:
                (root / "nested" / "link.json").symlink_to(outside)
            except (OSError, NotImplementedError):
                outside.unlink()
                self.skipTest("symbolic links are unavailable")
            program = write_program(root, config_program(path="nested/link.json"))
            try:
                with self.assertRaisesRegex(OplDiagnostic, "symbolic links"):
                    run_file(program)
            finally:
                outside.unlink()

    def test_inspects_inf_metadata_through_existing_adapter(self) -> None:
        inf_text = '[Version]\nSignature="$Windows NT$"\nClass=Display\nClassGuid={4D36E968-E325-11CE-BFC1-08002BE10318}\nDriverVer=01/01/2026,1.0.0.0\nCatalogFile=display.cat\n'
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "display.inf").write_text(inf_text, encoding="utf-8")
            program = write_program(
                root,
                'oplague 1; inspect inf "display.inf" as install; require install.class == "Display";',
            )
            report = run_file(program)
        self.assertEqual(report["artifacts"][0]["class"], "Display")
        self.assertEqual(report["artifacts"][0]["catalog_file"], "display.cat")

    def test_inspects_udrv_directory_and_verifies_manifest_evidence(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            package = root / "display-package"
            payload_dir = package / "payload"
            payload_dir.mkdir(parents=True)
            payload = b"synthetic-driver-evidence"
            (payload_dir / "driver.sys").write_bytes(payload)
            manifest = {
                "format": "udrv",
                "format_version": 1,
                "id": "display-driver",
                "version": "1.0.0",
                "payload": [{
                    "path": "payload/driver.sys",
                    "size": len(payload),
                    "sha256": hashlib.sha256(payload).hexdigest(),
                }],
            }
            (package / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
            program = write_program(
                root,
                'oplague 1; inspect udrv "display-package" as package; require package.files_verified > 0;',
            )
            report = run_file(program)
        self.assertEqual(report["artifacts"][0]["files_verified"], 1)
        self.assertEqual(report["artifacts"][0]["package_id"], "display-driver")

    def test_inspects_dll_imports_and_exports_without_loading_image(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "helper.dll").write_bytes(make_pe_with_symbols())
            program = write_program(
                root,
                'oplague 1; inspect dll "helper.dll" as helper; '
                'require helper.is_dll == true; '
                'require "kernel32.dll!CreateFileW" in helper.imports; '
                'require "OplEntry" in helper.exports;',
            )
            report = run_file(program)
        self.assertEqual(report["artifacts"][0]["import_libraries"], ["kernel32.dll"])
        self.assertEqual(report["artifacts"][0]["exports"], ["OplEntry"])
        self.assertEqual(report["trust_boundary"]["binary_loading"], "not_performed")

    def test_normalizes_windows_inf_architecture_decorations(self) -> None:
        self.assertEqual(_canonical_architecture("NTamd64"), "amd64")
        self.assertEqual(_canonical_architecture("NTamd64.10.0"), "amd64")
        self.assertEqual(_canonical_architecture("NTarm64"), "arm64")
        self.assertEqual(_canonical_architecture("NTx86"), "x86")

    def test_architecture_policy_fails_closed_on_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "helper.dll").write_bytes(make_pe_with_symbols())
            source = (
                'oplague 1; policy "arm-only" { mode read_only; allowed_architectures ["arm64"]; } '
                'inspect dll "helper.dll" as helper;'
            )
            program = write_program(root, source)
            with self.assertRaisesRegex(OplDiagnostic, "architecture policy does not match"):
                run_file(program)

    def test_signature_policy_fails_closed_when_authenticode_is_unavailable(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "helper.dll").write_bytes(make_pe_with_symbols())
            source = (
                'oplague 1; policy "signed-only" { mode read_only; require_signature true; } '
                'inspect dll "helper.dll" as helper;'
            )
            program = write_program(root, source)
            with self.assertRaises(OplDiagnostic) as context:
                run_file(program)
            self.assertIn("Authenticode", str(context.exception))

    def test_max_files_is_checked_before_opening_artifacts(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = (
                'oplague 1; workspace "bounded" { root "."; max_files 1; max_file_bytes 1024; } '
                'inspect config "missing-a.json" as first; inspect config "missing-b.json" as second;'
            )
            program = write_program(root, source)
            with self.assertRaisesRegex(OplDiagnostic, "exceeds max_files"):
                run_file(program)

    def test_ini_interpolation_is_disabled(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.ini").write_text("[paths]\nroot=%SYSTEMROOT%\n", encoding="utf-8")
            program = write_program(
                root,
                'oplague 1; inspect config "settings.ini" as settings; '
                'require "paths.root" in settings.keys;',
            )
            report = run_file(program)
        self.assertEqual(report["artifacts"][0]["format"], "ini")

    def test_cli_check_does_not_open_artifacts(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            program = write_program(root, config_program(path="missing.json"))
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                status = main(["check", str(program)])
        self.assertEqual(status, 0)
        self.assertIn("OPL VALID", output.getvalue())

    def test_cli_refuses_to_overwrite_an_inspected_config(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            settings = root / "settings.json"
            original = '{"enabled":true}'
            settings.write_text(original, encoding="utf-8")
            program = write_program(root, config_program())
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                status = main(["run", str(program), "--output", str(settings)])
            self.assertEqual(status, 2)
            self.assertEqual(settings.read_text(encoding="utf-8"), original)

    def test_cli_refuses_to_overwrite_a_hardlink_to_inspected_config(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            settings = root / "settings.json"
            alias = root / "same-inode.json"
            original = '{"enabled":true}'
            settings.write_text(original, encoding="utf-8")
            try:
                os.link(settings, alias)
            except OSError:
                self.skipTest("hard links are unavailable")
            program = write_program(root, config_program())
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                status = main(["run", str(program), "--output", str(alias)])
            self.assertEqual(status, 2)
            self.assertEqual(settings.read_text(encoding="utf-8"), original)

    def test_cli_refuses_to_write_report_inside_udrv_package(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            package = root / "display-package"
            payload_dir = package / "payload"
            payload_dir.mkdir(parents=True)
            payload = b"synthetic-package"
            (payload_dir / "driver.sys").write_bytes(payload)
            manifest = {
                "format": "udrv",
                "format_version": 1,
                "id": "display-driver",
                "version": "1.0.0",
                "payload": [{
                    "path": "payload/driver.sys",
                    "size": len(payload),
                    "sha256": hashlib.sha256(payload).hexdigest(),
                }],
            }
            (package / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
            program = write_program(
                root,
                'oplague 1; inspect udrv "display-package" as package; require package.files_verified > 0;',
            )
            output = package / "report.json"
            with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                status = main(["run", str(program), "--output", str(output)])
        self.assertEqual(status, 2)
        self.assertFalse(output.exists())

    def test_cli_run_writes_only_explicit_report_path(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "settings.json").write_text('{"enabled":true}', encoding="utf-8")
            program = write_program(root, config_program())
            report_path = root / "report.json"
            with contextlib.redirect_stdout(io.StringIO()):
                status = main(["run", str(program), "--output", str(report_path)])
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(status, 0)
        self.assertEqual(report["result"], "passed")


if __name__ == "__main__":
    unittest.main()
