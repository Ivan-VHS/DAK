# Exact symbolic research bench for Nijenhuis, Haantjes and Poisson structures


**Status:** independent computational research prototype, revision 0.1.0  
**Scope:** exact local-coordinate identities for finite-dimensional matrix fields over rational-function domains  
**Relation to Kaskad/K3:** external-mathematics research track; not part of the K3 axioms and does not change the radix-1000 core  
**Authorship:** original prototype code in this directory is maintained in Kaskad. The mathematical constructions and published results cited below retain their original authorship.

## Purpose

This small research bench turns selected formulas from Nijenhuis and Poisson geometry into reproducible exact calculations. Its first goal is deliberately narrow: provide a dependable independent check for coordinate formulas, mixed compatibility obstructions, and low-dimensional examples before attempting broader classification or proof-assistant formalization.

It is not a computer algebra system for differential geometry, not a formal proof assistant, and not an implementation of the whole research programme of A. Yu. Konyaev and coauthors. It does not certify any theorem in their publications. It is not copied from or a fork of the upstream `PoissonGeometry` project.

## Mathematical conventions

Let `M` be an `n`-dimensional coordinate chart with coordinates `x^1, ..., x^n`. A field of endomorphisms of the tangent bundle is represented locally by a matrix `L = (L^i_j)`. We use

\[
N_L(X,Y)=L^2[X,Y]+[LX,LY]-L[LX,Y]-L[X,LY].
\]

For coordinate vector fields, the tested components are

\[
N^k{}_{ij}=
L^p{}_i\,\partial_p L^k{}_j
-L^p{}_j\,\partial_p L^k{}_i
+L^k{}_p\bigl(\partial_jL^p{}_i-\partial_iL^p{}_j\bigr),
\qquad i<j.
\]

Repeated indices are summed. Matrix row `k` is the output component and column `i` is the input component. Returned dictionary indices are zero-based. This convention is recorded explicitly to avoid sign and transpose ambiguity.

The torsion is quadratic in `L`. Therefore, for two fields `L` and `A`, its polarization

\[
B_L(A):=N_{L+A}-N_L-N_A
\]

is exactly the coefficient of `\varepsilon` in

\[
N_{L+\varepsilon A}=N_L+\varepsilon B_L(A)+\varepsilon^2N_A.
\]

If `N_L=0`, the first-order deformation condition is `B_L(A)=0`. This is only a first-order condition: extension to second and higher orders requires separate obstruction analysis.

For a skew bivector matrix `P`, the Jacobiator coefficients use the convention

\[
J^{ijk}=P^{i\ell}\partial_\ell P^{jk}
+P^{j\ell}\partial_\ell P^{ki}
+P^{k\ell}\partial_\ell P^{ij},
\qquad i<j<k.
\]

For a pencil `P_\lambda=P_0+\lambda P_1`, the mixed coefficient is

\[
B_P(P_0,P_1)=J(P_0+P_1)-J(P_0)-J(P_1).
\]

If both endpoint bivectors are Poisson, the pencil is Poisson for every scalar parameter exactly when this mixed coefficient vanishes.

## Current implementation

`symbolic.py` implements:

- `exact_zero`: exact zero testing in a rational-function field over `Q`;
- `nijenhuis_torsion` and an independent Lie-bracket expansion `nijenhuis_torsion_from_brackets`;
- `haantjes_torsion` and `is_haantjes`, computed from the Nijenhuis tensor by the defining Haantjes expression;
- `is_nijenhuis`;
- `mixed_nijenhuis_torsion` and `deformation_linearization`;
- `poisson_jacobiator` and `is_poisson`;
- `poisson_pencil_obstruction`.

The exact arithmetic boundary is intentionally strict. Floating-point coefficients and expressions outside the rational-function domain are rejected. Equality is interpreted as an identity of rational functions; the tool does not classify poles, removable singularities, or pointwise behaviour on a prescribed geometric domain.

## Exact checks already included

The test suite currently contains 22 automated test cases. The main coverage categories include:

1. A diagonal Nijenhuis operator `diag(x,y)`.
2. A scalar operator `f I` with nonconstant polynomial `f`.
3. A cross-coordinate example `diag(y,0)` with an explicitly nonzero torsion component.
4. Invariance of a zero-torsion example under an explicit nonlinear coordinate change.
5. Agreement of the expanded coordinate formula with a separate Lie-bracket computation on a non-diagonal three-dimensional polynomial matrix.
6. A compatible Nijenhuis pencil checked with a symbolic parameter.
7. The diagonal two-dimensional formula
   \[
   N^1{}_{12}=(a-b)\partial_y a,
   \qquad
   N^2{}_{12}=(a-b)\partial_x b.
   \]
