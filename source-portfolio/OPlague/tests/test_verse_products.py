from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from oplague.verse_products import (
    ProductRegistryError,
    find_product,
    load_product_catalog,
    products_for_source_line,
)


class VerseProductRegistryTests(unittest.TestCase):
    def test_repository_catalog_contains_all_44_lines(self) -> None:
        products = load_product_catalog()
        self.assertEqual(len(products), 44)
        source_line_ids = [item.source_line_id for item in products]
        expected_source_line_ids = [f"L{i:02d}" for i in range(1, 45)]
        self.assertEqual(source_line_ids, expected_source_line_ids)
        self.assertEqual(products[0].product_id, "OPlague-L01")
        self.assertEqual(products[-1].product_id, "OPlague-L44")

    def test_find_product_uses_stable_identity(self) -> None:
        product = find_product("OPlague-L26")
        self.assertIsNotNone(product)
        assert product is not None
        self.assertEqual(product.source_line_id, "L26")
        self.assertIn("read-only", product.safety_boundary.lower())
        self.assertIsNone(find_product("OPlague-L99"))

    def test_repeated_chorus_is_one_product_with_a_second_pass(self) -> None:
        products = products_for_source_line("L21")
        self.assertEqual(len(products), 1)
        self.assertEqual(products[0].product_id, "OPlague-L21")

    def test_duplicate_source_line_is_rejected(self) -> None:
        original_path = (
            Path(__file__).resolve().parents[1]
            / "data"
            / "verse-product-registry.v1.json"
        )
        document = json.loads(original_path.read_text(encoding="utf-8"))
        document["products"][1]["source_line_id"] = "L01"
        document["products"][1]["product_id"] = "OPlague-L01"
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "registry.json"
            path.write_text(json.dumps(document), encoding="utf-8")
            with self.assertRaisesRegex(ProductRegistryError, "duplicate product"):
                load_product_catalog(path)


if __name__ == "__main__":
    unittest.main()
