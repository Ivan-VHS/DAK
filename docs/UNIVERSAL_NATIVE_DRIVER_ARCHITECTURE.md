# DAK Universal Native Driver Architecture (UNDAK)

## Goal

Provide one stable, capability-gated kernel driver contract across hardware
buses. "Universal" means a shared discovery/binding/resource model plus
separate bus and device-family implementations; it does not mean one binary
can control every vendor device without a matching protocol implementation.

## Layers

1. **Enumeration backends** — PCI/PCIe configuration space, USB descriptors,
   ACPI namespace, SMBIOS inventory and Device Tree. Each backend creates a
   validated `dak_device` descriptor.
2. **Bus adapters** — PCI, USB, platform, VirtIO, I2C and SPI identity domains.
3. **Driver core** — bounded registry, versioned ABI, match-table selection,
   capability checks, ambiguity rejection and probe/remove lifecycle.
4. **Resource services** — MMIO mapping, port I/O, IRQ allocation/routing, DMA
   mapping and power transitions. These are privileged architecture services;
   the generic registry never performs hardware I/O itself.
5. **Device-class frameworks** — storage, network, graphics, audio, input,
   power and sensors.
6. **User-facing services** — device inventory, health and hotplug events for
   system services and Mora Shell.

## Implemented in this branch

- Freestanding-safe C11 driver descriptor and registry in
  `kernel/drivers/device.h` and `kernel/drivers/device.c`.
- Wildcard identity matching with specificity ranking and ambiguity rejection.
- Capability gating before a driver's probe callback.
- Bounded resource validation with overflow rejection and explicit unbind.
- Read-only PCI BDF scan in `kernel/drivers/pci.c`: buses 0–255, devices 0–31,
  multifunction detection, vendor/device/class/subsystem identity, interrupt
  metadata, bridge topology and assigned BAR address/type metadata.
- PCIe standard capability-chain detection plus bounded 4 KiB Extended
  Capability enumeration when ECAM is available.
- ACPI RSDP/XSDT/RSDT/MCFG parser in `kernel/drivers/acpi_mcfg.c`, including
  checksums, bounds, overflow, reserved fields and overlapping-range checks.
- x86-64 ECAM-first configuration backend in `pci_x86_64.c`. It maps one bus
  (1 MiB) at a time with PCD/PWT/NX attributes, reuses an existing HHDM alias
  only after making it uncached and non-executable, and falls back to
  CF8/CFC mechanism #1 where possible.
- Stage 1 requests RSDP from Limine, parses MCFG, initializes the selected
  config backend after owned paging is active, enumerates PCI functions and
  logs device/PCIe metadata.
- A built-in PCI-to-PCI bridge topology driver is automatically selected and
  probed through the common registry.
- CMake/CTest targets cover driver registry, PCI enumeration, BAR decoding,
  PCIe capability parsing and ACPI MCFG parsing. The boot ISO source graph
  includes the freestanding ACPI/PCI implementations.

The bootstrap registry is single-writer. It must be protected by the kernel's
synchronization primitive before concurrent hotplug or module registration is
enabled.

## Automatic binding and support boundary

The current implementation performs automatic selection/probing of drivers
that are already registered in the kernel image. The PCI-to-PCI bridge
topology driver is the first concrete built-in driver. Other discovered
functions remain visible but unbound until a real device-family driver is
implemented and registered.

There is not yet a dynamic ELF kernel-module loader or operational endpoint
drivers for GPU, NIC, HDA, NVMe/AHCI, USB host controllers or HID. Discovery
and matching alone do not establish device support.

## Hardware safety boundary

- PCI configuration-space reads only: no configuration writes are issued.
- BAR values are recorded as address/type metadata only. BAR sizing (all-ones
  writes), endpoint MMIO activation and cache/resource ownership are deferred.
- Bus mastering is not enabled; DMA and IRQs are not configured.
- Unknown devices remain unbound. No guessed vendor register layouts or
  automatic third-party module loading are permitted.
- ECAM is enabled only for MCFG segment 0 in this x86-64 backend. Other
  segments use no ECAM mapping in this milestone.
- QEMU BIOS/UEFI q35 checks and physical hardware qualification are pending.

## NEXT-10 execution horizon

1. **Driver core contract** — implemented; C11 regression tests are wired.
2. **Kernel integration** — bootstrap registry, Stage 1 inventory and built-in
   bridge auto-probe are wired; concurrency synchronization remains pending.
3. **PCI configuration discovery** — BDF scan, CF8/CFC fallback, MCFG/ECAM,
   PCIe standard and extended capability inventory are implemented; CI/QEMU
   verification pending.
4. **Firmware device discovery** — broader ACPI namespace/SMBIOS and
   non-PCI platform-device enumeration.
5. **MMIO resource manager** — BAR sizing, ownership, page mapping and cache
   policy with bounded rollback; no endpoint BAR activation yet.
6. **Interrupt and DMA services** — APIC/IOAPIC routing and IOMMU-aware DMA
   mapping/teardown; never enable bus mastering before isolation.
7. **USB host-controller layer** — xHCI first, then scoped UHCI/OHCI/EHCI
   compatibility; descriptor-driven device class binding.
8. **Storage/network/input class stacks** — NVMe/AHCI, virtio-net/block,
   e1000-class reference NIC, HID keyboard/mouse.
9. **Graphics/audio/power adapters** — GOP/framebuffer fallback, HDA and ACPI
   power/thermal interfaces; vendor GPU acceleration remains separate.
10. **Qualification and packaging** — QEMU machine matrix, physical hardware
    inventory, signed driver manifests, rollback and per-device support
    evidence.

Each stage requires focused implementation, tests and capability evidence.
