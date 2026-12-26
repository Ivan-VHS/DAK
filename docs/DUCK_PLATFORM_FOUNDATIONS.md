# Duck Platform Foundations — Reaper contracts

## Purpose

The Reaper layer groups the requested Duck operating-system surface into 24 versioned domains. It gives system services and diagnostics a consistent vocabulary for boot, kernel, memory, process, storage, devices, graphics, Mora, networking, security, compatibility, gaming, rendering, audio, input, system services and applications, configuration and registry, power, observability, packages, virtualization, toolchain, accessibility and real-time execution.

This is a registry and bounded-snapshot policy layer. It is not a second kernel, a host driver, a GPU backend, a compositor, an audio server or a game engine.

## Source files

- `kernel/reaper-heritage/duck_platform_registry.rpr` — 22-domain registry, unique capability mapping and bounded request admission.
- `kernel/reaper-heritage/duck_platform_snapshots.rpr` — typed validators for provider snapshots, plus capability-gated snapshot checking, including service lifecycle and versioned configuration records.
- `tests/reaper/duck_platform_foundations.rpr` — positive, negative, boundary and authorization assertions.
- `examples/reaper-heritage/duck_platform_audit.rpr` — read-only fixture audit of the currently evidenced boot, memory and firewall-policy providers.

## Current evidence and limits

Only three domains carry `native-provider-evidence` in this registry:

| Domain | Existing evidence | What this does not prove |
|---|---|---|
| Boot | CPIO/initramfs validator in the native kernel build | A complete UEFI/BIOS boot path or live DABI64 utility |
| Memory | C11 physical frame allocator and accounting tests | A complete virtual-memory manager, swap, OOM policy or live memory syscall |
| Network | C11 firewall rule validation and tests | A complete NIC driver, TCP/IP stack or live packet datapath |

The remaining 21 domains are `contract-only`. Their entries describe ownership and feature boundaries; they are not marked implemented or callable.

## Trust boundary

- Reaper validates copied, bounded records only. It never dereferences kernel pointers.
- Admission requires the capability named by the domain registry, a positive 32-bit request ID and sequence, and an argument budget no greater than 65,536 bytes.
- The kernel-owned DABI64 dispatcher must derive caller identity and authority from kernel state and repeat the capability check before any effect.
- Device writes, DMA setup, firmware changes, driver loading, filesystem repair, package mutation, service restarts and power actions remain disabled until separately implemented and authorized.
- Host previews and fixture-based Reaper tests are not evidence of a booted Duck session.

## Validation

The repository's `.github/workflows/reaper-os-heritage.yml` validates all Reaper heritage sources and runs this contract suite with both Reaper execution engines. The expected marker is `DUCK_PLATFORM_FOUNDATIONS:PASS`; it is a contract-test result, not hardware qualification.
