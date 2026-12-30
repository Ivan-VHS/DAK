# ADR-0001: Native ownership and layered component boundaries

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** Pytyliki C11 workstation

## Context

The C11 source tree contains native probes, bounded compute, metrics, graph evaluation, DSP, ABI and presentation entry points. Flat translation-unit ownership can allow GUI or CLI dependencies to leak into native core code.

## Decision

- Core safety, bounded arithmetic and data structures are independent of presentation.
- Platform acquisition is isolated behind narrow read-only providers.
- Analysis and graph derivation consume caller-supplied validated observations.
- CLI and Win32 GUI are outer clients of public core interfaces.
- Reaper owns high-level language policy; Pytyliki owns native target mechanisms.

## Consequences

Components are split only when the include/call/build graph demonstrates a stable boundary. The C11 ABI remains versioned and public headers remain narrow. No mass source move is implied by this ADR.

## Verification

CMake target dependencies must remain acyclic. Core and pure-analysis tests must run without live hardware. Platform tests must identify their actual target.
