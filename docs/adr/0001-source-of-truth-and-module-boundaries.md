# ADR-0001: Source of truth and module boundaries

- **Status:** Accepted
- **Date:** 2026-12-02
- **Scope:** DAK repository

## Context

DAK contains a bootable x86-64 kernel stage, Reaper policy contracts, native/host tools, a desktop application and federation metadata. A directory move or shared helper can accidentally cross privileged and hosted boundaries.

## Decision

- Reaper owns system policy, service contracts, configuration and user-space orchestration.
- Pytyliki owns native boot, kernel, memory, processor, device and other hardware-facing mechanisms.
- Boot protocol, Boot Info, ELF/linker layout, driver ABI, syscall and on-disk formats are versioned contracts.
- Build commands remain owned by CMake, package.json and existing scripts; this ADR and the development guide link to those sources rather than inventing parallel command definitions.
- Every module has one owner and a directed dependency edge. Upper layers consume lower-layer contracts; kernel code never imports host/UI code.

## Consequences

Refactoring is incremental. Existing compatibility/bootstrap sources remain until a replacement passes parity. A catalog or documentation entry is not implementation evidence.

## Verification

The relevant CMake, QEMU, Reaper contract and repository-federation checks must pass on the same reviewed commit. See [engineering governance](../ENGINEERING_GOVERNANCE_V1.md).
