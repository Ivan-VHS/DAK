# NEXT-10: DAK Native Hardware and Driver Stack

## Outcome

Move from real PCI/PCIe discovery to a safe native device stack with firmware
inventory, owned hardware resources, bus/device-class protocols, architecture
ports and transactional driver installation. This document distinguishes
implemented infrastructure from unimplemented controller drivers.

## Rolling horizon

| Stage | Deliverable | Evidence gate | Current status |
|---|---|---|---|
| 1 | PCI/PCIe BDF scan, bridge topology, BAR metadata, standard/extended capabilities | Host tests + BIOS/UEFI q35 inventory | Implemented; CI/QEMU pending |
| 2 | ACPI RSDP/XSDT/RSDT, MCFG/ECAM and MADT; SMBIOS 2.x/3.x; FDT inventory | Corrupt/bounds/checksum/overlap tests; firmware logs | Parser/inventory code implemented; CI pending |
| 3 | MMIO leases, DMA ownership/IOMMU callbacks, IRQ route/mask/unmask/EOI lifecycle | Host backend tests, teardown-failure tests | Generic ownership APIs implemented; platform controllers pending |
| 4 | USB class discovery, xHCI capability validation, Audio/HID class and HID report inventory | Descriptor fuzz/bounds tests and q35 xHCI fixture | Descriptor/capability parsing implemented; xHCI runtime pending |
| 5 | PCI device catalogue for NVMe, AHCI/SATA, network, display, HDA | Class-ID fixtures and per-device compatibility tests | Candidate classification implemented; data-path drivers pending |
| 6 | Operational xHCI, NVMe and AHCI/SATA drivers | QEMU enumeration, transfer/queue, error and reset tests | Not implemented |
| 7 | Intel/AMD NIC/GPU and HDA/USB Audio/HID endpoint drivers | Per-device register, DMA, IRQ, throughput and recovery tests | Not implemented; generic class recognition exists |
| 8 | x86 APIC/IOAPIC, IOMMU and architecture resource backends | GSI override, MSI/MSI-X, IOMMU isolation and DMA teardown | ACPI routing inventory and callback contracts implemented; backends pending |
| 9 | ARM64 and Elbrus E2K boot, PCIe/MMIO, interrupt and DMA adapters | Architecture-specific QEMU or boards plus conformance suite | Architecture IDs/contracts only; native backends pending |
| 10 | Signed driver package catalogue, compatibility, installation, self-test, rollback and persistent recovery | Signature verification, crash/reboot rollback, provenance and hardware tests | Transaction policy/callback pipeline implemented; trust/store/ELF runtime backends pending |

## Current implementation map

- **PCI/PCIe:** read-only BDF scan, PCIe capability inventory, ACPI MCFG/ECAM
  segment-0 access and legacy config fallback.
- **ACPI/SMBIOS/FDT:** RSDP-rooted MCFG and MADT; SMBIOS entry-point/table
  parsing; FDT compatible/reg inventory. AML interpretation and FDT
  `ranges` translation remain absent.
- **MMIO/DMA/IRQ:** generic owner-scoped leases and callback lifecycle. DMA is
  refused without IOMMU mapping or explicitly authorized identity DMA.
  Native APIC/IOAPIC/GIC and IOMMU backends still need implementation.
- **USB/xHCI:** USB class/interface parsing, xHCI capability snapshot checks,
  Audio/HID class identification and HID report descriptors. No operational
  host-controller rings, root-hub, transfer or hotplug engine yet.
- **Storage/network/graphics/audio:** PCI candidate classification for NVMe,
  AHCI/SATA, network, display and HDA. Vendor register protocols and class
  data paths are future stages.
- **Architectures:** x86-64 is the only native platform profile in this branch.
  ARM64 and E2K are explicitly marked contract-only.
- **Automatic driver installation:** package compatibility compares target
  architecture, kernel ABI and device IDs; signature/digest verification,
  stage, activate, self-test, commit and rollback are called through injected
  providers. Package download, key storage, executable ELF module loading and
  persistent recovery are not present yet.

## Safety boundary

Discovery does not probe BAR sizes with all-ones writes, alter PCI Command
registers, enable bus mastering, write endpoint operational registers or start
DMA. Unknown/unsupported devices remain visible but unbound. A class match is
not a loaded or operational driver. No CI or physical hardware qualification
is claimed until checks complete and per-device gates pass.
