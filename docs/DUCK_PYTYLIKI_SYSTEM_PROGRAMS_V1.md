# Duck — Pytyliki system-program integration v1

**Integration status:** catalogue registered; execution disabled.  
**Canonical implementation owner:** `Ivan-VHS/Pytyliki`  
**OS integration owner:** `Ivan-VHS/DAK`

## Delivered boundary

DAK now has a versioned package index containing 563 unique Pytyliki system-program IDs and a contract pointing to the canonical Pytyliki catalogue. The local index is a generated ID projection; names, purposes, capability requirements and source maturity remain canonical in the Pytyliki repository.

The index is intended for future package-manager discovery at:

`/usr/share/duck/catalogues/pytyliki-system-programs.v1.json`

This revision registers catalogue metadata only. It does not install executables, add runnable commands, launch background services or connect the 563 entries to the kernel.

## Current toolchain reality

Pytyliki Core v1 is currently a bounded source parser and type/effect checker. The shared 16-function foundation example is checked by the source frontend, but the frontend does not emit objects or execute functions. The x86_64/DABI64 integration profile is not yet qualified for this source language.

A manifest, catalogue record or successful syntax check is not a native program. DAK therefore keeps `source_execution_enabled=false`, `executables_installed=false` and a default-deny execution policy.

## Security and lifecycle rules

- Imported source is never executed during catalogue ingestion.
- Catalogue metadata never grants a capability.
- The DAK capability broker remains the authority for every host effect.
- Device discovery is read-only by default. MMIO writes, DMA mapping, firmware writes and kernel-module loading are disabled.
- Filesystem repair, package installation, service restart and shutdown operations must first produce a bounded plan and then require a separately authorized action.
- Each future executable needs a digest, trusted provenance, ABI declaration, resource budget, sandbox profile, health contract and rollback behavior.

## Release gates

1. A qualified Pytyliki runtime ABI, object emitter, linker path and DABI64 parity suite.
2. Explicit typed DAK host adapters for the required capability families.
3. Independent enforcement by the DAK capability broker and service supervisor.
4. Per-program tests for valid input, malformed input, overflow, resource limits, cancellation, timeout and failure recovery.
5. A pinned canonical Pytyliki commit and reproducible build artifacts.
6. QEMU and target-profile boot evidence before any claim of integrated OS execution.

The CI workflow checks the 563-entry projection, uniqueness, schema identity and deny-by-default invariants. It does not treat those catalogue checks as runtime qualification.
