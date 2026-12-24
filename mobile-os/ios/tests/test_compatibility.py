import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).parents[1] / "verify_compatibility.py"
SPEC = importlib.util.spec_from_file_location("dak_iphone_compatibility", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


class IPhoneCompatibilityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.registry = MODULE.load_registry()
        MODULE.validate_registry(cls.registry)

    def test_unknown_target_fails_closed(self):
        result = MODULE.classify_soc(self.registry, "A99")
        self.assertEqual(result["installer_decision"], "unsupported")
        self.assertFalse(result["dual_boot_eligible"])

    def test_checkm8_families_are_research_only(self):
        for soc in ("A5", "A10", "A11"):
            with self.subTest(soc=soc):
                result = MODULE.classify_soc(self.registry, soc)
                self.assertEqual(result["installer_decision"], "research-information-only")
                self.assertFalse(result["dual_boot_eligible"])

    def test_usbliter8_families_are_research_only(self):
        for soc in ("A12", "A13"):
            with self.subTest(soc=soc):
                result = MODULE.classify_soc(self.registry, soc)
                self.assertEqual(result["boot_method"], "usbliter8-research")
                self.assertFalse(result["dual_boot_eligible"])

    def test_newer_families_are_companion_only(self):
        for soc in ("A14", "A15", "A16", "A17 Pro", "A18", "A18 Pro", "A19", "A19 Pro", "A20 Pro"):
            with self.subTest(soc=soc):
                result = MODULE.classify_soc(self.registry, soc)
                self.assertEqual(result["installer_decision"], "companion-only")
                self.assertFalse(result["dual_boot_eligible"])

    def test_model_coverage_includes_legacy_and_current_families(self):
        models = {
            model
            for profile in self.registry["profiles"]
            for model in profile["model_families"]
        }
        for model in (
            "iPhone (1st generation)",
            "iPhone 4",
            "iPhone 4S",
            "iPhone 7",
            "iPhone XS",
            "iPhone 11",
            "iPhone 16e",
            "iPhone 17e",
            "iPhone Air",
            "iPhone Duo",
        ):
            with self.subTest(model=model):
                self.assertIn(model, models)

    def test_registry_never_claims_a_persistent_iphone_boot_menu(self):
        self.assertFalse(self.registry["policy"]["persistent_boot_selector_verified"])
        for method in self.registry["boot_methods"]:
            self.assertFalse(method["persistent_alternate_os_selection"])
            self.assertFalse(method["dak_boot_verified"])

    def test_unknown_identity_is_not_persisted(self):
        denied = self.registry["installer_contract"]["prohibited_persisted_fields"]
        self.assertIn("ECID", denied)
        self.assertIn("serial_number", denied)
        self.assertIn("account_identifier", denied)


if __name__ == "__main__":
    unittest.main()
