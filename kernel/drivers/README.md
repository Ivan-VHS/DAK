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

## PCI discovery added to Stage 1

`pci.c` performs a bounded, read-only scan of buses 0–255, devices 0–31 and
functions selected by the multifunction bit. It reads the first 256 bytes of
configuration space through an injected backend, decodes vendor/device IDs,
class codes, subsystem IDs, interrupt metadata, bridge bus numbers and
assigned BAR base/type metadata.

`pci_x86_64.c` supplies the ring-0 x86-64 Configuration Mechanism #1 backend
using CF8/CFC I/O ports. No PCI configuration writes are issued. BAR sizes
are deliberately not inferred: sizing requires writing all ones and is
therefore deferred until a resource manager and explicit ownership policy exist.

Stage 1 registers a built-in PCI-to-PCI bridge topology driver, scans devices,
and binds matching bridge functions through the common driver registry.
Other discovered devices remain visible as unbound until a real device-family
driver is registered. This is static built-in driver binding, not dynamic
module loading.

## PCI discovery limitations

- The current backend exposes conventional 256-byte configuration space.
- ACPI RSDP/XSDT/MCFG parsing and 4 KiB PCIe ECAM access are not yet implemented.
- Enumeration relies on the platform's legacy configuration mechanism being
  available. Firmware that exposes PCIe only through ECAM needs the next backend.
- No BAR sizing, MMIO mapping, bus-master enablement, IRQ routing, DMA or
  endpoint register programming is performed.
- QEMU BIOS/UEFI checks validate the tested q35 machine only; physical hardware
  qualification remains outstanding.
