from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from validate_rcc_language_matrix import validate_matrix


ROOT = Path(__file__).resolve().parents[2]
MATRIX_PATH = ROOT / "mora" / "rcc" / "language_matrix.v1.json"


class RccLanguageMatrixTests(unittest.TestCase):
    def test_checked_in_matrix_is_valid(self) -> None:
        matrix = json.loads(MATRIX_PATH.read_text(encoding="utf-8"))
        self.assertEqual(validate_matrix(matrix), [])

    def test_missing_toolchain_rule_is_reported(self) -> None:
        matrix = json.loads(MATRIX_PATH.read_text(encoding="utf-8"))
        matrix["toolchains"].pop("Assembly")
        errors = validate_matrix(matrix)
        self.assertTrue(any("Assembly" in item for item in errors))

    def test_duplicate_layer_id_is_reported(self) -> None:
        matrix = json.loads(MATRIX_PATH.read_text(encoding="utf-8"))
        matrix["system_layers"][1]["id"] = matrix["system_layers"][0]["id"]
        errors = validate_matrix(matrix)
        self.assertTrue(any("duplicated" in item for item in errors))


if __name__ == "__main__":
    unittest.main()
