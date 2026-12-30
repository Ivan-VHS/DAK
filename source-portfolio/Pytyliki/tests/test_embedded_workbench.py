from __future__ import annotations

import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "desktop"))

import pytyliki_embedded as embedded


def target_descriptor() -> dict:
    return {
        "schema": embedded.TARGET_SCHEMA,
        "id": "host-test-target",
        "name": "Host compiler integration test",
        "architecture": "x86_64",
        "vendor": "test",
        "family": "test-cpu",
        "triple": "x86_64-unknown-linux-gnu",
        "abi": "sysv64",
        "word_bits": 64,
        "address_bits": 64,
        "byte_order": "little",
        "freestanding": False,
        "compiler_flags": ["-std=c11"],
        "linker_flags": [],
        "memory_regions": [
            {
                "id": "flash",
                "name": "Test program image",
                "kind": "flash",
                "origin": "0x10000000",
                "size_bytes": 2 * 1024 * 1024,
                "section_patterns": [".text*", ".rodata*", ".init_array*", ".fini_array*"],
            },
            {
                "id": "ram",
                "name": "Test RAM",
                "kind": "ram",
                "origin": "0x20000000",
                "size_bytes": 1024 * 1024,
                "reserved_bytes": 1024,
                "section_patterns": [".data*", ".bss*", ".noinit*", ".tbss*"],
            },
        ],
        "provenance": {"kind": "test-fixture", "reference": "unit-test"},
    }


def host_build_target_descriptor() -> dict:
    descriptor = target_descriptor()
    descriptor["memory_regions"] = [
        {
            "id": "host-address-space",
            "name": "Host linker address space",
            "kind": "other",
            "origin": "0x0",
            "size_bytes": 18446744073709551616,
            "section_patterns": ["*"],
        }
    ]
    return descriptor


class TargetProfileTests(unittest.TestCase):
    def test_custom_architecture_is_not_limited_to_builtin_enum(self) -> None:
        descriptor = target_descriptor()
        descriptor["id"] = "experimental-vliw-2048"
        descriptor["architecture"] = "custom-vliw-2048"
        descriptor["word_bits"] = 64
        normalized = embedded.validate_target_profile(descriptor)
        self.assertEqual(normalized["architecture"], "custom-vliw-2048")

    def test_rejects_address_space_overflow_and_overlap(self) -> None:
        descriptor = target_descriptor()
        descriptor["memory_regions"][0]["origin"] = "0xfffffffffffffff0"
        descriptor["memory_regions"][0]["size_bytes"] = 64
        with self.assertRaises(embedded.WorkbenchError):
            embedded.validate_target_profile(descriptor)

        descriptor = target_descriptor()
        descriptor["memory_regions"][1]["origin"] = "0x10000010"
        with self.assertRaises(embedded.WorkbenchError):
            embedded.validate_target_profile(descriptor)

    def test_rejects_unknown_schema(self) -> None:
        descriptor = target_descriptor()
        descriptor["schema"] = "pytyliki.processor-target.v999"
        with self.assertRaises(embedded.WorkbenchError):
            embedded.validate_target_profile(descriptor)


class ProjectTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name) / "project"

    def tearDown(self) -> None:
        self.temp.cleanup()

    def _write_target(self) -> Path:
        path = Path(self.temp.name) / "target.json"
        path.write_text(json.dumps(target_descriptor()), encoding="utf-8")
        return path

    def test_create_import_reopen_and_add_source(self) -> None:
        root, manifest = embedded.create_project(self.root, "Embedded Controller")
        self.assertTrue((root / "src" / "main.c").is_file())
        profile = embedded.import_target_profile(root, self._write_target())
        self.assertEqual(profile["id"], "host-test-target")
        root2, loaded = embedded.load_project(root / "pytyliki-project.json")
        self.assertEqual(root, root2)
        self.assertEqual(loaded["target_id"], "host-test-target")
        updated = embedded.add_source_file(root, loaded, "src/board.c")
        self.assertIn("src/board.c", updated["sources"])
        self.assertTrue((root / "src" / "board.c").is_file())

    def test_rejects_project_path_escape(self) -> None:
        root, manifest = embedded.create_project(self.root, "Path Safety")
        manifest["sources"] = ["../outside.c"]
        with self.assertRaises(embedded.WorkbenchError):
            embedded.validate_project_manifest(manifest)

    def test_rejects_symlink_escape_when_available(self) -> None:
        root, _ = embedded.create_project(self.root, "Symlink Safety")
        outside = Path(self.temp.name) / "outside.c"
        outside.write_text("int main(void) { return 0; }", encoding="utf-8")
        link = root / "src" / "escape.c"
        try:
            link.symlink_to(outside)
        except (OSError, NotImplementedError):
            self.skipTest("Symlink creation is not permitted on this platform")
        manifest = json.loads((root / "pytyliki-project.json").read_text(encoding="utf-8"))
        manifest["sources"].append("src/escape.c")
        embedded.save_project(root, manifest)
        with self.assertRaises(embedded.WorkbenchError):
            embedded.load_project(root)


