from __future__ import annotations

import base64
import io
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1].parent))
from ai.server import (
    ALLOWED_CATEGORIES,
    FashnLocalEngine,
    MoiPolicyError,
    MoiRequestError,
    allowed_origin,
    decode_image_asset,
    validate_request_consent,
    validate_try_on_options,
)


class MoiRequestContractTests(unittest.TestCase):
    def test_exact_local_origins_are_allowed(self) -> None:
        origins = ("http://127.0.0.1:4173", "http://localhost:4173")
        self.assertTrue(allowed_origin(origins[0], origins))
        self.assertTrue(allowed_origin(origins[1], origins))

    def test_remote_and_unconfigured_origins_are_rejected(self) -> None:
        origins = ("http://127.0.0.1:4173",)
        self.assertFalse(allowed_origin("https://127.0.0.1:4173", origins))
        self.assertFalse(allowed_origin("http://127.0.0.1:9999", origins))
        self.assertFalse(allowed_origin("https://example.com", origins))
        self.assertFalse(allowed_origin("null", origins))

    def test_all_three_supported_categories_are_valid(self) -> None:
        for category in ALLOWED_CATEGORIES:
            with self.subTest(category=category):
                selected, garment_type, steps, seed, garment_source = validate_try_on_options({"category": category})
                self.assertEqual(selected, category)
                self.assertEqual(garment_type, "flat-lay")
                self.assertEqual(steps, 20)
                self.assertEqual(seed, 42)
                self.assertEqual(garment_source, "photograph")

    def test_untrusted_options_are_rejected(self) -> None:
        for payload in (
            {"category": "other"},
            {"category": "tops", "garment_photo_type": "unknown"},
            {"category": "tops", "num_timesteps": 19},
            {"category": "tops", "num_timesteps": True},
            {"category": "tops", "seed": -1},
            {"category": "tops", "seed": True},
            {"category": "tops", "garment_source": "remote_url"},
        ):
            with self.subTest(payload=payload), self.assertRaises(MoiRequestError):
                validate_try_on_options(payload)

    def test_catalog_svg_reference_is_an_explicit_supported_source(self) -> None:
        values = validate_try_on_options({
            "category": "tops",
            "garment_source": "catalog_svg_reference",
        })
        self.assertEqual(values[4], "catalog_svg_reference")

    def test_every_consent_gate_is_required(self) -> None:
        good = {"local_consent": True, "adult_subject": True, "photo_rights_confirmed": True}
        validate_request_consent(good)
        for missing in good:
            invalid = dict(good)
            invalid[missing] = False
            with self.subTest(missing=missing), self.assertRaises(MoiRequestError):
                validate_request_consent(invalid)

    @staticmethod
    def png_base64(width: int = 480, height: int = 600) -> str:
        buffer = io.BytesIO()
        Image.new("RGB", (width, height), (24, 24, 24)).save(buffer, format="PNG")
        return base64.b64encode(buffer.getvalue()).decode("ascii")

    def test_valid_person_photo_is_decoded_and_bounded(self) -> None:
        asset = decode_image_asset(self.png_base64(), "image/png", is_person=True)
        self.assertEqual(asset.image.size, (480, 600))
        self.assertEqual(asset.mime_type, "image/png")

    def test_mime_signature_mismatch_is_rejected(self) -> None:
        with self.assertRaises(MoiRequestError):
            decode_image_asset(self.png_base64(), "image/jpeg", is_person=True)

    def test_oversized_pixel_area_is_rejected(self) -> None:
        with self.assertRaises(MoiRequestError):
            decode_image_asset(self.png_base64(6000, 6000), "image/png", is_person=True)

    def test_model_status_distinguishes_installed_from_loaded(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            engine = FashnLocalEngine(Path(directory), research_evaluation_allowed=True, allow_cpu=True)
            status = engine.status()
            self.assertFalse(status["ready"])
            self.assertFalse(status["can_infer"])
            self.assertIn(status["runtime_state"], {"runtime_missing", "weights_missing"})

    def test_parser_license_gate_is_closed_by_default(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            engine = FashnLocalEngine(Path(directory), research_evaluation_allowed=False, allow_cpu=True)
            status = engine.status()
            self.assertFalse(status["ready"])
            self.assertFalse(status["can_infer"])
            self.assertEqual(status["runtime_state"], "license_blocked")
            with self.assertRaises(MoiPolicyError):
                engine._require_policy()

    def test_url_is_not_accepted_as_a_local_image_payload(self) -> None:
        with self.assertRaises(MoiRequestError):
            decode_image_asset("https://example.com/person.jpg", "image/jpeg", is_person=True)


if __name__ == "__main__":
    unittest.main()
