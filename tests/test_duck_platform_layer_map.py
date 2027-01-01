from __future__ import annotations
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "duck_platform_layer_validator", ROOT / "tools" / "validate_duck_platform_layer_map.py"
)
assert SPEC is not None and SPEC.loader is not None
VALIDATOR = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(VALIDATOR)


class DuckPlatformLayerMapTests(unittest.TestCase):
    def load_manifest(self):
        return json.loads((ROOT / "manifests" / "duck-platform-layer-map.v1.json").read_text(encoding="utf-8"))

    def test_real_inventory_has_44_contiguous_layers_and_no_hardware_claims(self):
        data = self.load_manifest()
        self.assertEqual(VALIDATOR.validate_manifest(ROOT, data), [])
        self.assertEqual([layer["id"] for layer in data["layers"]], list(range(1, 45)))
        self.assertTrue(all(layer["hardware_qualification"] == "not_verified" for layer in data["layers"]))

    def test_dependency_cycle_is_rejected(self):
        data = self.load_manifest()
        data["layers"][0]["depends_on"] = [2]
        data["layers"][1]["depends_on"] = [1]
        errors = VALIDATOR.validate_manifest(ROOT, data, check_paths=False)
        self.assertTrue(any("cycle" in error for error in errors))

    def test_hardware_qualification_without_evidence_is_rejected(self):
        data = self.load_manifest()
        data["layers"][0]["hardware_qualification"] = "qualified"
        errors = VALIDATOR.validate_manifest(ROOT, data, check_paths=False)
        self.assertTrue(any("hardware_qualification" in error for error in errors))

    def test_duplicate_layer_id_is_rejected(self):
        data = self.load_manifest()
        data["layers"][1]["id"] = 1
        errors = VALIDATOR.validate_manifest(ROOT, data, check_paths=False)
        self.assertTrue(any("duplicate layer id" in error for error in errors))

    def test_repository_path_traversal_is_rejected(self):
        data = self.load_manifest()
        data["layers"][0]["observed_implementation"]["source_paths"] = ["../outside.c"]
        errors = VALIDATOR.validate_manifest(ROOT, data, check_paths=False)
        self.assertTrue(any("unsafe" in error for error in errors))

    def test_missing_source_path_is_rejected(self):
        data = self.load_manifest()
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "src").mkdir()
            data["layers"][0]["observed_implementation"]["source_paths"] = ["src/missing.c"]
            errors = VALIDATOR.validate_manifest(root, data, check_paths=True)
        self.assertTrue(any("does not exist" in error for error in errors))

    def test_universal_hardware_support_cannot_be_enabled(self):
        data = self.load_manifest()
        data["claim_policy"]["universal_hardware_support"] = True
        errors = VALIDATOR.validate_manifest(ROOT, data, check_paths=False)
        self.assertTrue(any("universal_hardware_support" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
