# ADR-0002: C ABI and read-only capability boundary

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** public C ABI, FFI consumers and hardware-facing modules

## Context

Reaper and OPlague can consume selected Pytyliki native functionality. Hardware-facing descriptors and reference backends can otherwise be misread as permission for direct physical access.

## Decision

- Preserve ABI version, structure size/alignment, caller-owned buffers, ownership, error semantics and deterministic ordering.
- Native loading is explicit and requires a caller-selected trusted library.
- Read-only discovery and caller-authorized capabilities remain distinct.
- MMIO, DMA, IRQ, firmware and physical device actions require explicit target-qualified backends, capability checks and bounded contracts. No default physical backend is implied.

## Consequences

A new ABI is versioned and checked by both provider and consumers. Tests must validate malformed versions, sizes, alignment, ownership, boundary conditions and failure states.

## Verification

Run native CTest, ABI layout tests, sanitizer CI and affected consumer contract tests. A reference descriptor is never reported as physical hardware capability.
