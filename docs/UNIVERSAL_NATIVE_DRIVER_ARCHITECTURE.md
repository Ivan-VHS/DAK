# DAK Universal Native Hardware and Driver Architecture

## Purpose

Provide a single versioned device/driver contract across PCI/PCIe, USB,
platform-described devices and multiple CPU architectures. A common ABI does
not imply that every controller has a working native driver: each device
family still needs its own register protocol, DMA, interrupts, recovery and
hardware qualification.

## Layer model

1. **Firmware inventory** — ACPI (RSDP/XSDT/RSDT, MCFG and MADT), SMBIOS 2.x/3.x
   and Flattened Device Tree.
2. **Bus discovery** — PCI/PCIe configuration space, USB configuration and
   interface descriptors, plus platform-node inventory.
3. **Device catalogue** — PCI class IDs and USB interface classes identify
   candidates for NVMe, AHCI/SATA, xHCI, network, display, HDA, USB Audio,
   HID, hub and mass-storage frameworks.
4. **Driver core** — bounded registry, ABI versioning, match specificity,
   capability requirements, ambiguity rejection and probe/remove.
5. **Resource ownership** — MMIO leases, DMA buffers, IOMMU mapping hooks,
   IRQ routes, mask/unmask, EOI and owner-based teardown.
6. **Architecture adapters** — x86-64, ARM64 and Elbrus E2K platform backends.
7. **Driver package lifecycle** — signature/digest verification, compatibility
   selection, staging, activation, self-test, commit and rollback.
8. **Class stacks** — storage, network, graphics, audio, HID/input and USB
   host-controller protocols.
9. **System services** — inventory, compatibility status, diagnostics,
   hotplug lifecycle and Mora Shell presentation.

## Implemented in the current branch

### Firmware and discovery

- Limine Stage 1 requests RSDP, SMBIOS and Device Tree pointers where the
  bootloader supplies them.
- ACPI RSDP → XSDT/RSDT → MCFG parser validates checksums, lengths, reserved
  fields, overflow, alignment and overlapping bus allocations.
- ACPI MADT parser inventories Local APIC, x2APIC, IOAPIC and interrupt-source
  override records. It does not configure interrupt controllers.
- SMBIOS 2.x/3.x entry-point/table parser reports firmware system identity and
  processor/memory-device structure counts.
- FDT parser reports enabled compatible nodes and a first `reg` tuple using
  the parent address/size-cell widths. `ranges` translation and platform
  resource activation remain future work.
- PCI scans BDFs and handles multifunction devices, class identity, bridge
  bus ranges, subsystem IDs, interrupt metadata and assigned BAR base/type.
- PCIe capability lists are parsed; 4 KiB extended config access uses ECAM
  for segment 0 and CF8/CFC for compatibility fallback.

### Resource and class contracts

- Generic MMIO leases reject overlapping physical ranges and disallow
  conflicting cache attributes. Backend unmap failures retain the lease.
- DMA allocations are aligned, zeroed, checked against a device address mask
  and released only after successful IOMMU unmap when IOMMU is active.
  Identity DMA requires explicit platform authorization.
- IRQ registration is owner-scoped and includes route, mask, explicit enable,
  handler dispatch, EOI and teardown callbacks.
- PCI class catalogue recognizes NVMe, AHCI/SATA, xHCI/EHCI, network, display,
  HDA/audio and bridges.
- USB descriptor parser discovers interface classes for Audio, HID, network,
  mass storage and hubs.
- xHCI capability validation checks MMIO bounds and controller-reported
  capability values before any operational-register access.
- HID report parser validates bounded collections and counts input/output/
  feature bits and report IDs.

These resource and class components are policy/contract layers with injected
platform callbacks. They are not substitutes for physical controller drivers.

### Driver package and architectures

- Package policy verifies a signed manifest and payload digest through a
  configured trust provider, matches architecture/kernel ABI/device identity,
  then stages, activates, self-tests and commits.
- Failures after verification call rollback; failed rollback is recorded as a
  degraded transaction. The kernel does not download packages or execute
  untrusted bytes in the policy core.
- x86-64 profile records current native PCI/PCIe discovery, owned page tables
  and CPU exception-table work.
- ARM64 and Elbrus E2K have explicit architecture identifiers and shared
  contract surfaces, but their native MMIO/PCIe/GIC-or-platform-IRQ/IOMMU
  implementations are not yet present.

## What is not yet a working hardware driver

The branch still requires real controller implementations for:
- xHCI reset, command/event/transfer rings, doorbells, USB 3.x root-hub
  enumeration and hotplug.
- NVMe admin/I/O queues, namespaces, interrupts, block-device integration;
  AHCI command lists/FIS/port state and SATA block I/O.
- Intel/AMD network adapters, TX/RX rings, link state, MSI/MSI-X and a network
  stack; Intel/AMD GPU command submission, memory management and display
  acceleration.
- HDA controller streams/codecs, USB Audio streaming/clock domains, HID
  transport and input-event delivery.
- APIC/IOAPIC and ARM GIC routing backends, IOMMU/VT-d/AMD-Vi drivers, and
  general endpoint BAR sizing/mapping.
- ARM64 and Elbrus E2K architecture-specific boot, interrupt, DMA and MMIO
  implementations.

No bus mastering, endpoint register programming or DMA starts during the
current discovery phase. A PCI ID or USB class match is a device candidate,
not proof of a functional driver.

## Required qualification gates

1. Host CTest passes for driver binding, PCI/PCIe, ACPI MCFG/MADT, SMBIOS/FDT,
   MMIO/DMA/IRQ ownership, USB/xHCI/HID, package rollback and architecture
   profiles.
2. Freestanding x86-64 ISO compiles with warnings as errors.
3. QEMU BIOS and UEFI inventory confirms PCI devices and firmware tables.
4. QEMU device-family fixtures exercise xHCI, NVMe, AHCI, e1000/virtio-net,
   HDA and USB HID paths as implementations arrive.
5. Physical-device matrix validates exact PCI IDs, resource assignment,
   suspend/resume, hotplug, failure recovery and rollback.
