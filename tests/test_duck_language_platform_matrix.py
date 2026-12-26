from __future__ import annotations
import json, tempfile, unittest
from pathlib import Path
from tools.validate_duck_language_platform_matrix import LANGUAGES, confined_file, validate
ROOT=Path(__file__).resolve().parents[1]
class DuckLanguageMatrixTests(unittest.TestCase):
 def test_catalog_has_all_requested_rows_and_languages(self):
  data=json.loads((ROOT/"catalogs/duck-language-platform.v1.json").read_text(encoding="utf-8"))
  self.assertEqual(len(data["subsystems"]),44)
  self.assertEqual({x["name"] for x in data["languages"]},LANGUAGES)
  self.assertTrue(all(x["maturity"]=="architecture_mapping_only" for x in data["subsystems"]))
  self.assertEqual(validate(ROOT),[])
 def test_unknown_language_is_rejected(self):
  data=json.loads((ROOT/"catalogs/duck-language-platform.v1.json").read_text(encoding="utf-8"))
  data["subsystems"][0]["primary_language"]="UnknownLang"
  with tempfile.TemporaryDirectory() as d:
   root=Path(d);(root/"catalogs").mkdir()
   (root/"catalogs/duck-language-platform.v1.json").write_text(json.dumps(data),encoding="utf-8")
   self.assertTrue(any("unknown language" in x for x in validate(root)))
 def test_path_traversal_is_rejected(self):
  with tempfile.TemporaryDirectory() as d:
   for path in ("../outside","/etc/passwd",""):
    with self.assertRaises(ValueError):confined_file(Path(d),path)
 def test_promotion_requires_source_build_and_tests(self):
  data=json.loads((ROOT/"catalogs/duck-language-platform.v1.json").read_text(encoding="utf-8"))
  data["subsystems"][0]["maturity"]="adapter_conformant"
  with tempfile.TemporaryDirectory() as d:
   root=Path(d);(root/"catalogs").mkdir()
   (root/"catalogs/duck-language-platform.v1.json").write_text(json.dumps(data),encoding="utf-8")
   errors=validate(root)
   for name in ("source","build","tests"):self.assertTrue(any(f"without {name} evidence" in x for x in errors))
if __name__=="__main__":unittest.main()
