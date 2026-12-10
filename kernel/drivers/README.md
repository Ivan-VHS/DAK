# DAK Universal Native Driver Core

This directory owns the kernel-side driver registry, PCI/PCIe discovery and
bus-neutral binding contract. It is separate from host diagnostics and from
the Reaper policy/runtime layer.

## Implemented

- Bounded, allocation-free C11 driver registry (64 descriptors), versioned ABI,
  wildcard identity matching and specificity ranking.
- Capability gates before probe, checked device-resource ranges, ambiguity
  rejection and explicit probe/remove lifecycle.
- Read-only PCI BDF enumeration across buses 0–255, devices 0–31 and
  multifunction functions. Inventory includes vendor/device IDs, class codes,
  subsystem IDs, interrupt metadata, bridge bus numbers and assigned BAR
  address/type metadata.
- PCIe standard capability parsing and, when the 4 KiB ECAM backend is active,
  bounded PCIe Extended Capability ID enumeration.
- ACPI RSDP → XSDT/RSDT → MCFG parsing with checksum, length, alignment,
  overflow, reserved-field and overlapping-bus-range validation.
- x86-64 ECAM-first configuration reads for MCFG segment 0. One 1 MiB bus
  window is mapped at a time. Existing HHDM aliases are reused only after
  being changed to uncached, non-executable mappings; otherwise a dedicated
  uncached kernel window is used.
- Legacy CF8/CFC Configuration Mechanism #1 is a read-only compatibility
  fallback for buses outside usable MCFG windows or when ECAM cannot be mapped.
- Stage 1 runs discovery after DAK takes ownership of paging, logs BDF and
  PCIe metadata, and binds registered native drivers through the common core.
- A built-in PCI-to-PCI bridge topology driver validates primary, secondary and
  subordinate bus values.
- Host regression targets cover generic driver binding, PCI enumeration/BAR
  decoding/PCIe capabilities and ACPI MCFG parsing.

## Driver-loading boundary

DAK currently auto-selects and probes **registered built-in drivers**. The
bridge topology driver is the first concrete built-in binding. Other endpoint
functions are enumerated and logged but remain unbound until a real
device-family driver is implemented and registered.

This is not yet an ELF kernel-module loader, nor does it provide operational
GPU, network, audio, storage or USB endpoint drivers. Do not label a device
"supported" merely because its PCI ID was discovered or matched.

## Hardware safety boundary

All configuration-space transactions in this discovery milestone are reads.
The scanner does not size BARs by writing all ones, modify the PCI Command
register, enable bus mastering, program device registers, map endpoint BARs,
route interrupts or initiate DMA. BAR address/type data is inventory metadata,
not an owned or activated resource.

The ECAM backend currently handles MCFG segment 0. Other PCI segments remain
unbound to this x86-64 backend. The QEMU BIOS/UEFI q35 smoke gate must pass
before emulator verification is claimed; physical machine qualification is
still outstanding.

The bootstrap driver registry is single-writer until DAK's kernel
synchronization layer is integrated. Do not load third-party or unsigned
kernel modules through this interface.
