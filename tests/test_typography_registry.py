"""Unit tests for the shared typography registry."""
import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
VALIDATOR_PATH = ROOT / "scripts" / "validate_typography.py"
SPEC = importlib.util.spec_from_file_location("typography_validator", VALIDATOR_PATH)
if SPEC is None or SPEC.loader is None:
    raise RuntimeError(f"cannot load validator module from {VALIDATOR_PATH}")
VALIDATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(VALIDATOR)

load_registry = VALIDATOR.load_registry
validate = VALIDATOR.validate


class TypographyRegistryTests(unittest.TestCase):
    def test_exactly_fifteen_unique_locales(self):
        data = load_registry()
        self.assertEqual(data["language_profile_count"], 15)
        self.assertEqual(len(data["languages"]), 15)
        self.assertEqual(len({item["locale"] for item in data["languages"]}), 15)

    def test_all_profiles_have_a_fallback_stack_and_specimen(self):
        for item in load_registry()["languages"]:
            with self.subTest(locale=item["locale"]):
                self.assertTrue(item["font_stack"])
                self.assertTrue(item["sample"])
                self.assertIn(item["direction"], {"ltr", "rtl"})

    def test_registry_reports_missing_binaries_as_a_warning(self):
        messages = validate(load_registry())
        self.assertTrue(
            any(message.startswith("WARN: no TTF/OTF/WOFF/WOFF2") for message in messages)
        )
        self.assertFalse(any(message.startswith("ERROR: ") for message in messages))

    def test_strict_asset_mode_fails_without_real_font_binaries(self):
        messages = validate(load_registry(), strict_assets=True)
        self.assertTrue(
            any(message.startswith("ERROR: no TTF/OTF/WOFF/WOFF2") for message in messages)
        )

    def test_malformed_language_registry_fails_closed(self):
        data = load_registry()
        data["languages"] = None
        messages = validate(data)
        self.assertTrue(any(message.startswith("ERROR: ") for message in messages))


if __name__ == "__main__":
    unittest.main()
