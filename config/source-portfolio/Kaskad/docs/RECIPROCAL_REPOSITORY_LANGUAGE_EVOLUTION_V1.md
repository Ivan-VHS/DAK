# Reciprocal repository-language evolution — Kaskad

**Local profile:** `.vhs/reciprocal-evolution.v1.json`  
**Canonical rule:** [Reaper Reciprocal Repository-Language Evolution v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md)

## Repository ownership

Mathematics-first research, formal models, theorem claims and computational evidence repository.

## Two-way enrichment

**Repository → language**

- Mathematical structures, typed expressions, exact arithmetic constraints, proof obligations and uncertainty models may enrich Reaper's typed symbolic and formal-model libraries.
- Independent bounded computation and low-level numeric checks may enrich Pytyliki's exact and target-aware primitives.

**Language → repository**

- Mature Reaper models improve Kaskad's executable research workflows and reproducible evidence pipelines.
- Pytyliki verification primitives strengthen bounded independent computation while keeping mathematical claims and computation evidence distinct.

## Preservation boundaries

- Do not merge or rename domain notations into Reaper grammar without a versioned, tested language edition.
- A successful computation is not a proof; preserve proof sources, assumptions, uncertainty and provenance.
- Do not promote conjectures, heuristics or numerical evidence into theorems.

## Task rule

For every non-trivial task, inspect both directions before coding. Adapt useful invariants to the receiving language and architecture; never copy blindly or duplicate ownership. When a missing language feature blocks safe native implementation, evolve the owning language in the same task where feasible, add native positive/negative/boundary tests, then use the feature. Keep implementation maturity honest, effects explicit, peer calls versioned and security boundaries bounded. Record why a transfer is not applicable instead of creating decorative abstractions.

Each cross-boundary change records donor, receiver, direction, owner, adaptation, maturity before/after, source and test anchors, security/effect boundary and parity evidence. The Reaper 500,000-character production-source gate applies only to qualified Reaper `.rpr` code; it is not a padding target here.
