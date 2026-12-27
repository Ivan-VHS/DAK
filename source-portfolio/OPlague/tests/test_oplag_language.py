from __future__ import annotations

import hashlib
import tempfile
import unittest
from pathlib import Path

from oplag.compiler import OplagError, build_manifest, manifest_json, parse_source, validate_references

SOURCE = """# OPLAG v1
oplag 1
project workstation.platform version "1.0.0" target "x86_64-pc-windows-msvc"
config device.inventory path "config/device.json" format json schema "schemas/device.schema.json"
driver display.adapter path "drivers/display.inf" architecture x64 hardware_id "PCI\\\\VEN_1234&DEV_5678"
library helper.native path "bin/helper.dll" architecture x64 abi win64 version 1
require device.inventory
require display.adapter
require helper.native
policy allow_driver_install false
policy allow_dll_load false
policy allow_network false
policy static_inspection_only true
policy max_file_bytes 536870912
"""


class OplagLanguageTests(unittest.TestCase):
    def test_valid_source_builds_versioned_static_manifest(self) -> None:
        manifest = build_manifest(SOURCE)
        self.assertEqual(manifest["schema"], "oplag.manifest.v1")
        self.assertEqual(manifest["language"]["id"], "oplag")
        self.assertEqual(manifest["project"]["id"], "workstation.platform")
        self.assertEqual(len(manifest["resources"]), 3)
        self.assertEqual(manifest["requirements"], ["device.inventory", "display.adapter", "helper.native"])
        self.assertEqual(manifest["dependency_order"], ["device.inventory", "display.adapter", "helper.native"])
        self.assertFalse(manifest["policy"]["allow_driver_install"])
        self.assertFalse(manifest["policy"]["allow_dll_load"])
        self.assertFalse(manifest["execution"]["native_library_loaded"])
        self.assertEqual(manifest["language"]["source_sha256"], hashlib.sha256(SOURCE.encode("utf-8")).hexdigest())

    def test_reference_example_compiles_without_runtime_side_effects(self) -> None:
        example = Path(__file__).resolve().parents[1] / "examples" / "platform.oplag"
        manifest = build_manifest(example.read_text(encoding="utf-8"))
        self.assertEqual(manifest["project"]["id"], "workstation.platform")
        self.assertEqual(len(manifest["resources"]), 3)
        self.assertEqual(manifest["execution"]["mode"], "static_inspection_only")
        self.assertFalse(manifest["execution"]["driver_install_attempted"])
        self.assertFalse(manifest["execution"]["native_library_loaded"])
        self.assertFalse(manifest["execution"]["payload_executed"])

    def test_manifest_is_byte_deterministic(self) -> None:
        self.assertEqual(manifest_json(SOURCE).encode("utf-8"), manifest_json(SOURCE).encode("utf-8"))

    def test_missing_header_and_unknown_syntax_are_rejected(self) -> None:
        with self.assertRaisesRegex(OplagError, "OPLAG-E0008"):
            parse_source('project demo version "1" target "x86_64-test"\n')
        with self.assertRaisesRegex(OplagError, "OPLAG-E0032"):
            parse_source("oplag 1\nunknown item\n")

    def test_duplicate_resource_ids_and_paths_are_rejected(self) -> None:
        duplicate_id = 'oplag 1\nproject demo version "1" target "x64-test"\nconfig a path "a.json" format json\nconfig a path "b.json" format json\n'
        duplicate_path = 'oplag 1\nproject demo version "1" target "x64-test"\nconfig a path "a.json" format json\nconfig b path "a.json" format json\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0025"):
            parse_source(duplicate_id)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0026"):
            parse_source(duplicate_path)

    def test_unknown_requirement_and_path_traversal_are_rejected(self) -> None:
        missing = 'oplag 1\nproject demo version "1" target "x64-test"\nrequire missing.resource\n'
        traversal = 'oplag 1\nproject demo version "1" target "x64-test"\nconfig a path "../outside.json" format json\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0034"):
            parse_source(missing)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0011"):
            parse_source(traversal)

    def test_policy_escalation_is_rejected(self) -> None:
        for line in ("policy allow_driver_install true", "policy allow_dll_load true", "policy allow_network true", "policy static_inspection_only false"):
            source = 'oplag 1\nproject demo version "1" target "x64-test"\n' + line + '\n'
            with self.subTest(line=line):
                with self.assertRaisesRegex(OplagError, "OPLAG-E0030"):
                    parse_source(source)

    def test_abi_architecture_mismatch_is_rejected(self) -> None:
        source = 'oplag 1\nproject demo version "1" target "x64-test"\nlibrary a path "a.dll" architecture arm64 abi win64\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0023"):
            parse_source(source)

    def test_windows_reserved_and_trailing_dot_path_components_are_rejected(self) -> None:
        for path in ("config/CON.json", "config/nested/NUL.txt", "config/trailing./device.json"):
            source = (
                'oplag 1\n'
                'project demo version "1" target "x64-test"\n'
                f'config a path "{path}" format json\n'
            )
            with self.subTest(path=path):
                with self.assertRaisesRegex(OplagError, "OPLAG-E0011"):
                    parse_source(source)

    def test_config_and_driver_extensions_are_checked(self) -> None:
        config = 'oplag 1\nproject demo version "1" target "x64-test"\nconfig a path "a.ini" format json\n'
        driver = 'oplag 1\nproject demo version "1" target "x64-test"\ndriver a path "a.exe" architecture x64\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0016"):
            parse_source(config)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0019"):
            parse_source(driver)


    def test_resource_dependencies_resolve_in_stable_prerequisite_order(self) -> None:
        source = (
            'oplag 1\\n'
            'project demo version "1" target "x64-test"\\n'
            'config app path "app.json" format json\\n'
            'library helper path "helper.dll" architecture x64 abi win64\\n'
            'config settings path "settings.json" format json\\n'
            'depends app on settings\\n'
            'depends settings on helper\\n'
        )
        manifest = build_manifest(source)
        self.assertEqual(manifest["dependency_order"], ["helper", "settings", "app"])
        resources = {item["id"]: item for item in manifest["resources"]}
        self.assertEqual(resources["settings"]["dependencies"], ["helper"])
        self.assertEqual(resources["app"]["dependencies"], ["settings"])

    def test_missing_duplicate_and_cyclic_dependencies_fail_closed(self) -> None:
        prefix = 'oplag 1\\nproject demo version "1" target "x64-test"\\n'
        declarations = (
            'config app path "app.json" format json\\n'
            'config helper path "helper.json" format json\\n'
        )
        missing = prefix + declarations + 'depends app on absent\\n'
        duplicate = prefix + declarations + 'depends app on helper\\ndepends app on helper\\n'
        cycle = prefix + declarations + 'depends app on helper\\ndepends helper on app\\n'
        with self.assertRaisesRegex(OplagError, "OPLAG-E0036"):
            parse_source(missing)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0038"):
            parse_source(duplicate)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0039"):
            parse_source(cycle)

    def test_optional_root_check_detects_missing_file(self) -> None:
        program = parse_source(SOURCE)
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(OplagError, "OPLAG-E0041"):
                validate_references(program, directory)

    def test_optional_root_check_accepts_declared_regular_files(self) -> None:
        program = parse_source(SOURCE)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for relative in ("config/device.json", "schemas/device.schema.json", "drivers/display.inf", "bin/helper.dll"):
                path = root / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"static fixture")
            validate_references(program, root)


    def test_frontend_surface_declarations_are_manifest_only(self) -> None:
        source = SOURCE + (
            'surface control_center source "control-center/index.html" '
            'language html renderer browser_dom owner reaper status legacy\n'
            'surface desktop_view source "apps/desktop/ui/app.slint" '
            'language slint renderer slint_native owner reaper status legacy\n'
        )
        manifest = build_manifest(source)
        self.assertEqual(
            manifest["surfaces"],
            [
                {
                    "id": "control_center",
                    "source": "control-center/index.html",
                    "language": "html",
                    "renderer": "browser_dom",
                    "owner": "reaper",
                    "status": "legacy",
                },
                {
                    "id": "desktop_view",
                    "source": "apps/desktop/ui/app.slint",
                    "language": "slint",
                    "renderer": "slint_native",
                    "owner": "reaper",
                    "status": "legacy",
                },
            ],
        )
        self.assertEqual(manifest["execution"]["mode"], "static_inspection_only")
        self.assertFalse(manifest["execution"]["driver_install_attempted"])
        self.assertFalse(manifest["execution"]["native_library_loaded"])
        self.assertFalse(manifest["execution"]["payload_executed"])
        self.assertFalse(manifest["execution"]["network_accessed"])

    def test_frontend_surface_duplicates_are_rejected(self) -> None:
        prefix = 'oplag 1\nproject demo version "1" target "host-ui"\n'
        duplicate_id = (
            prefix
            + 'surface same source "a.html" language html renderer browser_dom owner reaper status legacy\n'
            + 'surface same source "b.html" language html renderer browser_dom owner reaper status legacy\n'
        )
        duplicate_path = (
            prefix
            + 'surface one source "a.html" language html renderer browser_dom owner reaper status legacy\n'
            + 'surface two source "a.html" language html renderer browser_dom owner reaper status legacy\n'
        )
        with self.assertRaisesRegex(OplagError, "OPLAG-E0048"):
            parse_source(duplicate_id)
        with self.assertRaisesRegex(OplagError, "OPLAG-E0049"):
            parse_source(duplicate_path)

    def test_frontend_surface_rejects_unknown_contract_values(self) -> None:
        prefix = 'oplag 1\nproject demo version "1" target "host-ui"\n'
        cases = (
            ('surface x source "a.html" language elm renderer browser_dom owner reaper status legacy\n', "OPLAG-E0044"),
            ('surface x source "a.html" language html renderer custom_web owner reaper status legacy\n', "OPLAG-E0045"),
            ('surface x source "a.html" language html renderer browser_dom owner unknown status legacy\n', "OPLAG-E0046"),
            ('surface x source "a.html" language html renderer browser_dom owner reaper status retired\n', "OPLAG-E0047"),
            ('surface x source "a.html" language javascript renderer browser_dom owner reaper status internal\n', "OPLAG-E0050"),
        )
        for declaration, code in cases:
            with self.subTest(code=code):
                with self.assertRaisesRegex(OplagError, code):
                    parse_source(prefix + declaration)

    def test_frontend_surface_paths_are_confined_and_root_verified(self) -> None:
        traversal = (
            'oplag 1\nproject demo version "1" target "host-ui"\n'
            'surface x source "../outside.html" language html renderer browser_dom owner reaper status legacy\n'
        )
        with self.assertRaisesRegex(OplagError, "OPLAG-E0011"):
            parse_source(traversal)

        program = parse_source(
            'oplag 1\nproject demo version "1" target "host-ui"\n'
            'surface x source "ui/view.rpr" language reaper renderer reaper_ui_ir owner reaper status internal\n'
        )
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with self.assertRaisesRegex(OplagError, "OPLAG-E0041"):
                validate_references(program, root)
            (root / "ui").mkdir()
            (root / "ui" / "view.rpr").write_text("emit 1\n", encoding="utf-8")
            validate_references(program, root)


    def test_frontend_migration_example_tracks_repository_sources(self) -> None:
        root = Path(__file__).resolve().parents[1]
        example = root / "examples" / "frontend-migration.oplag"
        program = parse_source(example.read_text(encoding="utf-8"))
        manifest = build_manifest(example.read_text(encoding="utf-8"))
        self.assertEqual(len(manifest["surfaces"]), 15)
        self.assertEqual(
            {surface["status"] for surface in manifest["surfaces"]},
            {"legacy"},
        )
        validate_references(program, root)



if __name__ == "__main__":
    unittest.main()
