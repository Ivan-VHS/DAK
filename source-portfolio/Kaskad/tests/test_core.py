from fractions import Fraction
from itertools import product
import math
import unittest

from kaskad_k3 import core, syntax
from kaskad_k3 import (
    K3SyntaxError,
    add,
    compare,
    deserialize_k3,
    divmod_radix,
    equal,
    low_groups,
    iter_low_groups,
    congruent_mod_radix_power,
    distance_1000,
    evaluate_coefficients,
    format_k3,
    k3_depth,
    multiply,
    normalize,
    parse_k3,
    residue,
    serialize_k3,
    subtract,
    to_groups,
    valuation_1000,
)


class K3SyntaxTests(unittest.TestCase):
    def test_syntax_module_reexports_the_canonical_core(self):
        for name in (
            "K3SyntaxError",
            "evaluate_coefficients",
            "format_k3",
            "normalize",
            "parse_k3",
            "parse_k3_pad",
            "parse_k3_raw",
            "to_groups",
        ):
            with self.subTest(name=name):
                self.assertIs(getattr(syntax, name), getattr(core, name))

    def test_canonical_examples(self):
        examples = {
            "0": 0,
            "7": 7,
            "999": 999,
            "1k": 1_000,
            "1k5": 1_005,
            "1k0k": 1_000_000,
            "50k0k1": 50_000_001,
            "50k0k": 50_000_000,
            "999k999": 999_999,
            "-1": -1,
            "-1k": -1_000,
            "-50k0k1": -50_000_001,
        }
        for word, expected in examples.items():
            with self.subTest(word=word):
                self.assertEqual(parse_k3(word), expected)
                self.assertEqual(format_k3(expected), word)

    def test_round_trip_across_dense_integer_range(self):
        for value in range(-20_000, 20_001):
            with self.subTest(value=value):
                self.assertEqual(parse_k3(format_k3(value)), value)

    def test_large_integer_round_trip(self):
        values = [
            10**100,
            -(10**100 + 50_000_001),
            999 * 1000**12 + 7,
        ]
        for value in values:
            self.assertEqual(parse_k3(format_k3(value)), value)

    def test_noncanonical_words_are_rejected(self):
        invalid = [
            "",
            "-",
            "+1",
            "00",
            "000",
            "01k2",
            "1000",
            "k5",
            "1kk2",
            "1k0",
            "1k00k",
            "1 k2",
            "1K2",
            "1k-2",
            "0k",
            "-0",
            "-00",
        ]
        for word in invalid:
            with self.subTest(word=word):
                with self.assertRaises(K3SyntaxError):
                    parse_k3(word)

    def test_type_validation(self):
        with self.assertRaises(TypeError):
            parse_k3(12)  # type: ignore[arg-type]
        with self.assertRaises(TypeError):
            format_k3(True)



class K3PositionDepthTests(unittest.TestCase):
    def test_depth_is_exact_radix_1000_position_count(self):
        cases = {
            0: 1,
            1: 1,
            999: 1,
            1000: 2,
            999_999: 2,
            1_000_000: 3,
            -1_000_000: 3,
            1000**7 - 1: 7,
            1000**7: 8,
            -(1000**12): 13,
        }
        for value, expected in cases.items():
            with self.subTest(value=value):
                self.assertEqual(k3_depth(value), expected)
                self.assertEqual(k3_depth(value), len(to_groups(value)))

    def test_depth_is_not_trailing_zero_valuation(self):
        self.assertEqual(k3_depth(1_000_000), 3)
        self.assertEqual(valuation_1000(1_000_000), 2)
        self.assertEqual(k3_depth(50_000_001), 3)
        self.assertEqual(valuation_1000(50_000_001), 0)

    def test_depth_rejects_non_integer_inputs(self):
        for value in (True, 1.0, "1000"):
            with self.subTest(value=value):
                with self.assertRaises(TypeError):
                    k3_depth(value)  # type: ignore[arg-type]


class K3NormalizationTests(unittest.TestCase):
    def test_known_normalization_cases(self):
        examples = [
            ((1000,), "1k"),
            ((-1, 1), "999"),
            ((0, -1), "-1k"),
            ((1000, -1), "0"),
            ((0, 0, -1), "-1k0k"),
            ((999, 999), "999k999"),
            ((1, 0, 50), "50k0k1"),
            ((), "0"),
        ]
        for coefficients, expected in examples:
            with self.subTest(coefficients=coefficients):
                self.assertEqual(normalize(coefficients), expected)
                self.assertEqual(
                    parse_k3(expected), evaluate_coefficients(coefficients)
                )

    def test_normalization_preserves_all_small_vectors(self):
        for coefficients in product(range(-2, 3), repeat=4):
            word = normalize(coefficients)
            self.assertEqual(parse_k3(word), evaluate_coefficients(coefficients))
            self.assertEqual(format_k3(parse_k3(word)), word)

    def test_group_order_is_least_significant_first(self):
        self.assertEqual(to_groups(50_000_001), (1, 0, 50))
        self.assertEqual(evaluate_coefficients((1, 0, 50)), 50_000_001)
        self.assertEqual(to_groups(0), (0,))


class K3ArithmeticTests(unittest.TestCase):
    def test_arithmetic_examples(self):
        self.assertEqual(add("999", "1"), "1k")
        self.assertEqual(add("50k0k1", "999"), "50k1k")
        self.assertEqual(subtract("1k", "1"), "999")
        self.assertEqual(subtract("1", "2"), "-1")
        self.assertEqual(multiply("1k", "1k"), "1k0k")
        self.assertEqual(multiply("-2", "500"), "-1k")

    def test_arithmetic_matches_integer_arithmetic(self):
        words = [format_k3(value) for value in range(-30, 31)]
        for left_word, right_word in product(words, repeat=2):
            left = parse_k3(left_word)
            right = parse_k3(right_word)
            self.assertEqual(parse_k3(add(left_word, right_word)), left + right)
            self.assertEqual(
                parse_k3(subtract(left_word, right_word)), left - right
            )
            self.assertEqual(
                parse_k3(multiply(left_word, right_word)), left * right
            )


