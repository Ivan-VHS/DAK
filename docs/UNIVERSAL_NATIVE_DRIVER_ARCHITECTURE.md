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
   mapping and power transitions. These must be implemented by privileged
   architecture backends; the generic core does not access hardware directly.
5. **Device-class frameworks** — storage, network, graphics, audio, input,
   power and sensors.
6. **User-facing services** — device inventory, health and hotplug events for
   system services and Mora Shell.

## Implemented in this change

- Freestanding-safe C11 driver descriptor and registry in
  `kernel/drivers/device.h` and `kernel/drivers/device.c`.
- Wildcard identity matching with specificity ranking.
- Capability gating before a driver's probe callback.
- Bounded resource validation with overflow rejection.
- Duplicate registration, ambiguous match and failed probe handling.
- Explicit unbind/remove lifecycle.
- Host regression suite `tests/test_driver_core.c` wired into CMake/CTest.

The registry is bootstrap single-writer. It must be protected by the kernel's
synchronization primitive before concurrent hotplug or module registration is
enabled.

## Hardware support boundary

The driver core is a real native kernel component, but it is not yet a complete
hardware driver stack. It does not currently scan PCI/USB buses, parse ACPI or
DT tables, map device MMIO, program DMA engines, install IRQ handlers, or
drive specific GPU, NIC, HDA, NVMe or USB controllers. No physical hardware
compatibility claim should be made until the relevant backend and device-family
driver pass QEMU and real-machine tests.

Unknown devices remain enumerated but unbound. No unsafe generic register
writes, guessed vendor register layouts, or automatic third-party kernel
module loading are permitted.

## NEXT-10 execution horizon

1. **Driver core contract** — implemented here; C11 build and regression suite.
2. **Kernel integration** — bind registry lifetime to kernel init/shutdown and
   the existing device inventory; add lock/critical-section hooks.
3. **PCI configuration backend** — x86_64 ECAM first, legacy mechanism #1 only
   as a guarded fallback; validate MCFG ranges and bridge traversal.
4. **ACPI/SMBIOS discovery** — parse bounded firmware tables and convert
   platform devices into validated descriptors.
5. **MMIO/port resource service** — page mapping, cache policy and I/O privilege
   boundary with overflow and ownership checks.
6. **Interrupt and DMA services** — APIC/IOAPIC routing, IOMMU-aware DMA
   mapping and teardown; no direct bus mastering before validation.
7. **USB host-controller layer** — xHCI first, then UHCI/OHCI/EHCI as scoped
   compatibility work; descriptor-driven device class binding.
8. **Storage/network/input class stacks** — NVMe/AHCI, virtio-net/block,
   e1000-class reference NIC, HID keyboard/mouse.
9. **Graphics/audio/power adapters** — GOP/framebuffer fallback, HDA and ACPI
   power/thermal interfaces; vendor GPU acceleration remains a separate effort.
10. **Qualification and packaging** — QEMU machine matrix, hardware inventory,
    signed driver manifests, rollback and per-device support evidence.

Each stage requires its own focused implementation, tests and capability
evidence. The current change completes stage 1 only.

## PCI discovery milestone (current branch)

The x86-64 Stage 1 path now runs a read-only PCI scan after owned paging is
active. The native backend uses configuration mechanism #1 (CF8/CFC), scans
all 256 bus numbers and reads conventional configuration fields only. The
scanner records vendor/device, class/subclass/programming interface,
subsystem identity, interrupt metadata, bridge bus ranges and BAR address/type
metadata. It never probes BAR sizes or writes PCI command/status registers.

The built-in registry currently includes a PCI-to-PCI bridge topology driver.
Matching bridge functions validate their assigned secondary/subordinate bus
range and become bound. All other functions are logged as discovered but
unbound unless a future device-family driver is registered. This provides
real discovery and a real built-in binding example, not universal endpoint
driver support.

The q35 BIOS/UEFI smoke test now requires a non-empty PCI inventory in the
serial log. Passing CI is still required before claiming emulator verification.
ACPI MCFG/ECAM, MMIO mapping, IRQ/DMA ownership and vendor endpoint drivers
remain separate milestones.