class ToolchainProviderTests(unittest.TestCase):
    def test_custom_argv_provider_accepts_a_nonstandard_compiler_interface(self) -> None:
        profile = embedded.validate_toolchain_profile({
            "schema": embedded.TOOLCHAIN_SCHEMA,
            "id": "research-compiler",
            "name": "Research ISA compiler",
            "driver": "argv-template",
            "compiler": "/opt/research/bin/cc",
            "target_args": ["--target", "{target_triple}"],
            "compile_args": ["{target_args}", "--compile", "{source}", "-o", "{object}", "{compile_flags}"],
            "link_args": ["--link", "{target_args}", "{objects}", "{linker_script_args}", "{map_args}", "-o", "{output}"],
            "linker_script_args": ["--script", "{linker_script}"],
            "map_args": ["--map", "{map_file}"],
            "language_standard_flag": "--language={standard}"
        })
        self.assertEqual(profile["driver"], "argv-template")
        self.assertEqual(profile["linker_script_args"], ["--script", "{linker_script}"])
        command = embedded._build_arguments(
            profile,
            compiler="custom-cc",
            linker="custom-cc",
            source="main.c",
            obj="main.o",
            target_triple="experimental-vliw-unknown-elf",
            phase="compile",
        )
        self.assertIn("experimental-vliw-unknown-elf", command)

    def test_target_argument_template_rejects_nested_placeholders(self) -> None:
        with self.assertRaisesRegex(embedded.WorkbenchError, "may only reference"):
            embedded.validate_toolchain_profile({
                "schema": embedded.TOOLCHAIN_SCHEMA,
                "id": "bad-target-provider",
                "name": "Bad target provider",
                "driver": "argv-template",
                "compiler": "compiler",
                "target_args": ["--flags={compile_flags}"],
                "compile_args": ["{target_args}", "--compile", "{source}", "-o", "{object}"],
                "link_args": ["--link", "{target_args}", "{objects}", "-o", "{output}"]
            })

    def test_custom_argv_provider_rejects_embedded_list_placeholder(self) -> None:
        with self.assertRaisesRegex(embedded.WorkbenchError, "must occupy a complete argument"):
            embedded.validate_toolchain_profile({
                "schema": embedded.TOOLCHAIN_SCHEMA,
                "id": "broken-compiler",
                "name": "Broken provider",
                "driver": "argv-template",
                "compiler": "compiler",
                "compile_args": ["--compile", "{source}", "-o", "{object}", "--flags={compile_flags}"],
                "link_args": ["--link", "{objects}", "-o", "{output}"]
            })


