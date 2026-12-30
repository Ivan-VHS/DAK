# Reciprocal repository-language evolution — VentuSample

**Local profile:** `.vhs/reciprocal-evolution.v1.json`  
**Canonical rule:** [Reaper Reciprocal Repository-Language Evolution v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md)

## Repository ownership

Offline audio/DSP domain repository. VENTU .vnt is specified but its general source compiler is not implemented; Sonic Language is descriptive metadata.

## Two-way enrichment

**Repository → language**

- Audio graph, sample/frame/time units, channel layouts, DSP semantics, deterministic render budgets and provenance enrich VENTU's types, graph model and future compiler.
- Ventu-owned DSP invariants and migrated algorithms remain owned here.

**Language → repository**

- Mature VENTU graph and render semantics become native project, pack, preset and offline-render workflows.
- Reaper orchestrates product policy; Pytyliki may supply only generic native primitives through a verified ABI.

## Preservation boundaries

- Preserve the existing C++20 renderer and C11 DSP until VENTU frontend/compiler and numerical, audio, performance and output-parity gates pass.
- Do not move audio algorithms to other repositories, add live-audio/DAW/VST claims or execute foreign adapters inside real-time callbacks without separate deadline evidence.
- Sonic Language stays descriptive; it is not an executable DSP command language.

## Task rule

For every non-trivial task, inspect both directions before coding. Adapt useful invariants to the receiving language and architecture; never copy blindly or duplicate ownership. When a missing language feature blocks safe native implementation, evolve the owning language in the same task where feasible, add native positive/negative/boundary tests, then use the feature. Keep implementation maturity honest, effects explicit, peer calls versioned and security boundaries bounded. Record why a transfer is not applicable instead of creating decorative abstractions.

Each cross-boundary change records donor, receiver, direction, owner, adaptation, maturity before/after, source and test anchors, security/effect boundary and parity evidence. The Reaper 500,000-character production-source gate applies only to qualified Reaper `.rpr` code; it is not a padding target here.
