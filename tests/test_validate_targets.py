from __future__ import annotations

import hashlib
import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "validate_targets.py"
SPEC = importlib.util.spec_from_file_location("validate_targets", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
validate_targets = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(validate_targets)


class ValidateTargetsTests(unittest.TestCase):
    def test_committed_matrix_is_valid_and_has_no_enabled_phone(self) -> None:
        root = SCRIPT.parents[1]
        matrix = validate_targets.load_json_compatible_yaml(root / "devices" / "matrix.yaml")
        schema = validate_targets.load_schema(root / "devices" / "matrix.schema.json")
        errors, _warnings = validate_targets.validate_matrix(matrix, schema, root)
        self.assertEqual(errors, [])
        self.assertEqual(validate_targets.enabled_matrix(matrix), {"include": []})

    def test_partition_overlap_is_rejected(self) -> None:
        layout = {
            "total_size_bytes": 16384,
            "alignment_bytes": 4096,
            "entries": [
                {"name": "boot", "offset_bytes": 0, "size_bytes": 8192},
                {"name": "system", "offset_bytes": 4096, "size_bytes": 8192},
            ],
        }
        errors = validate_targets.validate_partition_layout(layout, "fixture")
        self.assertTrue(any("overlap" in error for error in errors))

    def test_partition_out_of_bounds_is_rejected(self) -> None:
        layout = {
            "total_size_bytes": 8192,
            "alignment_bytes": 4096,
            "entries": [{"name": "system", "offset_bytes": 4096, "size_bytes": 8192}],
        }
        errors = validate_targets.validate_partition_layout(layout, "fixture")
        self.assertTrue(any("exceeds device boundary" in error for error in errors))

    def test_blob_checksum_mismatch_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "blob.bin").write_bytes(b"actual-device-firmware")
            entry = {
                "path": "blob.bin",
                "sha256": hashlib.sha256(b"different").hexdigest(),
                "required": True,
                "purpose": "firmware",
            }
            errors = validate_targets.validate_checksum_entry(entry, root, "fixture", True, [])
            self.assertTrue(any("SHA-256 mismatch" in error for error in errors))

    def test_malformed_json_manifest_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "manifest.json").write_text("{broken", encoding="utf-8")
            entry = {"path": "manifest.json", "format": "json"}
            errors = validate_targets.validate_manifest(entry, root, "fixture")
            self.assertTrue(any("malformed json manifest" in error for error in errors))

    def test_malformed_xml_manifest_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "manifest.xml").write_text("<manifest>", encoding="utf-8")
            entry = {"path": "manifest.xml", "format": "xml"}
            errors = validate_targets.validate_manifest(entry, root, "fixture")
            self.assertTrue(any("malformed xml manifest" in error for error in errors))

    def test_xml_entity_declarations_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "manifest.xml").write_text(
                "<!DOCTYPE manifest [<!ENTITY x 'a'>]><manifest>&x;</manifest>",
                encoding="utf-8",
            )
            entry = {"path": "manifest.xml", "format": "xml"}
            errors = validate_targets.validate_manifest(entry, root, "fixture")
            self.assertTrue(any("DTD/entity" in error for error in errors))

    def test_path_traversal_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            with self.assertRaises(validate_targets.ValidationFailure):
                validate_targets.safe_repo_path(Path(temporary), "../outside.bin")


if __name__ == "__main__":
    unittest.main()
