from __future__ import annotations

import json
import unittest
from copy import deepcopy
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]


class RenkeiSequenceBoundsTests(unittest.TestCase):
    def setUp(self) -> None:
        self.schema = json.loads(
            (ROOT / "data/schemas/renkei.schema.json").read_text(encoding="utf-8")
        )
        self.catalogue = json.loads(
            (ROOT / "data/renkei-index.json").read_text(encoding="utf-8")
        )
        self.validator = Draft202012Validator(self.schema)

    def test_existing_catalogue_obeys_compact_sequence_bounds(self) -> None:
        self.assertEqual(list(self.validator.iter_errors(self.catalogue)), [])

    def test_four_and_seven_steps_are_valid_boundaries(self) -> None:
        for steps in (4, 7):
            candidate = deepcopy(self.catalogue)
            candidate["entries"][0]["sequence_steps"] = steps
            with self.subTest(steps=steps):
                self.assertEqual(list(self.validator.iter_errors(candidate)), [])

    def test_sequences_outside_four_to_seven_steps_are_rejected(self) -> None:
        for steps in (3, 8, 0, -1):
            candidate = deepcopy(self.catalogue)
            candidate["entries"][0]["sequence_steps"] = steps
            with self.subTest(steps=steps):
                errors = list(self.validator.iter_errors(candidate))
                self.assertTrue(errors, f"{steps} steps must violate the method contract")


if __name__ == "__main__":
    unittest.main()
