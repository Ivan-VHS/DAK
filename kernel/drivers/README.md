# DAK Universal Native Driver Core

This directory owns the kernel-side driver registry and bus-neutral binding
contract. It is intentionally separate from host diagnostics and from the
Reaper policy/runtime layer.

## Current implementation boundary

- Bounded, allocation-free driver registry (64 descriptors).
- Versioned driver ABI and bounded device/resource descriptors.
- Match tables for PCI, USB, platform, VirtIO, I2C and SPI identities.
- Specificity-based matching; equal best matches fail closed as ambiguous.
- Capability gating before probe, checked resource ranges, probe/remove lifecycle.
- Host-testable C11 core.

## Not yet implemented

This core does not enumerate PCI configuration space, parse ACPI/SMBIOS/DT,
map MMIO, configure DMA, route interrupts, or drive a physical GPU/NIC/storage
controller. Those require platform-specific privileged backends and boot-time
hardware evidence. A descriptor match is not proof that a physical device is
operational. Unknown devices remain unbound.

The bootstrap registry is single-writer until DAK's kernel lock/RCU layer is
available. Do not load third-party or unsigned kernel modules through this
interface.
