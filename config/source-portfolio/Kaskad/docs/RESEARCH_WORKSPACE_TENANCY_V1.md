# Kaskad research workspace tenancy v1

Contract: rforge.saas-control-plane.v1
Product mode: mathematics-first, documentation-first, local by default

The adapter binds a research workspace to a tenant, workspace ID and principal role. Reproducible computation records require source revision, dataset digest, deterministic seed, bounded steps and bounded memory. A positive computation admission is explicitly labelled computation-only, never proof.

The adapter does not change mathematical source, axioms, definitions, claims, proofs, citations or epistemic statuses. External transfer remains denied by default. This is a policy adapter, not a hosted research service or proof assistant.

## Cumulative computation quota helper

The Reaper policy module exposes `kaskad_computation_quota_decision(used, requested, limit)` as a pure decision function. It requires nonnegative integer usage counters, accepts an integer limit, treats a negative limit as explicitly unlimited, and returns the projected usage, remaining quota or exact overage. It does not store counters, perform billing or bypass the existing tenant/workspace, reproducibility, per-run step and memory checks. Computation remains computation-only evidence.
