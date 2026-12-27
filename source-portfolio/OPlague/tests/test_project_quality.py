from __future__ import annotations

import math
import unittest

from tools.project_quality import (
    AXIS_ALIASES,
    DEFAULT_PROFILE,
    FormulaContract,
    MarketingClaim,
    ProjectQualityProfile,
    RecognitionEvidence,
    RoundingMode,
    validate_project_profile,
    validate_slug,
)


class ProjectQualityTests(unittest.TestCase):
    def profile(self) -> ProjectQualityProfile:
        formula = FormulaContract(
            formula_id="device.metric.normalized.v1",
            unit="ratio",
            precision="binary64",
            rounding=RoundingMode.NEAREST_EVEN,
            absolute_tolerance=1e-12,
            relative_tolerance=1e-10,
        )
        return ProjectQualityProfile(
            specialization_id="read-only-device-inspection",
            scope=("inventory", "offline-package-inspection"),
            exclusions=("driver-installation", "payload-execution"),
            audience="operator",
            tone="respectful",
            urgency="informational",
            consent_required=True,
            uncertainty_explicit=True,
            canonical_name="OPlague",
            slug="oplague",
            value_proposition="Inspect device and package evidence before any maintenance action.",
            claims=(
                MarketingClaim(
                    claim_id="read-only-inspection",
                    statement="Package payloads are not executed.",
                    evidence_refs=("tools/udrv_inspector.py", "tests/test_udrv_inspector.py"),
                ),
            ),
            formulas=(formula,),
        )

    def test_each_axis_has_twenty_synonyms(self) -> None:
        self.assertEqual(len(AXIS_ALIASES), 6)
        for axis, aliases in AXIS_ALIASES.items():
            with self.subTest(axis=axis):
                self.assertEqual(len(aliases), 20)
                self.assertEqual(len(set(aliases)), 20)

    def test_valid_project_profile(self) -> None:
        profile = self.profile()
        validate_project_profile(profile)
        validate_project_profile(DEFAULT_PROFILE)
        self.assertEqual(DEFAULT_PROFILE.slug, "oplague")

    def test_scope_must_have_explicit_inclusions_and_exclusions(self) -> None:
        profile = self.profile()
        with self.assertRaisesRegex(ValueError, "scope"):
            validate_project_profile(profile.__class__(**{**profile.__dict__, "scope": ()}))

    def test_interaction_policy_requires_consent_and_uncertainty(self) -> None:
        profile = self.profile()
        invalid = profile.__class__(**{**profile.__dict__, "consent_required": False})
        with self.assertRaisesRegex(ValueError, "consent"):
            validate_project_profile(invalid)

    def test_marketing_claim_requires_evidence_references(self) -> None:
        profile = self.profile()
        claim = MarketingClaim("claim", "A claim without proof", ())
        invalid = profile.__class__(**{**profile.__dict__, "claims": (claim,)})
        with self.assertRaisesRegex(ValueError, "evidence"):
            validate_project_profile(invalid)

    def test_recognition_requires_source_sample_and_window(self) -> None:
        profile = self.profile()
        measured = RecognitionEvidence("survey-q4", 120, 30, 0.42)
        validate_project_profile(profile.__class__(**{**profile.__dict__, "recognition": measured}))
        missing_source = RecognitionEvidence("", 120, 30, 0.42)
        invalid = profile.__class__(**{**profile.__dict__, "recognition": missing_source})
        with self.assertRaisesRegex(ValueError, "recognition"):
            validate_project_profile(invalid)
        self.assertIsNone(profile.recognition)

    def test_formula_contract_rejects_non_finite_and_tolerance_violations(self) -> None:
        formula = self.profile().formulas[0]
        self.assertTrue(formula.matches(1.0, 1.0 + 1e-11))
        self.assertFalse(formula.matches(math.nan, 1.0))
        self.assertFalse(formula.matches(math.inf, 1.0))
        invalid = FormulaContract("bad", "MHz", "binary64", RoundingMode.NEAREST_EVEN, -1.0, 0.0)
        with self.assertRaisesRegex(ValueError, "tolerance"):
            invalid.validate()

        binary32 = FormulaContract("f32", "ratio", "binary32", RoundingMode.NEAREST_EVEN, 0.0, 0.0)
        self.assertTrue(binary32.matches(0.5, 0.5))
        self.assertFalse(binary32.matches(0.1, 0.1))

        decimal128 = FormulaContract("decimal", "ratio", "decimal128", RoundingMode.NEAREST_EVEN, 0.0, 0.0)
        self.assertFalse(decimal128.matches(1.0, 1.0))

        exact_integer = FormulaContract("integer", "count", "exact_integer", RoundingMode.NEAREST_EVEN, 0.0, 0.0)
        self.assertTrue(exact_integer.matches(17, 17))
        self.assertFalse(exact_integer.matches(17.5, 17))
        self.assertFalse(exact_integer.matches(1 << 54, 1 << 54))
        invalid_exact = FormulaContract("invalid-integer", "count", "exact_integer",
                                        RoundingMode.NEAREST_EVEN, 1e-9, 0.0)
        with self.assertRaisesRegex(ValueError, "zero tolerances"):
            invalid_exact.validate()

    def test_slug_is_canonical(self) -> None:
        self.assertTrue(validate_slug("oplague-device-lab"))
        for value in ("", "-oplague", "oplague-", "OPlague", "two--words", "two words"):
            with self.subTest(value=value):
                self.assertFalse(validate_slug(value))


if __name__ == "__main__":
    unittest.main()
