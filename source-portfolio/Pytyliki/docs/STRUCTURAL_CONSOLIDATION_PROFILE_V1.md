# Structural consolidation profile — Pytyliki

**Status:** planned adoption profile; no repository-wide code migration is claimed by this document.  
**Canonical method:** SCJA-1 in DAK, docs/STRUCTURAL_CONSOLIDATION_STANDARD_V1.md. Merge the canonical DAK standard before adopting this cross-repository reference.

## Ownership map

| Area | Canonical owner | Consolidation rule |
|---|---|---|
| Processor inventory, usable ISA and OS vector-state checks | Pytyliki processor layer | Keep raw CPUID/XSTATE facts distinct from normalized feature claims; version the normalization profile. |
| Bounded CPU and memory workloads | Pytyliki benchmark layer | Share measurement primitives only when units, workload and timing semantics match. |
| Memory arena, pool and slices | Pytyliki memory layer | One checked implementation per allocation primitive; preserve overflow, alignment and ownership invariants. |
| Geometry and weighted metrics | Pytyliki metric layer | One canonical metric definition with explicit dimensions, weights, units and numeric error budget. |
| Native interoperability | C ABI v1 boundary | Consumers use the versioned caller-owned-buffer contract rather than duplicating native internals. |
| Audio analysis | Offline DSP analysis boundary | Keep PCM format, channel layout, sample rate, precision and read-only analysis semantics explicit. |

## Required actions

1. Inventory repeated CPU-feature decoding, memory-range validation, vector/distance/quadratic-form calculations and diagnostic serialization before considering consolidation.
2. Keep hardware evidence, normalized metric records and user-facing interpretation as separate layers. A normalized value must retain its source profile and version.
3. Connect Reaper through explicit versioned contracts. Reaper owns application/domain policy; Pytyliki owns native mechanisms and bounded low-level calculations.
4. Consolidate identical calculations only after comparing edge cases, overflow behavior, floating-point precision and reference vectors.
5. Keep the default hardware path read-only. Never fold MMIO writes, firmware flashing, protection changes or device mutation into inventory or benchmark aggregation.
6. Do not compress code or flatten independent subsystems merely to reduce file count.

## Acceptance evidence

- Before/after inventory identifies the exact duplicate or boundary defect being addressed.
- C ABI v1 compatibility, caller-owned buffers, numeric behavior and serialized records remain stable or receive a versioned migration.
- Tests cover empty, maximum, overflow, malformed, unsupported-feature and deterministic cases where applicable.
- CTest and relevant CI run on the exact pull-request head. No test result is inferred from a workflow definition.
- Any measured improvement names the CPU, OS, build mode, workload, units and comparison method.

not_assessed remains the correct status until a source-level inventory and verification are performed.
