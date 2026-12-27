from __future__ import annotations

import unittest

from kaskad_k3 import K3SyntaxError, format_k3, parse_k3


class CanonicalRepresentationContractTests(unittest.TestCase):
    def test_round_trip_is_exact_for_dense_signed_domain(self) -> None:
        for value in range(-50_000, 50_001):
            with self.subTest(value=value):
                word = format_k3(value)
                self.assertEqual(parse_k3(word), value)
                self.assertEqual(format_k3(parse_k3(word)), word)

    def test_zero_and_negative_zero_are_canonical(self) -> None:
        self.assertEqual(format_k3(0), "0")
        self.assertEqual(parse_k3("0"), 0)
        with self.assertRaises(K3SyntaxError):
            parse_k3("-0")

    def test_implicit_terminal_zero_is_one_place_only(self) -> None:
        self.assertEqual(parse_k3("1k"), 1_000)
        self.assertEqual(format_k3(1_000), "1k")
        with self.assertRaises(K3SyntaxError):
            parse_k3("1kk")

    def test_noncanonical_groupings_are_rejected(self) -> None:
        for word in ("", "+1", "00", "01k2", "1kk2", "1k0", "0k", "1K2"):
            with self.subTest(word=word), self.assertRaises(K3SyntaxError):
                parse_k3(word)


if __name__ == "__main__":
    unittest.main()
