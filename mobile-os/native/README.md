# DAK Mobile OS native policy core

This C11 library contains platform-independent policy decisions for the 13 DAK Mobile OS features. It has no Android dependency and performs no filesystem, radio, sensor, network, UI or privileged operation.

Platform services must:
1. collect observations through granted platform APIs;
2. validate provenance, units, timestamp and permissions;
3. normalize input into the versioned C structs;
4. call the policy core;
5. enforce the result through a separate capability-checked adapter;
6. record decision evidence without collecting sensitive payloads.

See the root [DAK Mobile OS README](../README.md) for build commands. The CMake target uses strict warnings as errors and host regression tests.

## ANTHEM low-level C11 contract slice

The same build now exposes `dak_anthem_core`, a bounded, host-portable implementation derived from the supplied DAK ANTHEM C11/C17 architecture specification:

- `anthem_boot_info_validate`: version, CPU/count limits, aligned non-overlapping physical regions, initrd/framebuffer containment, and overflow-safe device ranges;
- `anthem_cspace_*`: fixed 64-slot capability spaces, generation-bearing handles, rights checks, attenuating derivation and revocation;
- `anthem_damage_*`: clipped/merged damage rectangles with a 32-region ceiling and deterministic full-redraw fallback;
- `anthem_evaluate_power_readonly`: validated PMIC snapshots and bounded thermal/power policy without hardware writes;
- `anthem_pipeline_run`: bounded UTF-8/Russian or canonical `::` stages, at most 2 KiB and 32 operations, checked integer arithmetic and error offsets.

Run both suites with the same CMake commands. The test targets are `dak-anthem-core-contracts` and `dak-anthem-runtime-contracts`; sanitizer mode covers all three native libraries when using GCC/Clang.

**Integration status:** these are verified host-side contracts, not a bootable kernel. Architecture-specific EL1/EL2 entry, page tables/MMU, GIC, context switching, physical-memory discovery, IRQ wiring, capability enforcement at syscall boundaries, real PMIC/MMIO, display and vendor drivers remain behind hardware/board integration gates. The SPSC IPC ring is a transport primitive, not a complete kernel endpoint/security implementation. No unsupported device capability is reported as implemented.
