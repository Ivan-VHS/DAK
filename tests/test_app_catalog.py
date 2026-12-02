from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]


def load_json(relative_path: str) -> dict:
    with (ROOT / relative_path).open(encoding="utf-8") as stream:
        return json.load(stream)


class ApplicationCatalogTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = load_json("catalogs/preinstalled-applications.v1.json")
        cls.schema = load_json("schemas/preinstalled-applications.v1.schema.json")

    def test_catalog_matches_its_schema(self) -> None:
        Draft202012Validator.check_schema(self.schema)
        Draft202012Validator(
            self.schema, format_checker=FormatChecker()
        ).validate(self.catalog)

    def test_all_twenty_one_first_party_applications_are_present(self) -> None:
        expected = {
            "cockos", "kavun", "ka-bon", "gloverty", "po", "illidia", "unify",
            "sestem", "setupup", "orriganize", "abriganza", "olaab", "concrete-thump",
            "seu-beu", "love-il", "poi", "poi-2", "po-2", "gamecharager", "exedotexe", "jora",
        }
        actual = {item["id"] for item in self.catalog["applications"]}
        self.assertEqual(actual, expected)
        self.assertEqual(len(self.catalog["applications"]), 21)

    def test_jora_is_a_user_space_factory_with_explicit_boundaries(self) -> None:
        app = next(item for item in self.catalog["applications"] if item["id"] == "jora")
        self.assertIn("component_formula_parser", app["capabilities"])
        self.assertTrue(any("No public store backend" in item for item in app["boundaries"]))
        self.assertEqual(app["prototype_status"], "partial")

    def test_native_shell_and_application_maturity_are_not_conflated(self) -> None:
        self.assertEqual(self.catalog["maturity_status"], "specified")
        native_shell = self.catalog["native_shell"]
        self.assertEqual(native_shell["maturity_status"], "implemented")
        self.assertEqual(native_shell["runtime"], "pyside6")
        self.assertIn("not the DuckOS compositor", native_shell["scope"])
        for app in self.catalog["applications"]:
            expected_maturity = "partial" if app["id"] == "jora" else "specified"
            self.assertEqual(app["maturity_status"], expected_maturity)
            self.assertEqual(app["prototype_status"], "partial")

    def test_every_workflow_has_valid_endpoints_and_user_consent(self) -> None:
        app_ids = {item["id"] for item in self.catalog["applications"]}
        self.assertEqual(len(self.catalog["workflows"]), 10)
        for workflow in self.catalog["workflows"]:
            self.assertIn(workflow["source"], app_ids)
            self.assertIn(workflow["target"], app_ids)
            self.assertTrue(workflow["user_consent_required"])

    def test_unify_transfer_schema_and_bounds_are_registered(self) -> None:
        transfer_schema = load_json("schemas/unify.transfer.v1.schema.json")
        Draft202012Validator.check_schema(transfer_schema)
        contract = next(
            item for item in self.catalog["interfaces"]
            if item["id"] == "unify.transfer.v1"
        )
        self.assertEqual(contract["schema"], "schemas/unify.transfer.v1.schema.json")
        self.assertEqual(contract["max_package_bytes"], 20 * 1024 * 1024)
        self.assertEqual(contract["max_clip_bytes"], 12 * 1024 * 1024)

    def test_native_shell_files_and_documentation_targets_exist(self) -> None:
        expected_paths = [
            "duckos/mora/native_ui.py",
            "duckos/mora/qt_ui.py",
            "duckos/mora/model.py",
            "duckos/mora/data/apps.json",
            "duckos/mora/data/commons-catalog.json",
            "duckos/mora/data/gui-toolkits.json",
            "docs/PREINSTALLED_APPLICATIONS.md",
            "docs/UNIFY_TRANSFER_FORMAT_V1.md",
            "schemas/unify.transfer.v1.schema.json",
            "catalogs/dak-base-applications.v1.yaml",
            "docs/BEELZEBUB_AV.md",
            "schemas/beelzebub.scan-report.v1.schema.json",
        ]
        for relative in expected_paths:
            with self.subTest(path=relative):
                self.assertTrue((ROOT / relative).is_file(), relative)

    def test_native_launcher_registry_mentions_all_application_names(self) -> None:
        registry = load_json("mora/apps.json")
        expected = {"kabon" if item["id"] == "ka-bon" else item["id"] for item in self.catalog["applications"]}
        actual = {item["id"] for item in registry["built_in_apps"]}
        self.assertTrue(expected.issubset(actual))
        self.assertTrue(all(item.get("runtime") == "pyside6" for item in registry["built_in_apps"]))
        native_source = (ROOT / "duckos/mora/native_ui.py").read_text(encoding="utf-8")
        self.assertIn("PySide6", native_source)
        qt_source = (ROOT / "duckos/mora/qt_ui.py").read_text(encoding="utf-8")
        self.assertIn("QApplication", qt_source)
        self.assertIn("QMainWindow", qt_source)
        self.assertNotIn("tkinter", qt_source.casefold())
        for name in (
            "Cockos", "Kavun", "Ka-bon", "Gloverty", "Po", "Illidia", "Unify",
            "Sestem", "SetupUP", "Orriganize", "Abriganza", "Olaab",
            "Concrete Thump", "Seu-Beu", "Love-IL", "Poi", "Poi-2",
            "Po-2", "GameCharager", "EXEdotEXE", "Beelzebub AV",
        ):
            with self.subTest(app=name):
                self.assertIn(name, desktop + app_source)
        self.assertIn('id="extension-app-grid"', desktop)
        self.assertIn("EXTENSION_STORAGE_PREFIX", app_source)
        self.assertIn('case "news":', app_source)
        self.assertIn("initializeNewsPanel", app_source)
        self.assertIn("GDELT DOC 2.0", (ROOT / "mora/news.js").read_text(encoding="utf-8"))

    def test_beelzebub_report_schema_and_native_security_boundaries(self) -> None:
        report_schema = load_json("schemas/beelzebub.scan-report.v1.schema.json")
        Draft202012Validator.check_schema(report_schema)
        app = next(item for item in self.catalog["applications"] if item["id"] == "beelzebub-av")
        self.assertEqual(app["maturity_status"], "partial")
        self.assertIn("user_approved_file_quarantine", app["capabilities"])
        self.assertTrue(any("kernel minifilter" in value for value in app["boundaries"]))
        self.assertIn("security.executable-to-beelzebub-av.v1", {item["id"] for item in self.catalog["workflows"]})

    def test_dak_catalog_is_present_and_remains_design_only(self) -> None:
        catalog = (ROOT / "catalogs/dak-base-applications.v1.yaml").read_text(encoding="utf-8")
        self.assertIn("status: design", catalog)
        self.assertIn("id: dak.settings", catalog)
        for app_id in (
            "sestem", "setupup", "orriganize", "abriganza", "olaab",
            "concrete-thump", "seu-beu", "love-il", "poi", "poi-2",
            "po-2", "gamecharager", "exedotexe", "beelzebub-av",
        ):
            with self.subTest(app=app_id):
                self.assertIn("id: dak." + app_id, catalog)


if __name__ == "__main__":
    unittest.main()