class K3DivisibilityTests(unittest.TestCase):
    def test_divisibility_depth(self):
        self.assertTrue(math.isinf(valuation_1000(0)))
        self.assertEqual(valuation_1000(1), 0)
        self.assertEqual(valuation_1000(8), 0)
        self.assertEqual(valuation_1000(125), 0)
        self.assertEqual(valuation_1000(1_000), 1)
        self.assertEqual(valuation_1000(1_000_000), 2)
        self.assertEqual(valuation_1000(-1_000_000), 2)
        self.assertEqual(valuation_1000(8 * 125), 1)

    def test_residues_and_congruence(self):
        self.assertEqual(residue(-1, 1), 999)
        self.assertEqual(residue(50_000_001, 2), 1)
        self.assertEqual(residue(123, 0), 0)
        self.assertTrue(congruent_mod_radix_power(50_000_001, 1, 2))
        self.assertFalse(congruent_mod_radix_power(50_000_001, 2, 2))

    def test_ultrametric_is_exact_and_satisfies_strong_triangle(self):
        self.assertEqual(distance_1000(7, 7), Fraction(0, 1))
        self.assertEqual(distance_1000(0, 1_000), Fraction(1, 1_000))
        self.assertEqual(distance_1000(8, 133), Fraction(1, 1))

        values = range(-8, 9)
        for x, y, z in product(values, repeat=3):
            self.assertLessEqual(
                distance_1000(x, z),
                max(distance_1000(x, y), distance_1000(y, z)),
            )

    def test_invalid_depth_is_rejected(self):
        with self.assertRaises(ValueError):
            residue(10, -1)
        with self.assertRaises(TypeError):
            residue(10, True)


class K3InterfaceTests(unittest.TestCase):
    def test_comparison_and_equality(self):
        self.assertEqual(compare("999", "1k"), -1)
        self.assertEqual(compare("-1", "0"), -1)
        self.assertEqual(compare("50k0k1", "50k0k1"), 0)
        self.assertTrue(equal("1k0k", "1k0k"))
        self.assertFalse(equal("1k", "999"))

    def test_euclidean_radix_division(self):
        self.assertEqual(divmod_radix(1_000), (1, 0))
        self.assertEqual(divmod_radix(1_005), (1, 5))
        self.assertEqual(divmod_radix(-1), (-1, 999))
        self.assertEqual(divmod_radix(-1_005), (-2, 995))

    def test_low_groups_are_magnitude_groups_and_zero_padded(self):
        self.assertEqual(low_groups(50_000_001, 4), (1, 0, 50, 0))
        self.assertEqual(low_groups(-1_005, 3), (5, 1, 0))
        self.assertEqual(low_groups(123, 0), ())
        with self.assertRaises(ValueError):
            low_groups(1, -1)

    def test_versioned_serialization_round_trip(self):
        for value in [0, 1, -1, 1_000, -1_005, 50_000_001, 10**100, 1000**256 + 123, -(1000**256 + 123)]:
            payload = serialize_k3(value)
            self.assertEqual(deserialize_k3(payload), value)
            self.assertEqual(serialize_k3(deserialize_k3(payload)), payload)

    def test_versioned_serialization_rejects_invalid_shapes(self):
        invalid = [
            "[]",
            "{}",
            '{"format":"K3","version":2,"sign":1,"groups":[1]}',
            '{"format":"K3","version":1.0,"sign":1,"groups":[1]}',
            '{"format":"K3","version":1,"sign":true,"groups":[1]}',
            '{"format":"K3","version":1,"sign":1.0,"groups":[1]}',
            '{"format":"K3","version":1,"sign":0,"groups":[0,0]}',
            '{"format":"K3","version":1,"sign":1,"groups":[1,0]}',
            '{"format":"K3","version":1,"sign":-1,"groups":[1000]}',
            '{"format":"K3","version":1,"sign":1,"groups":[1],"extra":0}',
            '{"format":"K3","version":1,"sign":1,"groups":[true]}',
            '{"format":"K3","version":1,"version":1,"sign":1,"groups":[1]}',
        ]
        for payload in invalid:
            with self.subTest(payload=payload):
                with self.assertRaises(ValueError):
                    deserialize_k3(payload)




class K3CodecBoundaryTests(unittest.TestCase):
    def test_compatibility_codec_reexports_canonical_syntax(self) -> None:
        from kaskad_k3.representation import codec

        self.assertIs(codec.format_k3, syntax.format_k3)
        self.assertIs(codec.parse_k3, syntax.parse_k3)


class K3StreamingGroupTests(unittest.TestCase):
    def test_iterator_matches_materialized_groups_and_stays_lazy(self) -> None:
        groups = iter_low_groups(-1_002_003, 4)
        self.assertIs(iter(groups), groups)
        self.assertEqual(next(groups), 3)
        self.assertEqual(tuple(groups), (2, 1, 0))
        self.assertEqual(low_groups(-1_002_003, 4), (3, 2, 1, 0))

    def test_iterator_handles_zero_depth_and_rejects_invalid_depth(self) -> None:
        self.assertEqual(tuple(iter_low_groups(123, 0)), ())
        with self.assertRaises(ValueError):
            tuple(iter_low_groups(123, -1))
        with self.assertRaises(TypeError):
            tuple(iter_low_groups(123, True))


if __name__ == "__main__":
    unittest.main()
