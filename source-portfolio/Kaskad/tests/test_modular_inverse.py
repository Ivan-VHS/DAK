from __future__ import annotations

import unittest

from kaskad_k3 import modular_inverse_radix_power


class ModularInverseTests(unittest.TestCase):
    def test_inverse_is_exact_for_successive_radix_powers(self):
        for depth in range(1, 6):
            modulus = 1000 ** depth
            for value in (7, 13, 999, -7, 1001):
                inverse = modular_inverse_radix_power(value, depth)
                self.assertGreaterEqual(inverse, 0)
                self.assertLess(inverse, modulus)
                self.assertEqual((value * inverse) % modulus, 1)

    def test_composite_radix_requires_a_unit(self):
        for value in (0, 2, 5, 10, 250, 1000):
            with self.subTest(value=value):
                with self.assertRaisesRegex(ValueError, "not invertible"):
                    modular_inverse_radix_power(value, 3)

    def test_depth_is_strictly_positive_and_bounded(self):
        for depth in (0, -1, 1025):
            with self.subTest(depth=depth):
                with self.assertRaises(ValueError):
                    modular_inverse_radix_power(7, depth)

    def test_boolean_inputs_are_not_accepted_as_integers(self):
        with self.assertRaises(TypeError):
            modular_inverse_radix_power(True, 1)
        with self.assertRaises(TypeError):
            modular_inverse_radix_power(7, False)


if __name__ == "__main__":
    unittest.main()
