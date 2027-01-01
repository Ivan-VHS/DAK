"""Unit tests for the shared typography registry."""
import importlib.util
import json
from pathlib import Path
import tempfile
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

    def test_all_profiles_have_real_family_names_and_specimens(self):
        for item in load_registry()["languages"]:
            with self.subTest(locale=item["locale"]):
                self.assertTrue(item["family"])
                self.assertTrue(item["font_stack"])
                self.assertTrue(item["sample"])
                self.assertIn(item["direction"], {"ltr", "rtl"})

    def test_missing_binary_payload_is_a_warning_by_default(self):
        messages = validate(load_registry(), asset_root=Path("/no-font-assets-here"))
        self.assertTrue(
            any(message.startswith("WARN: verified native/WOFF2") for message in messages)
        )
        self.assertFalse(any(message.startswith("ERROR: ") for message in messages))

    def test_strict_asset_mode_fails_without_real_font_binaries(self):
        messages = validate(
            load_registry(),
            strict_assets=True,
            asset_root=Path("/no-font-assets-here"),
        )
        self.assertTrue(
            any(message.startswith("ERROR: verified native/WOFF2") for message in messages)
        )

    def test_complete_native_and_woff2_inventory_passes(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            native = root / "native"
            web = root / "woff2"
            native.mkdir()
            web.mkdir()
            for index in range(40):
                (native / f"font-{index:02d}.ttf").write_bytes(b"font")
            for index in range(4):
                (native / f"font-{index:02d}.otf").write_bytes(b"font")
            for index in range(2):
                (native / f"collection-{index:02d}.ttc").write_bytes(b"font")
            for index in range(44):
                (web / f"font-{index:02d}.woff2").write_bytes(b"font")
            (root / "registry.json").write_text("{}", encoding="utf-8")
            (root / "PACKAGE_MANIFEST.json").write_text("{}", encoding="utf-8")

            messages = validate(load_registry(), strict_assets=True, asset_root=root)
            self.assertFalse(any(message.startswith("ERROR: ") for message in messages))

    def test_incomplete_inventory_fails_in_strict_mode(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "native").mkdir()
            (root / "woff2").mkdir()
            (root / "native" / "one.ttf").write_bytes(b"font")
            (root / "woff2" / "one.woff2").write_bytes(b"font")
            (root / "registry.json").write_text("{}", encoding="utf-8")
            (root / "PACKAGE_MANIFEST.json").write_text("{}", encoding="utf-8")

            messages = validate(load_registry(), strict_assets=True, asset_root=root)
            self.assertTrue(any(message.startswith("ERROR: expected 46") for message in messages))
            self.assertTrue(any(message.startswith("ERROR: expected 44") for message in messages))

    def test_malformed_language_registry_fails_closed(self):
        data = load_registry()
        data["languages"] = None
        messages = validate(data)
        self.assertTrue(any(message.startswith("ERROR: ") for message in messages))


if __name__ == "__main__":
    unittest.main()
