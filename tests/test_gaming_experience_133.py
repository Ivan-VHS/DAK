from __future__ import annotations

import json
import unittest
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "docs" / "DAK_GAMING_EXPERIENCE_133.md"
SCHEMA = ROOT / "schemas" / "dak.gaming-profile.v1.schema.json"
SAMPLE = ROOT / "contracts" / "dak.gaming-profile.v1.json"


class DakGamingExperienceContractTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.schema = json.loads(SCHEMA.read_text(encoding="utf-8"))
        cls.sample = json.loads(SAMPLE.read_text(encoding="utf-8"))
        Draft202012Validator.check_schema(cls.schema)
        cls.validator = Draft202012Validator(cls.schema)

    def test_catalogue_has_exactly_133_sequential_unique_functions(self) -> None:
        numbers: list[int] = []
        for line in DOC.read_text(encoding="utf-8").splitlines():
            if not line.startswith("|"):
                continue
            cells = line.strip("|").split("|")
            if cells and cells[0].strip().isdigit():
                numbers.append(int(cells[0].strip()))
        self.assertEqual(numbers, list(range(1, 134)))
        self.assertEqual(len(set(numbers)), 133)

    def test_default_profile_is_valid_and_provider_effects_are_off(self) -> None:
        self.validator.validate(self.sample)
        self.assertFalse(self.sample["provider_effects_enabled"])
        self.assertFalse(self.sample["telemetry_opt_in"])
        self.assertFalse(self.sample["overlay_enabled"])
        self.assertEqual(self.sample["schema_version"], "dak.gaming-profile.v1")

    def test_unknown_fields_are_rejected(self) -> None:
        invalid = dict(self.sample)
        invalid["kernel_tdp_override"] = 35
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_provider_effects_cannot_be_enabled_in_v1(self) -> None:
        invalid = dict(self.sample)
        invalid["provider_effects_enabled"] = True
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_unknown_modes_and_out_of_range_values_are_rejected(self) -> None:
        invalid = dict(self.sample)
        invalid["mode"] = "turbo-unlimited"
        self.assertTrue(list(self.validator.iter_errors(invalid)))
        invalid = dict(self.sample)
        invalid["fps_cap_hz"] = 1201
        self.assertTrue(list(self.validator.iter_errors(invalid)))
        invalid = dict(self.sample)
        invalid["render_scale_permille"] = 2500
        self.assertTrue(list(self.validator.iter_errors(invalid)))

    def test_schema_disallows_missing_required_preferences(self) -> None:
        invalid = dict(self.sample)
        del invalid["telemetry_opt_in"]
        self.assertTrue(list(self.validator.iter_errors(invalid)))


if __name__ == "__main__":
    unittest.main()
