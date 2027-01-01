# Pytyliki — Unified Modular Monolith Target

**Status:** architecture migration proposal, v1  
**Baseline:** current `ARCHITECTURE.md` and the existing C11 measurement core  
**Product boundary:** host characterization and reproducible performance evidence.

## Target shape

Build one product composition around one authoritative C11 measurement core:

```text
CLI / Workbench
      |
Application facade + command model
      |
Pytyliki Core
  Atlas | Probe | Gauge | Runbook | Receipt | Compare
      |
Typed ports: clock | CPU facts | affinity | memory | filesystem
      |
OS-specific adapters
```

The CLI and Workbench are presentation adapters over the same application services. They must not implement separate probing, measurement, statistics, or receipt logic.

## Module ownership

- **Atlas:** stable host facts and capability snapshots.
- **Probe:** source-attributed observations; no benchmark policy.
- **Gauge:** bounded measurement primitives and typed units.
- **Runbook:** workload definition, warm-up, repetitions, affinity and stop policy.
- **Receipt:** immutable inputs, environment, validity and raw observations.
- **Compare:** compatibility checks and derived statistics.
- **Adapters:** operating-system discovery and platform-specific mechanisms.
- **Frontends:** CLI and Workbench only; no domain ownership.

## Monolithization rules

1. Keep one authoritative measurement implementation and one public application facade.
2. Make module dependencies one-way: frontends → application → domain/core → ports; adapters implement ports.
3. Keep raw observations immutable; derive reports without rewriting evidence.
4. Centralize typed units, validation, cancellation, resource bounds and error codes.
5. Remove duplicate semantics only after callers are migrated and regression tests pass.
6. Keep the product offline/headless-capable; UI is optional.
7. Do not import audio/DSP, compiler semantics, OS kernel code or privileged device control. Those remain owned elsewhere.

## Repository consolidation sequence

1. Inventory every benchmark, probe and receipt entry point; map each to its canonical owner above.
2. Select one C11 core target as the only implementation linked by CLI and Workbench.
3. Move duplicated wrappers behind ports without changing observable output.
4. Route all commands through a single application facade and shared validation.
5. Consolidate schemas and receipt versioning under one contract registry.
6. Remove obsolete implementations after parity tests prove equivalence.

## Acceptance gates

- One core library and one source of measurement semantics.
- Identical workload inputs reach the same engine from CLI and Workbench.
- Every run is bounded, cancellable and emits a verifiable receipt.
- Incompatible comparisons fail with stable reason codes.
- Tests cover units, clock behavior, affinity, missing facts, invalid plans and deterministic fixtures.
- No audio/DSP modules are introduced in Pytyliki.

## Safety of migration

This document does not authorize a blind directory flattening or deletion of existing files. Each physical move must be a separate reviewable change with updated build manifests, include paths, tests and rollback evidence.
