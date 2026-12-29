# Research roadmap: Nijenhuis geometry and integrable systems

**Status:** proposed research programme; not a list of established results.  
**Reference date:** 2026-11-28.

## Research target

Build an independent, reproducible computational and formal-verification layer for selected structures appearing in the published research of A. Yu. Konyaev and coauthors. The objective is to test explicit identities, find small counterexamples to over-strong conjectures, explore parameter strata, and prepare suitable lemmas for formal proof. The programme does not alter the definitions or authorship of the cited mathematics.

## Work packages

### WP-01 — Nijenhuis coordinate calculus

- Derive the coordinate formula from the Lie-bracket definition in a fixed index convention.
- Verify tensoriality under coordinate changes on explicit examples.
- Add tests for dimension 1–4 and polynomial matrices with bounded degree.
- Record exact counterexamples as permanent regression fixtures.

### WP-02 — Compatible operator pencils

- Compute the mixed torsion `N_(L+M)-N_L-N_M`.
- Check polynomial pencils `L_t=L_0+tL_1` coefficient by coefficient.
- Separate individual Nijenhuis conditions from pairwise compatibility.
- Search bounded coefficient families for minimal counterexamples and classify only after a proof of coverage.

### WP-03 — Deformation theory

- Verify the expansion `N_(L+εA)=N_L+εD_L(A)+ε²N_A`.
- Specify the space of allowed variations and the coordinate-equivalence relation.
- Define the first-order deformation quotient only after showing that coordinate variations lie in the kernel.
- Derive second-order obstruction conditions and prove independence from choices.
- Do not call the quotient a cohomology until a well-defined complex and differential identities have been established.

### WP-04 — Poisson pencils

- Compute the Schouten/Jacobi condition in exact local coordinates.
- Check each endpoint bivector and the mixed coefficient separately.
- Add rank and Casimir calculations as distinct modules.
- Extend to general multivectors only with a documented Schouten sign convention.

### WP-05 — Poisson–Nijenhuis compatibility

- Define the exact compatibility contract for `(P,L)` from a cited mathematical source.
- Check all required identities, not only `N_L=0` and Poissonity of `LP`.
- Test both positive examples and negative examples.
- Distinguish local nondegenerate assumptions from singular or variable-rank cases.

### WP-06 — Frobenius pencils and algebraic strata

- Represent finite-dimensional algebra products by structure constants.
- Encode associativity, commutativity, unit and Frobenius-form constraints as polynomial equations.
- Use Groebner bases or exact real-algebraic methods for explicitly bounded classification problems.
- Reconcile every computational classification with a mathematical proof of completeness.

### WP-07 — BKM and Lax identities

- Represent differential operators as sparse formal operator polynomials.
- Implement composition and commutator with explicit coefficient ordering.
- Substitute the PDE and verify the Lax residual exactly.
- Treat discovery of a candidate Lax pair separately from proof that it is equivalent to the PDE.
- Record function spaces and boundary conditions for the spectral problem.

### WP-08 — Finite-dimensional reductions

- Encode the embedding of a finite-dimensional invariant family into the PDE state space.
- Verify the tangency identity `Dι(z)·F(z)=𝓕(ι(z))` for each claimed reduction.
- Establish existence, uniqueness and regularity assumptions separately.
- Study whether a reduction is merely sufficient or complete for a declared class of solutions.

### WP-09 — Spectral strata and singularities

- Compute characteristic polynomials, discriminants and ranks of powers `(L-λI)^j`.
- Use exact algebraic methods to partition parameter space in explicitly bounded polynomial families.
- Do not infer Jordan form from the characteristic discriminant alone.
- Relate a computed stratum to a geometric normal form only after proving the required theorem.

### WP-10 — Formal proof track

- Start from the tensor definition and coordinate lemma.
- Formalize only statements with stable definitions and explicit hypotheses.
- Use Lean/mathlib or TauCeti where their manifold and smoothness abstractions fit the intended generality.
- A proof for almost-complex structures `J²=-I` must not be presented as proof for arbitrary Nijenhuis endomorphisms.

## Computational evidence policy

Every report records:

- repository commit SHA;
- Python and SymPy versions;
- exact command;
- input family and parameter bounds;
- exact coefficient domain;
- result and any counterexamples;
- proof obligation not discharged by the computation.

A finite parameter sweep establishes only the checked finite range. Symbolic simplification establishes an identity only in its declared expression domain. Numerical testing is evidence about the tested samples, not a proof of a universal statement.

## Cross-repository integration map

| Repository | Relevant role | Current decision |
|---|---|---|
| `Ivan-VHS/Kaskad` | Mathematical sources, claim provenance, open problems, exact symbolic research evidence | Host this independent, attributed research track; keep it outside K3 axioms |
| `Ivan-VHS/Reaper` | Possible future typed front end and workflow for exact mathematical objects | No implementation claim; first needs exact rational, polynomial, sparse tensor and sound type contracts |
| `Ivan-VHS/Pytyliki` | Optional bounded C11 numeric kernels after profiling | No change now; existing compute profile is not a symbolic CAS |
| `Ivan-VHS/DAK` | Operating-system platform | No direct mathematical dependency identified; no change |
| `Ivan-VHS/OPlague` | Driver/application tooling | No direct mathematical dependency identified; no change |
| `Ivan-VHS/VentuSample` | Audio DSP | No direct mathematical dependency identified; no change |

