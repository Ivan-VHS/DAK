"""Unit tests for the shared typography registry."""
import unittest

from scripts.validate_typography import load_registry, validate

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

    def test_registry_reports_missing_binaries_honestly(self):
        data = load_registry()
        self.assertEqual(data["binary_delivery"]["located_font_files"], 0)
        self.assertTrue(any("not vendored" in warning for warning in validate(data)))

if __name__ == "__main__":
    unittest.main()
