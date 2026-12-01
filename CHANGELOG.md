# Changelog

All notable DAK integration-contract changes are documented here.

## [Unreleased]

### Added
- `dak.reaper-pytyliki-bridge/v1` adoption contract for Reaper Plan IR and Pytyliki/KREMNIY layout validation.
- Explicit fail-closed privilege boundary: DAK retains MMIO, port I/O, DMA, IRQ dispatch, memory mapping and driver lifecycle authority.
- Pinned cross-repository conformance workflow for Reaper Plan IR, Pytyliki frontend/layout tests, ELF64 probe output and x86-64 ABI evidence.
- Repository OS lifecycle/provenance requirements for specification, contract, source, build, test, package and release evidence.

### Compatibility and maturity
- The bridge is contract-integrated only; it does not yet execute Plan IR or invoke privileged DAK adapters.
- Upstream source-to-Plan-IR and `.ptl`-to-ELF integration remains a separate acceptance gate.
- No DAK release or `Spec-Compliant v1.0` label is claimed by this change.
