# Reciprocal repository-language evolution — OPlague

**Local profile:** `.vhs/reciprocal-evolution.v1.json`  
**Canonical rule:** [Reaper Reciprocal Repository-Language Evolution v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md)

## Repository ownership

Read-only platform, package, driver and native-library inspection workbench; OPLAG is a static declarative manifest language.

## Two-way enrichment

**Repository → language**

- Inspection invariants become native OPLAG declarations, validation rules, bounded diagnostics and deterministic manifest fields.
- Evidence schemas become typed OPLAG constraints only after frontend and conformance work exists.

**Language → repository**

- OPLAG parsing, declaration validation and deterministic manifest generation become inspection-workbench workflows.
- Reaper owns cross-project admission and orchestration; Pytyliki owns bounded native parsers and OS-facing read-only mechanisms.

## Preservation boundaries

- No driver installation, DLL loading, device mutation, MMIO, network access or hardware writes through OPlague or OPLAG.
- A parser, manifest or syntax checker is not execution support. Preserve the static-inspection boundary.

## Task rule

For every non-trivial task, inspect both directions before coding. Adapt useful invariants to the receiving language and architecture; never copy blindly or duplicate ownership. When a missing language feature blocks safe native implementation, evolve the owning language in the same task where feasible, add native positive/negative/boundary tests, then use the feature. Keep implementation maturity honest, effects explicit, peer calls versioned and security boundaries bounded. Record why a transfer is not applicable instead of creating decorative abstractions.

Each cross-boundary change records donor, receiver, direction, owner, adaptation, maturity before/after, source and test anchors, security/effect boundary and parity evidence. The Reaper 500,000-character production-source gate applies only to qualified Reaper `.rpr` code; it is not a padding target here.
