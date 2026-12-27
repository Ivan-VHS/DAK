"""Exact symbolic checks for selected Nijenhuis and Poisson identities.

This is an independent research prototype. It is not affiliated with the
authors of the cited papers or with the upstream PoissonGeometry project.

Supported coefficient domain: rational functions over Q in finitely many
commuting symbols. Equality is decided by clearing denominators and checking
an exact polynomial identity. Floating-point coefficients are rejected.
"""
from __future__ import annotations

from collections.abc import Sequence
from sympy import MatrixBase, Symbol
import sympy as sp
from sympy.polys.polyerrors import PolynomialError


class GeometryInputError(ValueError):
    """Raised when input is outside the declared exact symbolic domain."""


def _validate_coordinates(coordinates: Sequence[Symbol]) -> tuple[Symbol, ...]:
    coords = tuple(coordinates)
    if not coords:
        raise GeometryInputError("at least one coordinate is required")
    if any(not isinstance(x, Symbol) for x in coords):
        raise GeometryInputError("coordinates must be SymPy Symbols")
    if len(set(coords)) != len(coords):
        raise GeometryInputError("coordinates must be distinct")
    return coords


def _validate_square_field(
    field: MatrixBase, coordinates: Sequence[Symbol]
) -> tuple[Symbol, ...]:
    coords = _validate_coordinates(coordinates)
    if not isinstance(field, MatrixBase):
        raise GeometryInputError("field must be a SymPy matrix")
    if field.rows != field.cols:
        raise GeometryInputError("field matrix must be square")
    if field.rows != len(coords):
        raise GeometryInputError("matrix dimension must equal coordinate count")
    return coords


def exact_zero(expression: sp.Expr, coordinates: Sequence[Symbol]) -> bool:
    """Decide equality to zero in a rational-function field over Q.

    The supplied coordinates and any additional free symbols are treated as
    algebraically independent generators. The result is an identity in that
    rational-function field; it does not assert pointwise equality at poles
    or establish regularity on a chosen geometric domain.
    """
    coords = _validate_coordinates(coordinates)
    expr = sp.sympify(expression)
    if expr.has(sp.Float):
        raise GeometryInputError(
            "floating-point coefficients are not accepted in exact mode"
        )
    try:
        expr = sp.cancel(sp.together(expr))
        numerator, denominator = sp.fraction(expr)
        if denominator == 0:
            raise GeometryInputError("expression has an identically zero denominator")
        generators = tuple(
            sorted(set(coords).union(expr.free_symbols), key=sp.default_sort_key)
        )
        if not generators:
            return expr == 0
        polynomial = sp.Poly(sp.expand(numerator), *generators, domain=sp.QQ)
    except PolynomialError as exc:
        raise GeometryInputError(
            "only rational functions over Q are supported by exact_zero"
        ) from exc
    return polynomial.is_zero


