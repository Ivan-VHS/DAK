# DAK mathematical and invariant specifications

This directory is an index of mathematical contracts for DAK's computational and kernel mechanisms. It does not duplicate the operating-system architecture or turn policy contracts into executable kernel features.

## Canonical sources

- [Kernel science invariants](../docs/KERNEL_SCIENCE_INVARIANTS_V1.md) — page accounting, bounded graph checks and kernel-side invariants.
- [Boot Info v1](../docs/BOOT_INFO_V1.md) — validated firmware handoff data and address-range semantics.
- [Architecture](../docs/ARCHITECTURE.md) — ownership and current implementation maturity.

## Traceability rule

A non-trivial algorithm or numerical routine may carry a source comment of the form `@math-ref MATH-DAK-<DOMAIN>-<NNN>`. The referenced record must identify its assumptions, preconditions, result, units/precision where applicable, owning implementation and tests. Glue code, UI callbacks and simple accessors do not need a theorem reference.

Use exact integer arithmetic for discrete address and frame accounting. For a half-open range `[base, end)`, check overflow before forming `end = base + length`; a range is valid only when `length <= UINT64_MAX - base` and all consumer-specific alignment/bounds rules also hold. A formula does not prove the implementation satisfies it: native tests must cover zero, maximum, overflow and boundary cases.

## Evidence boundary

The current DAK tree includes executable Stage 1 boot and early frame-allocation evidence, alongside policy contracts for other subsystems. Do not mark a mathematical specification or roadmap entry as implemented kernel behavior without native build and boot/test evidence.
