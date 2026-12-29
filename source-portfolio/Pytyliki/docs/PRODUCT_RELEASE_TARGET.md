# Pytyliki — Product and First-Release Target

## Product objective

Pytyliki is a native engineering workstation for processor and system inspection, reproducible benchmarking, source diagnostics and bounded numerical workloads. It must become an installable desktop product that connects its UI to the real C11 core and exposes measurement provenance—not a mock hardware dashboard.

## First-release user journey

1. Install and launch the workstation.
2. Identify the host CPU, topology, memory and OS-visible ISA state.
3. Run a bounded CPU, memory or matrix workload with visible limits and integrity status.
4. Inspect, compare and export a versioned evidence report.
5. Review diagnostics and application logs without risking system configuration.

## Delivery scope

- Stable desktop entry point, core/UI integration and persistent safe preferences.
- Device capability and benchmark availability must distinguish detected, OS-usable, tested and unsupported.
- Hardware access uses a real, permission-aware backend where implemented; test/fake backends are confined to tests and clearly labelled.
- Native package, version/commit provenance, clean install/launch and bounded workload smoke tests.
- Crash/error reporting locally, diagnostics export, cancellation and rollback-safe settings.

## Release gate

Verify clean install, host discovery, one workload per supported suite, deterministic report schema, cancellation, invalid-input rejection and no privileged writes. No physical MMIO/DMA or firmware capability may be claimed until implemented and target-tested.

## Definition of first release

An engineer can install Pytyliki and obtain an attributable, repeatable machine/workload report through the desktop interface.