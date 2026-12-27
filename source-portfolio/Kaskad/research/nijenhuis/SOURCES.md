# Mathematical sources and attribution

This research track is an independent computational supplement. It does not claim authorship of the mathematical theories, definitions, theorems or classifications cited here. The listed works are by their named authors; several are collaborative papers.

## Nijenhuis geometry

1. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Nijenhuis geometry**, Advances in Mathematics (2022). DOI: https://doi.org/10.1016/j.aim.2021.108001. Foundational general treatment of Nijenhuis operators and their local geometry.
2. A. Yu. Konyaev, **Nijenhuis geometry II: Left-symmetric algebras and linearization problem for Nijenhuis operators**, Differential Geometry and its Applications (2021). DOI: https://doi.org/10.1016/j.difgeo.2020.101706. Relevant to scalar-type points, left-symmetric algebra structures and linearization.
3. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Nijenhuis geometry III: gl-regular Nijenhuis operators**, Revista Matemática Iberoamericana (2024). DOI: https://doi.org/10.4171/RMI/1416. Relevant to gl-regularity and local normal forms.
4. A. Yu. Konyaev, E. I. Antonov, **Nijenhuis operators with a unity and F-manifolds**, Journal of the London Mathematical Society (2024). DOI: https://doi.org/10.1112/jlms.12983. Relevant to Nijenhuis operators with a unity and F-manifolds.
5. E. S. Kogan, A. Yu. Konyaev, **Small Nijenhuis cohomologies and their properties**, Sbornik: Mathematics (2026). DOI: https://doi.org/10.4213/sm10373e. Relevant to small Nijenhuis cohomologies, their properties and singular cases.

## Poisson geometry and symbolic computation

6. M. A. Evangelista-Alvarado, J. C. Ruíz-Pantaleón, P. Suárez-Serrato, **On computational Poisson geometry I: Symbolic foundations**, Journal of Geometric Mechanics 13 (2021), 607–628. DOI: https://doi.org/10.3934/jgm.2021018. Accompanied by the independent MIT-licensed project https://github.com/appliedgeometry/poissongeometry.

## Integrable systems and applications

7. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Frobenius Pencils and Compatible Non-homogeneous Poisson Structures** (2023). DOI: https://doi.org/10.1007/s12220-023-01237-6.
8. A. Yu. Konyaev, **Geometry of Inhomogeneous Poisson Brackets, Multicomponent Harry Dym Hierarchies, and Multicomponent Hunter–Saxton Equations** (2022). DOI: https://doi.org/10.1134/S1061920822040100.
9. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Multicomponent KdV and Camassa–Holm equations** (2023). DOI: https://doi.org/10.4310/DPDE.2023.v20.n1.a4.
10. A. Yu. Konyaev, V. S. Matveev, **Lax pairs for BKM hierarchy** (2026). DOI: https://doi.org/10.1111/sapm.70314.

## Implementation references

- appliedgeometry/poissongeometry — MIT-licensed local Poisson–Nijenhuis calculus; the current research bench is an independent implementation and does not copy its source.
- SageMath multivector fields — Schouten–Nijenhuis bracket support: https://github.com/sagemath/sage/blob/develop/src/sage/manifolds/differentiable/multivectorfield.py.
- TauCetiProject/TauCeti — Lean formalizations concerning the Nijenhuis tensor of smooth almost-complex structures: https://github.com/TauCetiProject/TauCeti. This is a formalization precedent, not a verified formalization of the full general Nijenhuis-operator theory in the cited research.
- FormalCommons/symplectic-geometry issue 863 and PR 986 — formalization work on naturality and covariant formulas for Nijenhuis tensors in the almost-complex setting: https://github.com/FormalCommons/symplectic-geometry/issues/863 and https://github.com/FormalCommons/symplectic-geometry/pull/986.

## Attribution and reuse

Only formulas and mathematical facts needed to state the research problem are restated here in independent notation and exposition. No long passages, tables, figures or source files are copied from the cited publications or repositories. Before any future code reuse, the exact upstream revision and license must be reviewed and recorded, and all required copyright and license notices retained.

The publication list is not claimed to be exhaustive. New work should cite the exact theorem, section or equation used and distinguish an author's individual results from collaborative results.

## Explicit open-problem and current-frontier references

11. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Research problems on relations between Nijenhuis geometry and integrable systems** (2024 preprint; published in *2024 MATRIX Annals, Part I*, Springer Nature, 2026, pp. 229–268). arXiv:2410.04276, https://arxiv.org/abs/2410.04276; book chapter DOI: https://doi.org/10.1007/978-3-032-16202-1_8. This is a direct source for the intermediate singularity, global-geometric, F-manifold and BKM questions listed in the roadmap. The tasks are retained as open research questions, not represented as results.
12. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Stäckel problem for non-diagonal Killing tensors: Yano–Patterson lifts, algebra of strong symmetries and quadratic in momenta integrals** (2025 preprint; accepted to *Journal of Nonlinear Science* according to the coauthor's publications list). arXiv:2512.17609, https://arxiv.org/abs/2512.17609. Relevant to non-diagonal self-adjoint Killing tensors, Jordan blocks, Segre-type changes, quadratic integrals and hydrodynamic-type systems.
13. A. Yu. Konyaev, P. Topalov, **Classes of integrable metrics on Banach spaces** (2026), arXiv:2610.22235. https://arxiv.org/abs/2610.22235. Relevant to weak metrics on Hardy-type spaces, Hankel operators, Nijenhuis fields, conservation laws and coupling transforms.

These sources extend the earlier finite-dimensional picture. In particular, the Banach/Hardy/Hankel work requires functional-analytic hypotheses and operator-domain control that are outside the current symbolic prototype.

14. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Duality of operator Frobenius algebras and solution of Eisenhart–Stäckel problem in the non-diagonal case** (2026), arXiv:2604.03195. https://arxiv.org/abs/2604.03195. The preprint introduces duality for Frobenius algebras of operator fields, proves transfer of mutual-symmetry properties under its stated assumptions, and applies this to the Eisenhart–Stäckel problem for arbitrary Segre characteristic and dimension.
15. A. V. Bolsinov, A. Yu. Konyaev, V. S. Matveev, **Local description of gl-regular Haantjes operators** (2026), arXiv:2606.04985. https://arxiv.org/abs/2606.04985. The preprint studies vanishing Haantjes torsion, local normal forms for gl-regular Haantjes operators, splitting for general cases, generalized Nijenhuis torsion of higher levels, and complex eigenvalues.
16. V. S. Matveev's maintained publications list, updated October 2026: https://users.fmi.uni-jena.de/~matveev/Forschung/publications.html. Used only to verify the reported submission/acceptance status of the 2026 Haantjes and operator-Frobenius papers and the acceptance status of the non-diagonal Stäckel paper; the arXiv manuscripts remain the mathematical source.