8. A counterexample showing that two Nijenhuis operators need not be compatible: `L=x I` and `A=diag(1,0)` each have zero torsion, while the mixed component of `N_{L+A}` is exactly `1`.
9. A compatible diagonal pair `diag(x,0)` and `diag(0,y)`.
10. A scalar identity deformation with vanishing first variation.
11. A constant rank-two Poisson bivector in dimension three.
12. A skew bivector with an explicitly nonzero Jacobiator.
13. A counterexample showing that two Poisson bivectors need not be compatible: both endpoints are Poisson, but their mixed Jacobi coefficient is exactly 1.
14. A compatible Poisson pencil `P_1=z P_0`, where `z` is a Casimir of `P_0`.
15. Exact rational-function simplification and rejection of floating-point input.
16. Rejection of a non-skew bivector and expressions outside the supported rational-function domain.
17. The implication from Nijenhuis to Haantjes, a diagonal Haantjes operator that is not Nijenhuis, and a three-dimensional operator with nonzero Haantjes torsion.

These are finite symbolic checks on selected examples. They are not proofs of general classification statements.

## Reproduce

From the repository root:

```sh
python -m pip install -r research/nijenhuis/requirements.txt
PYTHONPATH=research/nijenhuis python -m unittest discover -s research/nijenhuis/tests -v
```

The exact version of SymPy is pinned in `requirements.txt`. The GitHub Actions workflow runs the same bounded test suite on its declared Python version.

## Current limits

- Finite-dimensional local coordinate charts only.
- Coefficients restricted to rational functions over `Q` in finitely many commuting symbols.
- No generic smooth-function oracle, transcendental simplifier, interval arithmetic, floating-point tolerance or numerical root solver.
- Haantjes torsion is checked for finite-dimensional local matrix fields, but no general Haantjes normal-form classifier is implemented.
- No full Schouten–Nijenhuis calculus for arbitrary multivectors.
- No full Poisson–Nijenhuis compatibility checker, recursion-operator engine, Frobenius-pencil classifier, Lax-pair solver or PDE solver.
- No claims about global manifolds, topology, completeness, global normal forms or classification of singular strata.
- No Lean theorem currently proves the implementation or its mathematical generalisations.

## Relationship to existing software

This project uses SymPy as an exact symbolic algebra dependency. It has been designed independently and does not copy source from the following projects:

- [`appliedgeometry/poissongeometry`](https://github.com/appliedgeometry/poissongeometry), an MIT-licensed local Poisson–Nijenhuis calculus toolkit accompanying *On Computational Poisson Geometry I: Symbolic Foundations* (Evangelista-Alvarado, Ruíz-Pantaleón and Suárez-Serrato). Its README explicitly notes the difficulty of deciding whether arbitrary symbolic expressions are zero.
- [SageMath multivector fields](https://github.com/sagemath/sage/blob/develop/src/sage/manifolds/differentiable/multivectorfield.py), which include Schouten–Nijenhuis brackets and are a candidate backend for broader multivector calculations.
- [TauCetiProject/TauCeti](https://github.com/TauCetiProject/TauCeti), which contains Lean formalizations of the Nijenhuis tensor for smooth almost-complex structures. This is a useful formalization precedent, but it is not a formalization of the full general `(1,1)`-operator theory considered here.

Any future reuse of external code must preserve its license, copyright notices, authorship and exact upstream revision. A dependency or citation does not transfer authorship of mathematical results.

## Research roadmap

The next steps, in order, are:

1. Add an independently derived coordinate-formula cross-check using the Lie-bracket definition.
2. Add full polynomial-parameter pencil tests and explicit counterexample fixtures.
3. Add exact sparse-polynomial representations and denominator/domain reports.
4. Add Schouten-bracket checks for arbitrary low-degree multivectors, subject to a precise sign convention.
5. Define and test Poisson–Nijenhuis compatibility as a separate contract; do not infer it from the two endpoint conditions alone.
6. Formalize the coordinate torsion identities and elementary lemmas in Lean, reusing established libraries only where their definitions match exactly.
7. Develop deformation-obstruction spaces only after specifying the differential complex, equivalence relation and proof of well-definedness.
8. Explore spectral-stratum computations and Groebner/CAD-based parameter classification for polynomial families.

Every new feature must include exact domains, a formula-level reference, boundary tests, at least one negative example, a reproducible command and a declared evidence status.


## Integration with the full Kaskad corpus

The local symbolic module is now one narrow direct bridge in a broader research programme. See [the full Kaskad–Konyaev synthesis](../../docs/KASKAD_KONYAEV_MATHEMATICAL_SYNTHESIS.md) and the [121-file crosswalk registry](../../docs/KASKAD_KONYAEV_CROSSWALK.v1.json). The machine-readable register separates direct formula-level implementation from conditional geometric, cohomological, Hamiltonian and PDE bridges; no global theorem or equivalence is inferred from the local calculator.