## Stop conditions

Do not merge an extension if it:

- changes K3's radix-1000 positional axioms;
- implies that a cited theorem is authored by Kaskad or Ivan-VHS;
- declares a finite experiment to prove a universal theorem;
- treats a symbolic simplifier's zero result as a proof outside its declared domain;
- silently imports or copies third-party code without preserving its license;
- claims the full Nijenhuis theory or a complete CAS has been implemented.

## Published open problems and current frontier (literature snapshot: 2026-11-28)

This section anchors the proposed work packages in published or publicly available research. It records questions and mathematical frontiers, not claims that the research bench has solved them.

### A. Open questions explicitly raised in the Nijenhuis-geometry research programme

Bolsinov, Konyaev and Matveev's survey *Research problems on relations between Nijenhuis geometry and integrable systems* identifies local, singular and global questions. The roadmap should prioritize the following concrete branches:

1. **Intermediate singularity types.** Extend the study beyond the two convenient extremes of scalar-type and (gl)-regular points. The target is a classification of intermediate spectral/Jordan types, with explicit local models and the hypotheses under which each model is realizable by a Nijenhuis operator.
2. **Global geometry.** Determine which local normal forms and characteristic distributions extend globally, and identify topological obstructions. A local coordinate normal form is not a global classification.
3. **F-manifold singularities and unity fields.** Investigate the conditions on a unity field and Nijenhuis operator at differentially nondegenerate points, including the existence or nonexistence of additional relations such as (L_e\widetilde L=0) in the exact setting specified by the relevant problem. Seek explicit examples and counterexamples before attempting a general theorem.
4. **Left-symmetric algebra realizations.** Characterize which left-symmetric algebras arise from the tangent algebra of a Nijenhuis-geometric singularity and which algebraic restrictions are forced by the geometry.
5. **BKM integrability criteria.** For a candidate hydrodynamic-type system, determine exactly which tests establish that it belongs to the BKM class. Separate the existence of a bi-Hamiltonian representation, commuting conservation laws, symmetries, stationary reductions and finite-gap solutions; these properties are related but not interchangeable.
6. **Finite-gap and spectral questions.** Establish the assumptions under which a finite-dimensional reduction really yields a finite-gap-type solution of the original PDE, and determine how degenerations of spectral data affect regularity and completeness.

### B. Non-diagonal Killing tensors and Jordan transitions

The 2025 preprint by Bolsinov, Konyaev and Matveev on the Stäckel problem for non-diagonal Killing tensors studies integrable geodesic Hamiltonians with quadratic-in-momenta commuting integrals, including self-adjoint endomorphism fields with nontrivial Jordan blocks and changes of Segre type. A subsequent 2026 preprint, *Duality of operator Frobenius algebras and solution of Eisenhart–Stäckel problem in the non-diagonal case* (arXiv:2604.03195), claims a solution of the non-diagonal Eisenhart–Stäckel problem for arbitrary Segre characteristic and dimension under its stated assumptions. Accordingly, this roadmap does not treat that same classification as an untouched open problem; it targets independent verification, the exact scope of the hypotheses, singular/degenerate boundary cases and extensions beyond the stated commuting-operator setting.

Add the following tasks:

- Encode the Killing-tensor equations and pairwise compatibility of the endomorphism fields as exact differential-polynomial constraints in local coordinates.
- Verify the Poisson commutation of the quadratic integrals independently from the Killing equations.
- Classify parameter loci where the Segre characteristic changes; the characteristic discriminant alone is not enough to recover the Jordan type.
- Study continuation of the integrals and their independence across Jordan-transition loci.
- Treat generalized reciprocal transformations as maps with explicit nondegeneracy and invertibility hypotheses.
- Separate local separability from global completeness of the geodesic flow.

### C. Infinite-dimensional Banach/Hardy/Hankel direction

The 2026 preprint by Konyaev and Topalov, *Classes of integrable metrics on Banach spaces*, expands the programme from finite-dimensional manifolds to weak metrics on Hardy-type spaces, Hankel operators and infinite families of conservation laws.

This direction requires a separate analytic layer; finite-dimensional symbolic matrix tests do not validate it. Priorities:

1. Specify the Banach/Hilbert spaces, dense domains, Sobolev regularity, and mapping properties of every operator.
2. Prove that the proposed Poisson brackets and Hamiltonian vector fields are well-defined on the declared function spaces; state when they extend continuously and when they do not.
3. Establish domains, boundedness/compactness and spectral properties of the Hankel operators used in the construction.
4. Verify the Nijenhuis property on a common invariant dense domain and prove that the relevant compositions and closures are legitimate.
5. Analyse the coupling transform as a genuine map between spaces of metrics and integrals: well-definedness, preservation of the required structures, invertibility or loss of information, and convergence of iteration.
6. Prove functional independence and involutivity of the generated conservation laws in the declared function space.
7. Compare finite-dimensional approximations with the infinite-dimensional construction, recording which conclusions pass to the limit and which require uniform estimates.

