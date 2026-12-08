from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / "apps" / "seamvault"


class SeamvaultContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.contract = json.loads((PACKAGE / "application.contract.json").read_text(encoding="utf-8"))
        cls.catalog = json.loads((ROOT / "catalogs/preinstalled-applications.v1.json").read_text(encoding="utf-8"))
        cls.registry = json.loads((ROOT / "mora/apps.json").read_text(encoding="utf-8"))

    def test_application_contract_is_versioned_and_partial(self) -> None:
        self.assertEqual(self.contract["id"], "seamvault")
        self.assertEqual(self.contract["version"], "1.0.0")
        self.assertEqual(self.contract["release_code"], "SV-100-OMEGA")
        self.assertEqual(self.contract["maturity"], "partial")
        self.assertEqual(self.contract["runtime"]["domain_policy"], "Reaper source contract")

    def test_every_declared_source_file_exists(self) -> None:
        for relative in self.contract["source_files"]:
            with self.subTest(path=relative):
                self.assertTrue((PACKAGE / relative).is_file(), relative)
        for relative in (
            "build.py",
            "release.py",
            "README.md",
            "core/pact_core.rpr",
            "core/vault_ledger.rpr",
            "shell/desktop_shell.rpr",
            "shell/mobile_shell.rpr",
            "app/seamvault.rpr",
            "tests/conformance.rpr",
        ):
            with self.subTest(path=relative):
                self.assertTrue((PACKAGE / relative).is_file(), relative)

    def test_reaper_core_keeps_effects_out_of_the_domain(self) -> None:
        core = (PACKAGE / "core" / "pact_core.rpr").read_text(encoding="utf-8")
        ledger = (PACKAGE / "core" / "vault_ledger.rpr").read_text(encoding="utf-8")
        self.assertIn("export craft adjudicate_pact", core)
        self.assertIn("export craft fulfill_pact", core)
        self.assertIn("export craft ledger_bind_result", ledger)
        self.assertNotIn("write_json", core + ledger)
        self.assertNotIn("emit ", core + ledger)

    def test_capsule_boundaries_are_explicit(self) -> None:
        boundaries = self.contract["invariants"]
        self.assertTrue(any("SHA-256" in item and "does not authenticate" in item for item in boundaries))
        effects = self.contract["effects"]
        self.assertFalse(effects["ambient_filesystem"])
        self.assertFalse(effects["ambient_network"])
        self.assertFalse(effects["ambient_process"])
        self.assertFalse(effects["automatic_sync"])

    def test_dak_catalogs_and_mora_registry_include_seamvault(self) -> None:
        application = next(item for item in self.catalog["applications"] if item["id"] == "seamvault")
        self.assertEqual(application["maturity_status"], "partial")
        self.assertIn("create_and_seal_pacts", application["capabilities"])
        self.assertTrue(any("does not authenticate the author" in item for item in application["boundaries"]))
        registered = next(item for item in self.registry["built_in_apps"] if item["id"] == "seamvault")
        self.assertEqual(registered["panel"], "mora/app.js#seamvault")
        package_catalog = (ROOT / "catalogs/dak-base-applications.v1.yaml").read_text(encoding="utf-8")
        self.assertIn("id: dak.seamvault", package_catalog)
        self.assertIn("dak.seamvault.v1", package_catalog)

    def test_mora_has_a_local_only_capsule_adapter(self) -> None:
        source = (ROOT / "ecosystem" / "mora" / "seamvault.js").read_text(encoding="utf-8")
        panel = (ROOT / "ecosystem" / "mora" / "app.js").read_text(encoding="utf-8")
        html = (ROOT / "ecosystem" / "mora" / "index.html").read_text(encoding="utf-8")
        worker = (ROOT / "ecosystem" / "mora" / "service-worker.js").read_text(encoding="utf-8")
        self.assertIn("cryptoApi.subtle.digest", source)
        self.assertIn("exportCapsule", source)
        self.assertIn("importCapsule", source)
        self.assertIn("initializeSeamvaultPanel", panel)
        self.assertIn('data-app="seamvault"', html)
        self.assertIn("./seamvault.js", worker)


if __name__ == "__main__":
    unittest.main()
