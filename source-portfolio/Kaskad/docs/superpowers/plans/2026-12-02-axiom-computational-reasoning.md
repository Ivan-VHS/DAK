# AXIOM Computational Reasoning — Kaskad Plan

**Goal:** specify a mathematical profile for probabilistic engineering values and computational evidence without modifying K3 or turning Kaskad into a runtime product.

**Architecture:** Kaskad owns definitions, equations, evidence taxonomy, JSON Schema and reference records. Reaper owns the user-facing .rpr contract and bounded workflow. Pytyliki owns native numerical kernels after independent contracts and parity evidence.

**Tech:** Markdown/LaTeX, JSON Schema 2020-12, machine-readable JSON examples. No new Python, JavaScript, shell or third-language implementation.

## Task 1 — Freeze epistemic boundaries
- [x] Distinguish exact K3 values, random variables, model assumptions and computational evidence.
- [x] Separate aleatory and epistemic uncertainty.
- [x] Define confidence, credible, prediction, coverage and deterministic-bound intervals as different record kinds.

## Task 2 — Formalize propagation
- [x] Record first and second moments and their limitations.
- [x] Define covariance-aware addition and affine scaling.
- [x] Define product moments only under explicit independence and finite-moment assumptions.
- [x] Mark delta-method and Monte-Carlo work as approximate/experimental, with reproducibility requirements.

## Task 3 — Decision and evidence model
- [x] Define feasible sets, chance constraints, Pareto dominance, provenance DAG, drift candidates and precision tiers.
- [x] Make UI graph encoding semantics explicit without claiming an existing GUI implementation.
- [x] Maintain orthogonal mathematical, computational and implementation statuses.

## Task 4 — Repository integration
- [x] Add axiom.computational-reasoning/v1 specification.
- [x] Add axiom.probabilistic-value/v1 JSON Schema.
- [x] Add a reference value demonstrating a normal-model assumption and a separately typed coverage interval.
- [x] Link the profile from the documentation index, schema catalog and README.