def nijenhuis_torsion(
    field: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return N_L(∂_i, ∂_j)^k for i < j using the coordinate formula.

    N^k_ij = L^p_i ∂_p L^k_j - L^p_j ∂_p L^k_i
             + L^k_p (∂_j L^p_i - ∂_i L^p_j).

    Returned indices are zero-based. The convention corresponds to
    N_L(X,Y) = L²[X,Y] + [LX,LY] - L[LX,Y] - L[X,LY].
    """
    coords = _validate_square_field(field, coordinates)
    n = len(coords)
    result: dict[tuple[int, int, int], sp.Expr] = {}
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(n):
                value = sp.S.Zero
                for p in range(n):
                    value += (
                        field[p, i] * sp.diff(field[k, j], coords[p])
                        - field[p, j] * sp.diff(field[k, i], coords[p])
                        + field[k, p]
                        * (
                            sp.diff(field[p, i], coords[j])
                            - sp.diff(field[p, j], coords[i])
                        )
                    )
                result[(k, i, j)] = sp.cancel(sp.expand(value))
    return result


def nijenhuis_torsion_from_brackets(
    field: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Compute coordinate-basis torsion directly from Lie brackets.

    This deliberately separate implementation is useful as a cross-check of
    the expanded coordinate formula. It uses
    N_L(∂_i,∂_j)=[L∂_i,L∂_j]-L[L∂_i,∂_j]-L[∂_i,L∂_j].
    """
    coords = _validate_square_field(field, coordinates)
    n = len(coords)

    def bracket(left: list[sp.Expr], right: list[sp.Expr]) -> list[sp.Expr]:
        return [
            sp.cancel(
                sp.expand(
                    sum(
                        left[p] * sp.diff(right[k], coords[p])
                        - right[p] * sp.diff(left[k], coords[p])
                        for p in range(n)
                    )
                )
            )
            for k in range(n)
        ]

    result: dict[tuple[int, int, int], sp.Expr] = {}
    for i in range(n):
        for j in range(i + 1, n):
            left = [field[p, i] for p in range(n)]
            right = [field[p, j] for p in range(n)]
            basis_i = [sp.S.One if p == i else sp.S.Zero for p in range(n)]
            basis_j = [sp.S.One if p == j else sp.S.Zero for p in range(n)]
            first = bracket(left, right)
            second = bracket(left, basis_j)
            third = bracket(basis_i, right)
            for k in range(n):
                value = first[k] - sum(
                    field[k, p] * (second[p] + third[p]) for p in range(n)
                )
                result[(k, i, j)] = sp.cancel(sp.expand(value))
    return result



def _torsion_component(
    torsion: dict[tuple[int, int, int], sp.Expr],
    output: int,
    left: int,
    right: int,
) -> sp.Expr:
    """Read an antisymmetric torsion component from the i < j storage."""
    if left == right:
        return sp.S.Zero
    if left < right:
        return torsion[(output, left, right)]
    return -torsion[(output, right, left)]


def haantjes_torsion(
    field: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return H_L(∂_i,∂_j)^k for i < j.

    The convention is
        H_L(X,Y) = L² N_L(X,Y) + N_L(LX,LY)
                   - L N_L(LX,Y) - L N_L(X,LY).

    Since N_L is tensorial, its values on L∂_i and L∂_j are computed by
    pointwise contraction of the Nijenhuis components. This routine is exact
    over the same rational-function domain as nijenhuis_torsion.
    """
    coords = _validate_square_field(field, coordinates)
    n = len(coords)
    torsion = nijenhuis_torsion(field, coords)
    result: dict[tuple[int, int, int], sp.Expr] = {}
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(n):
                value = sp.S.Zero
                for p in range(n):
                    for q in range(n):
                        value += (
                            field[k, p] * field[p, q]
                            * _torsion_component(torsion, q, i, j)
                        )
                        value += (
                            field[p, i] * field[q, j]
                            * _torsion_component(torsion, k, p, q)
                        )
                        value -= (
                            field[k, p] * field[q, i]
                            * _torsion_component(torsion, p, q, j)
                        )
                        value -= (
                            field[k, p] * field[q, j]
                            * _torsion_component(torsion, p, i, q)
                        )
                result[(k, i, j)] = sp.cancel(sp.expand(value))
    return result


def is_haantjes(field: MatrixBase, coordinates: Sequence[Symbol]) -> bool:
    """Return whether all computed Haantjes torsion components vanish exactly."""
    coords = _validate_square_field(field, coordinates)
    return all(
        exact_zero(value, coords)
        for value in haantjes_torsion(field, coords).values()
    )

def is_nijenhuis(field: MatrixBase, coordinates: Sequence[Symbol]) -> bool:
    """Return whether all computed torsion components vanish exactly."""
    coords = _validate_square_field(field, coordinates)
    return all(
        exact_zero(value, coords)
        for value in nijenhuis_torsion(field, coords).values()
    )


def mixed_nijenhuis_torsion(
    left: MatrixBase, right: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return N_(L+M) - N_L - N_M, the mixed compatibility obstruction.

    If L and M are individually Nijenhuis, their sum is Nijenhuis exactly
    when this mixed tensor vanishes. This is a pairwise criterion, not a claim
    that arbitrary Nijenhuis operators are automatically compatible.
    """
    coords = _validate_square_field(left, coordinates)
    _validate_square_field(right, coords)
    if left.shape != right.shape:
        raise GeometryInputError("operator fields must have equal dimensions")
    n_left = nijenhuis_torsion(left, coords)
    n_right = nijenhuis_torsion(right, coords)
    n_sum = nijenhuis_torsion(left + right, coords)
    return {
        key: sp.cancel(sp.expand(n_sum[key] - n_left[key] - n_right[key]))
        for key in n_sum
    }


def deformation_linearization(
    field: MatrixBase, variation: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return the first variation D_L(A) of N_L in direction A.

    Since N_L is quadratic in L, this is exactly
    N_(L+A) - N_L - N_A, i.e. the coefficient of ε in N_(L+εA).
    """
    return mixed_nijenhuis_torsion(field, variation, coordinates)


def poisson_jacobiator(
    bivector: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return Jacobiator coefficients for {f,g}=P^{ij} ∂_i f ∂_j g.

    J^{ijk} = P^{iℓ}∂_ℓP^{jk} + P^{jℓ}∂_ℓP^{ki}
             + P^{kℓ}∂_ℓP^{ij}, for i < j < k.
    """
    coords = _validate_square_field(bivector, coordinates)
    n = len(coords)
    if any(
        not exact_zero(bivector[i, j] + bivector[j, i], coords)
        for i in range(n)
        for j in range(n)
    ):
        raise GeometryInputError("bivector matrix must be skew-symmetric")
    result: dict[tuple[int, int, int], sp.Expr] = {}
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(j + 1, n):
                value = sp.S.Zero
                for ell in range(n):
                    value += (
                        bivector[i, ell] * sp.diff(bivector[j, k], coords[ell])
                        + bivector[j, ell] * sp.diff(bivector[k, i], coords[ell])
                        + bivector[k, ell] * sp.diff(bivector[i, j], coords[ell])
                    )
                result[(i, j, k)] = sp.cancel(sp.expand(value))
    return result


def is_poisson(bivector: MatrixBase, coordinates: Sequence[Symbol]) -> bool:
    """Return whether a skew bivector satisfies the Jacobi identity exactly."""
    coords = _validate_square_field(bivector, coordinates)
    return all(
        exact_zero(value, coords)
        for value in poisson_jacobiator(bivector, coords).values()
    )


def poisson_pencil_obstruction(
    left: MatrixBase, right: MatrixBase, coordinates: Sequence[Symbol]
) -> dict[tuple[int, int, int], sp.Expr]:
    """Return the mixed Jacobi coefficient for P_λ = P0 + λ P1.

    If P0 and P1 are individually Poisson, the pencil is Poisson for every
    scalar λ exactly when this mixed coefficient vanishes.
    """
    coords = _validate_square_field(left, coordinates)
    _validate_square_field(right, coords)
    if left.shape != right.shape:
        raise GeometryInputError("bivectors must have equal dimensions")
    j0 = poisson_jacobiator(left, coords)
    j1 = poisson_jacobiator(right, coords)
    js = poisson_jacobiator(left + right, coords)
    return {
        key: sp.cancel(sp.expand(js[key] - j0[key] - j1[key]))
        for key in js
    }