### D. BKM hierarchy: from Lax identity to analytic integrability

The published Lax-pair construction for the BKM hierarchy provides a concrete verification target. The next layer should not stop after obtaining a formal zero-curvature identity.

- Verify the operator identity (\mathcal L_t=[\mathcal P,\mathcal L]) (or the paper's chosen sign convention) coefficient by coefficient in the correct differential-operator algebra.
- State the function space, operator domains, boundary conditions and decay or periodicity assumptions.
- Prove that the Lax flow preserves the relevant spectral data under those assumptions.
- Derive the conservation laws and prove their mutual involutivity where claimed.
- Analyse possible finite-time blow-up and continuation criteria separately from formal integrability.
- Compare inverse-scattering, zero-curvature, recursion-operator and finite-gap approaches only after specifying the class of solutions on which each method applies.

## Updated priority order

1. Exact coordinate calculus, mixed torsion/Jacobi obstructions, and independent formula cross-checks.
2. Intermediate singularities, spectral strata and deformation-obstruction theory.
3. F-manifold unity/singularity questions and the relation to left-symmetric algebras.
4. Degenerate Poisson/Frobenius pencils and their algebraic strata.
5. BKM Lax identities plus analytic domains and conservation-law verification.
6. Non-diagonal Killing tensors, Jordan transitions and Stäckel integrability.
7. Haantjes and higher-level Nijenhuis torsion, including complex spectra and non-gl-regular cases.
8. Operator Frobenius duality and the exact hypotheses behind non-diagonal Eisenhart–Stäckel classification.
9. Infinite-dimensional Banach/Hardy/Hankel geometry, with its own functional-analytic validation track.
10. Global topology and completeness questions.

The finite-dimensional symbolic prototype currently supports exact local Nijenhuis, Haantjes and Poisson-tensor checks. It does not implement or verify the general classification theorems, the operator-Frobenius duality theorem, the BKM analytic theory, or the infinite-dimensional Banach/Hardy/Hankel results.

### E. Haantjes operators and higher Nijenhuis torsion

The June 2026 preprint by Bolsinov, Konyaev and Matveev, *Local description of gl-regular Haantjes operators* (arXiv:2606.04985), moves beyond the zero-Nijenhuis-torsion class to operators with vanishing Haantjes torsion. It reports a complete local description for gl-regular Haantjes operators, splitting results for general operators, treatment of generalized Nijenhuis torsion of arbitrary level, and a treatment of complex eigenvalues.

This is a distinct extension, not a relabelling of Nijenhuis geometry. The relation (N_L=0\Rightarrow H_L=0) holds, while the converse is not generally valid. The research bench now implements the local Haantjes tensor formula separately from the Nijenhuis tensor and includes positive and negative examples.

Next steps:

1. Verify the Haantjes coordinate formula against its tensor definition by an independent Lie-bracket expansion.
2. Build exact examples separating (N_L=0), (H_L=0), and (H_L\ne0).
3. Study the relationship between gl-regular Haantjes normal forms and the polynomial representation (L=p(M)) by a suitable Nijenhuis operator, keeping all eigenvalue-separation and genericity conditions explicit.
4. Extend beyond gl-regularity: splitting, repeated eigenvalues, changing Segre type and complex eigenvalues.
5. Explore generalized Nijenhuis torsions of higher level as a hierarchy of tensorial constraints; define each level precisely and do not infer the vanishing of one level from another without proof.
6. Determine which Haantjes structures induce compatible Poisson, Frobenius, or integrable-system constructions and state the additional hypotheses required.

### F. Duality of operator Frobenius algebras and the Eisenhart–Stäckel problem

The April 2026 preprint by Bolsinov, Konyaev and Matveev, arXiv:2604.03195, introduces a duality for Frobenius algebras of operator fields. Under the stated mutual-symmetry assumption, it proves transfer of mutual-symmetry properties to the dual operator Frobenius algebra and applies the construction to the non-diagonal Eisenhart–Stäckel problem for arbitrary Segre characteristic and dimension.

The computational and mathematical programme should now focus on:

1. Formalize the operator Frobenius algebra axioms, the duality map and the mutual-symmetry hypothesis as separate typed objects.
2. Verify finite-dimensional structure-constant identities for exact rational examples, including degenerate and non-semisimple cases.
3. Check which hypotheses are necessary, which are only sufficient, and whether the duality is involutive or admits a canonical inverse in the stated category.
4. Independently verify the construction of quadratic first integrals and their Poisson commutativity from the exact tensor conditions.
5. Explore singular and degenerate limits excluded by nondegeneracy assumptions.
6. Track how the dual algebra produces hydrodynamic-type systems and identify the precise conditions for their integrability.
7. Preserve the distinction between the 2026 preprint's claimed theorem and any new extensions not covered by it.


