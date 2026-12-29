import unittest

import sympy as sp

from symbolic import (
    GeometryInputError,
    deformation_linearization,
    haantjes_torsion,
    is_haantjes,
    exact_zero,
    is_nijenhuis,
    is_poisson,
    mixed_nijenhuis_torsion,
    nijenhuis_torsion,
    nijenhuis_torsion_from_brackets,
    poisson_jacobiator,
    poisson_pencil_obstruction,
)


class NijenhuisTests(unittest.TestCase):
    def setUp(self):
        self.x, self.y = sp.symbols("x y")
        self.coords = (self.x, self.y)

    def test_diagonal_operator_with_separated_eigenvalues_is_nijenhuis(self):
        field = sp.diag(self.x, self.y)
        self.assertTrue(is_nijenhuis(field, self.coords))

    def test_scalar_operator_field_is_nijenhuis(self):
        f = self.x**2 + self.x * self.y + 3 * self.y
        self.assertTrue(is_nijenhuis(f * sp.eye(2), self.coords))

    def test_cross_coordinate_dependence_gives_exact_nonzero_torsion(self):
        field = sp.diag(self.y, 0)
        torsion = nijenhuis_torsion(field, self.coords)
        self.assertTrue(exact_zero(torsion[(0, 0, 1)] - self.y, self.coords))
        self.assertFalse(is_nijenhuis(field, self.coords))

    def test_diagonal_coordinate_formula(self):
        a = sp.Function("a")(*self.coords)
        b = sp.Function("b")(*self.coords)
        torsion = nijenhuis_torsion(sp.diag(a, b), self.coords)
        self.assertTrue(
            exact_zero(
                torsion[(0, 0, 1)] - (a - b) * sp.diff(a, self.y),
                self.coords,
            )
        )
        self.assertTrue(
            exact_zero(
                torsion[(1, 0, 1)] - (a - b) * sp.diff(b, self.x),
                self.coords,
            )
        )

    def test_two_nijenhuis_operators_need_not_be_compatible(self):
        left = self.x * sp.eye(2)
        right = sp.diag(1, 0)
        self.assertTrue(is_nijenhuis(left, self.coords))
        self.assertTrue(is_nijenhuis(right, self.coords))
        mixed = mixed_nijenhuis_torsion(left, right, self.coords)
        self.assertTrue(exact_zero(mixed[(1, 0, 1)] - 1, self.coords))
        self.assertFalse(is_nijenhuis(left + right, self.coords))

    def test_torsion_vanishes_after_nonlinear_coordinate_change(self):
        # x=u, y=v+u^2. The source tensor is expressed in (x,y);
        # its pullback matrix in (u,v) is J^{-1} L(x(u,v),y(u,v)) J.
        u, v = sp.symbols("u v")
        jacobian = sp.Matrix([[1, 0], [2 * u, 1]])
        source_field = sp.diag(self.x, self.y)
        pulled_back = source_field.subs(
            {self.x: u, self.y: v + u**2}
        )
        transformed = sp.simplify(jacobian.inv() * pulled_back * jacobian)
        self.assertTrue(is_nijenhuis(source_field, (self.x, self.y)))
        self.assertTrue(is_nijenhuis(transformed, (u, v)))
        self.assertTrue(
            all(
                exact_zero(value, (u, v))
                for value in nijenhuis_torsion(transformed, (u, v)).values()
            )
        )

    def test_nijenhuis_operator_is_haantjes(self):
        field = sp.diag(self.x, self.y)
        self.assertTrue(is_nijenhuis(field, self.coords))
        self.assertTrue(is_haantjes(field, self.coords))

    def test_diagonal_operator_can_be_haantjes_without_being_nijenhuis(self):
        field = sp.diag(self.y, 0)
        self.assertFalse(is_nijenhuis(field, self.coords))
        self.assertTrue(is_haantjes(field, self.coords))
        self.assertTrue(
            all(
                exact_zero(value, self.coords)
                for value in haantjes_torsion(field, self.coords).values()
            )
        )

    def test_non_haantjes_operator_is_detected_in_three_dimensions(self):
        z = sp.Symbol("z")
        coords = (self.x, self.y, z)
        field = sp.Matrix(
            [
                [self.x, self.y, 0],
                [0, self.y, z],
                [z, 0, 0],
            ]
        )
        torsion = haantjes_torsion(field, coords)
        self.assertTrue(exact_zero(torsion[(0, 0, 1)] + self.x * z**2, coords))
        self.assertFalse(is_haantjes(field, coords))

    def test_coordinate_formula_matches_independent_lie_bracket_expansion(self):
        z = sp.Symbol("z")
        coords = (self.x, self.y, z)
        field = sp.Matrix(
            [
                [self.x + self.y, self.x * self.y, self.y**2],
                [self.y, self.x**2, self.x + self.y],
                [self.x * self.y, self.x, self.x - self.y + z],
            ]
        )
        coordinate = nijenhuis_torsion(field, coords)
        bracket = nijenhuis_torsion_from_brackets(field, coords)
        self.assertEqual(coordinate.keys(), bracket.keys())
        self.assertTrue(
            all(
                exact_zero(coordinate[key] - bracket[key], coords)
                for key in coordinate
            )
        )

    def test_compatible_operator_pencil_for_symbolic_parameter(self):
        parameter = sp.Symbol("parameter")
        left = sp.diag(self.x, 0)
        right = sp.diag(0, self.y)
        self.assertTrue(is_nijenhuis(left + parameter * right, self.coords))

    def test_separable_diagonal_pencil_is_compatible(self):
        left = sp.diag(self.x, 0)
        right = sp.diag(0, self.y)
        self.assertTrue(is_nijenhuis(left, self.coords))
        self.assertTrue(is_nijenhuis(right, self.coords))
        self.assertTrue(
            all(
                exact_zero(value, self.coords)
                for value in mixed_nijenhuis_torsion(left, right, self.coords).values()
            )
        )
        self.assertTrue(is_nijenhuis(left + right, self.coords))

    def test_scalar_identity_deformation_has_zero_linearization(self):
        left = self.x * sp.eye(2)
        variation = self.y * sp.eye(2)
        linear = deformation_linearization(left, variation, self.coords)
        self.assertTrue(all(exact_zero(v, self.coords) for v in linear.values()))
        eps = sp.Symbol("eps")
        self.assertTrue(is_nijenhuis(left + eps * variation, self.coords))


