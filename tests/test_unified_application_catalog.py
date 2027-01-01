from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator, FormatChecker

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_IDS = {
    "dak.settings", "dak.files", "dak.calendar", "dak.clock", "dak.notes",
    "dak.tasks", "dak.calculator", "dak.browser", "dak.news", "dak.mail",
    "dak.contacts", "dak.gallery", "dak.media", "dak.editor",
    "dak.system-tools", "dak.software-center",
    "cockos", "kavun", "kabon", "gloverty", "po", "illidia", "unify",
    "sestem", "setupup", "orriganize", "seamvault", "abriganza", "olaab",
    "concrete-thump", "seu-beu", "love-il", "poi", "poi-2", "po-2",
    "gamecharager", "beelzebub-av", "jora", "exedotexe",
    "red-sparrow", "mora-ai", "security", "updates", "runtime", "workspace",
    "provenance", "mora-boost", "desktop", "mora-commons", "potreby", "mora-office",
}


def read_json(relative: str) -> dict:
    return json.loads((ROOT / relative).read_text(encoding="utf-8"))


def yaml_app_ids(source: str) -> set[str]:
    ids = re.findall(r"^\s+- id:\s*([^\s#]+)", source, re.MULTILINE)
    return {canonical_id(value.removeprefix("dak.")) for value in ids}


def canonical_id(value: str) -> str:
    aliases = {
        "settings": "dak.settings",
        "files": "dak.files",
        "calendar": "dak.calendar",
        "clock": "dak.clock",
        "notes": "dak.notes",
        "tasks": "dak.tasks",
        "calculator": "dak.calculator",
        "browser": "dak.browser",
        "news": "dak.news",
        "mail": "dak.mail",
        "contacts": "dak.contacts",
        "gallery": "dak.gallery",
        "media": "dak.media",
        "editor": "dak.editor",
        "system-tools": "dak.system-tools",
        "software-center": "dak.software-center",
        "ka-bon": "kabon",
    }
    return aliases.get(value, value)


class UnifiedApplicationCatalogTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = read_json("catalogs/duck-applications.v1.json")
        cls.schema = read_json("schemas/duck-application-catalog.v1.schema.json")

    def test_catalog_matches_schema_and_has_exactly_fifty_one_unique_applications(self) -> None:
        Draft202012Validator.check_schema(self.schema)
        Draft202012Validator(
            self.schema, format_checker=FormatChecker()
        ).validate(self.catalog)
        apps = self.catalog["applications"]
        ids = [app["id"] for app in apps]
        self.assertEqual(len(ids), 51)
        self.assertEqual(len(set(ids)), 51)
        self.assertEqual(set(ids), EXPECTED_IDS)
        self.assertEqual(self.catalog["total_applications"], 51)

    def test_every_app_has_the_same_complete_manifest_contract(self) -> None:
        required = {
            "id", "name", "version", "api_version", "domain", "category",
            "capabilities", "operations", "data_scope", "network_policy",
            "sandbox_profile", "resource_budget", "required_services",
            "surfaces", "release_state", "evidence", "release_blockers",
        }
        for app in self.catalog["applications"]:
            with self.subTest(app=app["id"]):
                self.assertTrue(required.issubset(app))
                self.assertTrue(app["capabilities"])
                self.assertTrue(app["operations"])
                self.assertTrue(app["sandbox_profile"])
                self.assertGreater(app["resource_budget"]["memory_limit_bytes"], 0)
                self.assertGreater(app["resource_budget"]["max_request_bytes"], 0)
                self.assertTrue(app["evidence"])
                for source in app["evidence"]:
                    self.assertTrue((ROOT / source).is_file(), source)

    def test_all_existing_catalogues_are_views_of_the_same_registry(self) -> None:
        views = self.catalog["views"]
        runtime = (ROOT / "applications/runtime.rpr").read_text(encoding="utf-8")
        runtime_ids = {
            canonical_id(value)
            for value in re.findall(r'^\s*\["([^"]+)",', runtime, re.MULTILINE)
        }
        self.assertEqual(runtime_ids, EXPECTED_IDS)

        mora = read_json("mora/apps.json")
        mora_ids = {canonical_id(app["id"]) for app in mora["built_in_apps"]}
        self.assertEqual(mora_ids, set(views["mora"]["ids"]))
        self.assertEqual(len(mora_ids), len(mora["built_in_apps"]))
        office_app = next(app for app in mora["built_in_apps"] if app["id"] == "mora-office")
        self.assertEqual(office_app["execution_surface"], "native-workbench")
        self.assertEqual(office_app["panel"], "native:office-suite")

        base_yaml = (ROOT / "catalogs/dak-base-applications.v1.yaml").read_text(encoding="utf-8")
        self.assertEqual(yaml_app_ids(base_yaml), set(views["dak_base"]["ids"]))

        preinstalled = read_json("catalogs/preinstalled-applications.v1.json")
        preinstalled_ids = {canonical_id(app["id"]) for app in preinstalled["applications"]}
        self.assertEqual(len(preinstalled["applications"]), 22)
        self.assertEqual(preinstalled_ids, set(views["preinstalled"]["ids"]))

        system_apps = read_json("catalogs/system-applications.v1.json")
        alias_targets = {entry["target"] for entry in self.catalog["system_utility_aliases"]}
        self.assertEqual(len(system_apps["applications"]), 15)
        self.assertEqual(alias_targets, set(views["system_utility_targets"]))

    def test_legacy_aliases_resolve_to_one_canonical_identity(self) -> None:
        ids = {app["id"] for app in self.catalog["applications"]}
        alias_names = [entry["alias"] for entry in self.catalog["aliases"]]
        self.assertEqual(len(alias_names), len(set(alias_names)))
        for entry in self.catalog["aliases"]:
            self.assertIn(entry["target"], ids)
            self.assertNotIn(entry["alias"], ids)

    def test_ten_cross_app_workflows_are_versioned_and_consent_gated(self) -> None:
        ids = {app["id"] for app in self.catalog["applications"]}
        workflows = self.catalog["workflows"]
        self.assertEqual(len(workflows), 10)
        self.assertEqual(len({item["id"] for item in workflows}), 10)
        for workflow in workflows:
            self.assertIn(workflow["source"], ids)
            self.assertIn(workflow["target"], ids)
            self.assertTrue(workflow["user_consent_required"])
            self.assertLessEqual(workflow["max_payload_bytes"], 65536)

    def test_reaper_payload_router_covers_all_fifty_one_applications(self) -> None:
        source = (ROOT / "applications/domain_contracts.rpr").read_text(encoding="utf-8")
        for app_id in EXPECTED_IDS:
            with self.subTest(app=app_id):
                self.assertIn(f'when app == "{app_id}"', source)

    def test_system_utility_names_are_aliases_not_extra_apps(self) -> None:
        alias_ids = {entry["alias"] for entry in self.catalog["system_utility_aliases"]}
        self.assertEqual(len(alias_ids), 15)
        self.assertTrue(alias_ids.isdisjoint(EXPECTED_IDS))
        self.assertTrue(all(entry["target"] in EXPECTED_IDS for entry in self.catalog["system_utility_aliases"]))


if __name__ == "__main__":
    unittest.main()