class MemoryAnalysisTests(unittest.TestCase):
    def test_parse_output_sections_and_compute_each_region(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            map_path = Path(temporary) / "firmware.map"
            map_path.write_text(
                ".text           0x0000000010000000 0x00000020\n"
                " .text.main     0x0000000010000000 0x00000010\n"
                ".rodata         0x0000000010000020 0x00000008\n"
                ".data           0x0000000020000000 0x0000000c\n"
                ".bss            0x000000002000000c 0x00000014\n",
                encoding="utf-8",
            )
            sections = embedded.parse_gnu_linker_map(map_path)
        self.assertEqual([item["name"] for item in sections], [".text", ".rodata", ".data", ".bss"])
        report = embedded.analyze_memory(embedded.validate_target_profile(target_descriptor()), sections)
        self.assertEqual(report["status"], "analyzed")
        self.assertTrue(report["all_regions_fit"])
        self.assertEqual(report["regions"][0]["section_bytes"], 0x28)
        self.assertEqual(report["regions"][1]["section_bytes"], 0x20)
        self.assertEqual(report["regions"][1]["used_bytes"], 0x20 + 1024)

    def test_unmapped_sections_make_global_memory_status_partial(self) -> None:
        target = embedded.validate_target_profile(target_descriptor())
        report = embedded.analyze_memory(target, [
            {"name": ".unexpected", "address": 0x10000040, "load_address": None, "size_bytes": 64},
        ])
        self.assertEqual(report["status"], "partial")
        self.assertIsNone(report["all_regions_fit"])
        self.assertEqual(report["unmapped_sections"][0]["name"], ".unexpected")

    def test_sections_outside_declared_region_fail_the_budget(self) -> None:
        target = embedded.validate_target_profile(target_descriptor())
        report = embedded.analyze_memory(target, [
            {"name": ".text", "address": 0x30000000, "load_address": None, "size_bytes": 64},
        ])
        self.assertFalse(report["all_regions_fit"])
        flash = report["regions"][0]
        self.assertFalse(flash["fits"])
        self.assertEqual(flash["misplaced_sections"][0]["name"], ".text")

    def test_map_size_limit(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            map_path = Path(temporary) / "too-large.map"
            map_path.write_bytes(b"x" * (embedded.MAX_MAP_BYTES + 1))
            with self.assertRaises(embedded.WorkbenchError):
                embedded.parse_gnu_linker_map(map_path)


@unittest.skipUnless(shutil.which("cc") or shutil.which("gcc") or shutil.which("clang"), "host C compiler is unavailable")
class ToolchainBuildTests(unittest.TestCase):
    def test_configure_real_compiler_build_and_memory_report(self) -> None:
        compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        assert compiler is not None
        with tempfile.TemporaryDirectory() as temporary:
            root, manifest = embedded.create_project(Path(temporary) / "firmware", "Build smoke")
            target_path = Path(temporary) / "target.json"
            target_path.write_text(json.dumps(host_build_target_descriptor()), encoding="utf-8")
            embedded.import_target_profile(root, target_path)
            provider = embedded.configure_toolchain(root, compiler)
            self.assertTrue(provider["version"])
            report = embedded.build_project(root)
            self.assertTrue(report["success"], json.dumps(report, indent=2))
            self.assertTrue((root / report["artifact"]["path"]).is_file())
            self.assertEqual(report["memory"]["status"], "analyzed")
            self.assertIsNotNone(report["memory"]["all_regions_fit"])
            self.assertTrue((root / "build" / "build-report.json").is_file())
            self.assertTrue(report["commands"])
            self.assertTrue(all(isinstance(command, list) for command in report["commands"]))

    def test_build_rejects_output_directory_symlink_escape(self) -> None:
        compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        assert compiler is not None
        with tempfile.TemporaryDirectory() as temporary:
            root, _ = embedded.create_project(Path(temporary) / "firmware", "Output path safety")
            target_path = Path(temporary) / "target.json"
            target_path.write_text(json.dumps(target_descriptor()), encoding="utf-8")
            embedded.import_target_profile(root, target_path)
            embedded.configure_toolchain(root, compiler)
            outside = Path(temporary) / "outside-output"
            outside.mkdir()
            output_link = root / "build" / "bin"
            try:
                output_link.symlink_to(outside, target_is_directory=True)
            except (OSError, NotImplementedError):
                self.skipTest("Symlink creation is not permitted on this platform")
            with self.assertRaisesRegex(embedded.WorkbenchError, "escapes its workspace"):
                embedded.build_project(root)

    def test_missing_provider_fails_clearly(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root, _ = embedded.create_project(Path(temporary) / "firmware", "No toolchain")
            target_path = Path(temporary) / "target.json"
            target_path.write_text(json.dumps(target_descriptor()), encoding="utf-8")
            embedded.import_target_profile(root, target_path)
            with self.assertRaisesRegex(embedded.WorkbenchError, "No toolchain is configured"):
                embedded.build_project(root)


if __name__ == "__main__":
    unittest.main()