class PoissonTests(unittest.TestCase):
    def setUp(self):
        self.x, self.y, self.z = sp.symbols("x y z")
        self.coords = (self.x, self.y, self.z)

    def test_constant_rank_two_poisson_bivector(self):
        p0 = sp.Matrix(
            [
                [0, 1, 0],
                [-1, 0, 0],
                [0, 0, 0],
            ]
        )
        self.assertTrue(is_poisson(p0, self.coords))

    def test_non_poisson_bivector_has_nonzero_jacobiator(self):
        p = sp.Matrix(
            [
                [0, self.x, -self.z],
                [-self.x, 0, 0],
                [self.z, 0, 0],
            ]
        )
        jacobiator = poisson_jacobiator(p, self.coords)
        self.assertTrue(exact_zero(jacobiator[(0, 1, 2)] - self.z, self.coords))
        self.assertFalse(is_poisson(p, self.coords))

    def test_compatible_poisson_pencil(self):
        p0 = sp.Matrix(
            [
                [0, 1, 0],
                [-1, 0, 0],
                [0, 0, 0],
            ]
        )
        p1 = self.z * p0
        self.assertTrue(is_poisson(p0, self.coords))
        self.assertTrue(is_poisson(p1, self.coords))
        obstruction = poisson_pencil_obstruction(p0, p1, self.coords)
        self.assertTrue(all(exact_zero(v, self.coords) for v in obstruction.values()))
        lam = sp.Symbol("lam")
        self.assertTrue(is_poisson(p0 + lam * p1, self.coords))

    def test_two_poisson_bivectors_need_not_be_compatible(self):
        p0 = sp.Matrix(
            [
                [0, 1, 0],
                [-1, 0, 0],
                [0, 0, 0],
            ]
        )
        p1 = sp.Matrix(
            [
                [0, 0, 0],
                [0, 0, self.y],
                [0, -self.y, 0],
            ]
        )
        self.assertTrue(is_poisson(p0, self.coords))
        self.assertTrue(is_poisson(p1, self.coords))
        obstruction = poisson_pencil_obstruction(p0, p1, self.coords)
        self.assertTrue(exact_zero(obstruction[(0, 1, 2)] - 1, self.coords))
        lam = sp.Symbol("lam")
        self.assertFalse(is_poisson(p0 + lam * p1, self.coords))

    def test_poisson_nijenhuis_candidate_for_casimir_scaling(self):
        p0 = sp.Matrix(
            [
                [0, 1, 0],
                [-1, 0, 0],
                [0, 0, 0],
            ]
        )
        field = self.z * sp.eye(3)
        p1 = field * p0
        self.assertTrue(is_nijenhuis(field, self.coords))
        self.assertTrue(is_poisson(p0, self.coords))
        self.assertTrue(is_poisson(p1, self.coords))
        self.assertTrue(
            all(
                exact_zero(v, self.coords)
                for v in poisson_pencil_obstruction(p0, p1, self.coords).values()
            )
        )


class ExactDomainTests(unittest.TestCase):
    def test_rational_function_identity_is_exact(self):
        x = sp.Symbol("x")
        self.assertTrue(exact_zero((x**2 - 1) / (x - 1) - (x + 1), (x,)))
        self.assertFalse(exact_zero(1 / (x + 1), (x,)))

    def test_float_coefficients_are_rejected(self):
        x = sp.Symbol("x")
        with self.assertRaises(GeometryInputError):
            exact_zero(sp.Float("0.1") * x, (x,))

    def test_non_rational_function_domain_is_rejected(self):
        x = sp.Symbol("x")
        with self.assertRaises(GeometryInputError):
            exact_zero(sp.sin(x), (x,))

    def test_non_skew_bivector_is_rejected(self):
        x, y, z = sp.symbols("x y z")
        invalid = sp.Matrix(
            [
                [0, 1, 0],
                [1, 0, 0],
                [0, 0, 0],
            ]
        )
        with self.assertRaises(GeometryInputError):
            poisson_jacobiator(invalid, (x, y, z))


if __name__ == "__main__":
    unittest.main()
