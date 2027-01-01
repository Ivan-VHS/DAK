# Cascade — scientific computing maturity and release roadmap

Apply the ecosystem finish-to-release doctrine while preserving Kaskad's current mathematics-first research-corpus authority. Do not silently convert authoritative proofs, axioms or claims into software, or replace the corpus with a generic application. Treat the MATLAB-like computational environment as a separately scoped product capability built on verified foundations.

## Delivery sequence

1. **Baseline and scope audit:** distinguish authoritative mathematics/research assets, existing computational support, proposed runtime/package capabilities and documented dependencies. Record what is implemented versus planned.
2. **Scientific integrity:** preserve provenance, citations, exact arithmetic where required, epistemic status and proof-vs-computation distinctions. Add validation against accidental changes to canonical research material.
3. **Numerical foundation:** define array/matrix representations, precision policy, error behavior and reproducibility; benchmark actual kernels and document supported numeric domains.
4. **Computational vertical slice:** execute a representative script/workflow through the chosen Reaper/Pytyliki support path and produce deterministic, validated output.
5. **MATLAB-like capabilities by evidence:** prioritize core array operations, linear algebra backend integration, plotting/data export and numerical routines only where scope and tests support them. BLAS/LAPACK use must include license/provenance and backend verification.
6. **Tool migration:** migrate legacy support tools only after Reaper/Pytyliki replacements demonstrate equivalent validated output and preserve IDs, links and provenance; do not add new third-language tooling contrary to repository policy.
7. **Integration and performance:** verify Reaper workflow, Oplag extension boundary and Ventu visualization/export integration through stable contracts.
8. **Release readiness:** reproducible scientific examples, numerical regression vectors, dependency/license audit, docs, known numerical limitations, clean build/test evidence and release candidate.

## Definition of done

A declared supported scientific workflow runs reproducibly, outputs are independently validated, and research claims remain distinct from computational observations.