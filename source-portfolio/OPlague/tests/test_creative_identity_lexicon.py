import json
import tempfile
import unittest
from pathlib import Path

from oplague.creative_identity_lexicon import (
    LEXICON_PATH, LexiconValidationError, load_lexicon,
)


class CreativeIdentityLexiconTests(unittest.TestCase):
    def test_default_lexicon_has_five_groups_and_one_hundred_entries(self):
        lexicon = load_lexicon()
        self.assertEqual(len(lexicon.groups), 5)
        self.assertEqual(len(lexicon.entries), 100)
        self.assertEqual(len(lexicon.entries_for("mogul")), 20)
        self.assertEqual(lexicon.entry("mogul", 1).label, "Tycoon")
        self.assertEqual(
            lexicon.entry("luxe_raw_nyc_anthem", 20).label,
            "God-Tier Raw New York Sound",
        )
        self.assertTrue(LEXICON_PATH.is_file())

    def test_unknown_group_and_ordinal_are_rejected(self):
        lexicon = load_lexicon()
        with self.assertRaises(KeyError):
            lexicon.entries_for("unknown")
        with self.assertRaises(KeyError):
            lexicon.entry("mogul", 21)

    def test_duplicate_identifiers_are_rejected(self):
        document = json.loads(LEXICON_PATH.read_text(encoding="utf-8"))
        document["entries"][1]["id"] = document["entries"][0]["id"]
        with tempfile.TemporaryDirectory() as temporary:
            broken = Path(temporary) / "broken-lexicon.json"
            broken.write_text(json.dumps(document), encoding="utf-8")
            with self.assertRaisesRegex(LexiconValidationError, "duplicate entry id"):
                load_lexicon(broken)

    def test_invalid_group_cardinality_is_rejected(self):
        document = json.loads(LEXICON_PATH.read_text(encoding="utf-8"))
        document["groups"][0]["entry_count"] = 19
        with tempfile.TemporaryDirectory() as temporary:
            broken = Path(temporary) / "bad-count.json"
            broken.write_text(json.dumps(document), encoding="utf-8")
            with self.assertRaisesRegex(LexiconValidationError, "twenty entries"):
                load_lexicon(broken)


if __name__ == "__main__":
    unittest.main()
