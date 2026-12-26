import json
import tempfile
import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from validate_language_matrix import validate


class LanguageMatrixTests(unittest.TestCase):
    def test_repository_matrix_is_valid(self):
        path = Path(__file__).resolve().parents[1] / "duck-language-matrix.v1.json"
        self.assertEqual(validate(path), [])

    def test_unverified_integrated_row_is_rejected(self):
        path = Path(__file__).resolve().parents[1] / "duck-language-matrix.v1.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["components"][0]["implementation_state"] = "integrated"
        with tempfile.TemporaryDirectory() as temp_dir:
            target = Path(temp_dir) / "matrix.json"
            target.write_text(json.dumps(data), encoding="utf-8")
            self.assertTrue(any("without verified_targets" in item for item in validate(target)))


if __name__ == "__main__":
    unittest.main()
