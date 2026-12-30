# Reciprocal repository-language evolution — Pytyliki

**Local profile:** `.vhs/reciprocal-evolution.v1.json`  
**Canonical rule:** [Reaper Reciprocal Repository-Language Evolution v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md)

## Repository ownership

Native systems and bounded host-mechanism repository; owns fixed-width contracts, memory, CPU/SIMD, target constraints and hardware-facing primitives.

## Two-way enrichment

**Repository → language**

- Native ABI, memory ownership, alignment, buffer lifetime, fixed-width numeric and processor constraints become native language types, diagnostics, semantics and standard-library contracts.
- Hardware and target capabilities become explicit capability-gated interfaces, never ambient effects.

**Language → repository**

- Mature Pytyliki primitives become bounded native services and target-specific mechanisms used by Reaper and peer repositories.
- Reaper supplies application policy and workflow orchestration through explicit versioned contracts.

## Preservation boundaries

- Keep Iron Syntax, PFL and System Array maturity labels honest; partial syntax or the C11 ABI is not a complete general-purpose compiler.
- Read-only hardware inspection is the default; MMIO, DMA, firmware and privileged writes require separate authorization, effects, limits and recovery evidence.
- Preserve stable C ABI v1 until a parity-tested replacement is approved.

## Task rule

For every non-trivial task, inspect both directions before coding. Adapt useful invariants to the receiving language and architecture; never copy blindly or duplicate ownership. When a missing language feature blocks safe native implementation, evolve the owning language in the same task where feasible, add native positive/negative/boundary tests, then use the feature. Keep implementation maturity honest, effects explicit, peer calls versioned and security boundaries bounded. Record why a transfer is not applicable instead of creating decorative abstractions.

Each cross-boundary change records donor, receiver, direction, owner, adaptation, maturity before/after, source and test anchors, security/effect boundary and parity evidence. The Reaper 500,000-character production-source gate applies only to qualified Reaper `.rpr` code; it is not a padding target here.
