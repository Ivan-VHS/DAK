# Reciprocal repository-language evolution — DAK

**Local profile:** `.vhs/reciprocal-evolution.v1.json`  
**Canonical rule:** [Reaper Reciprocal Repository-Language Evolution v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md)

## Repository ownership

Duck operating-system repository. Reaper owns application policy and system orchestration; Pytyliki owns bounded kernel, processor, memory, driver and hardware mechanisms.

## Two-way enrichment

**Repository → language**

- OS services, session state, package policy, capability broker and application contracts enrich Reaper modules, types and diagnostics.
- Kernel, scheduler, memory, driver and target invariants enrich Pytyliki native types, ABI rules and resource contracts.

**Language → repository**

- Reaper application and service modules become native OS workflows, shell behavior, policy and system tooling.
- Pytyliki primitives become verified low-level system services only through explicit ABI and capability boundaries.

## Preservation boundaries

- Never merge application policy into kernel/native modules or move hardware authority into Reaper.
- Keep device/driver operations capability-gated, read-only by default, and separately verified.
- No language completion, bootability or hardware-support claim without target build and runtime evidence.

## Task rule

For every non-trivial task, inspect both directions before coding. Adapt useful invariants to the receiving language and architecture; never copy blindly or duplicate ownership. When a missing language feature blocks safe native implementation, evolve the owning language in the same task where feasible, add native positive/negative/boundary tests, then use the feature. Keep implementation maturity honest, effects explicit, peer calls versioned and security boundaries bounded. Record why a transfer is not applicable instead of creating decorative abstractions.

Each cross-boundary change records donor, receiver, direction, owner, adaptation, maturity before/after, source and test anchors, security/effect boundary and parity evidence. The Reaper 500,000-character production-source gate applies only to qualified Reaper `.rpr` code; it is not a padding target here.
