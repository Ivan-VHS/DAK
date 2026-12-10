# NEXT-10: DAK Native PCI/PCIe Discovery

## Outcome

Extend the bounded C11 driver registry with actual x86-64 PCI discovery during
Limine Stage 1. Current code uses read-only PCI Configuration Mechanism #1
(CF8/CFC), which scans BDFs and can see PCIe functions where firmware exposes
the compatibility configuration mechanism. It does not provide ECAM or full
4 KiB extended configuration space.

## Rolling horizon

| Stage | Outcome / dependency | Evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect Limine handoff, HHDM, owned paging and freestanding build graph | Existing source and build script inspected | HHDM does not guarantee ECAM mapping | High | Verified |
| 2 | Implement bounded read-only BDF scanner, identity and BAR metadata | Mock tests: absent functions, multifunction, bridges, 64-bit BAR and capacity | Failed config reads abort with partial count | High | Implemented; CI pending |
| 3 | Add native x86-64 CF8/CFC backend | Freestanding object compiled and linked into ISO | Mechanism #1 has a 256-byte config limit | High | Implemented; CI pending |
| 4 | Register PCI-to-PCI bridge topology driver and bind discovered matches | Host test validates bound bridge and invalid topology behavior | Other endpoints remain unbound | High | Implemented; CI pending |
| 5 | Invoke enumeration during Stage 1 after owned paging | Serial inventory line and device records | Legacy config ports may be unavailable on some platforms | Medium | Implemented; QEMU pending |
| 6 | Keep host CMake and freestanding ISO source graphs in sync | CMake/CTest and boot-image workflow pass | Build source list may drift | High | Implemented; CI pending |
| 7 | Require non-empty PCI inventory in BIOS and UEFI q35 smoke | QEMU serial logs include scan count and at least one BDF | Emulator firmware differences | Medium | Implemented; CI pending |
| 8 | Parse ACPI RSDP/XSDT/MCFG and introduce PCIe ECAM config backend | Table checksum/bounds tests plus ECAM QEMU case | MMIO cache attributes and physical mapping aliasing | Medium | Predicted |
| 9 | Add resource manager for BAR sizing/mapping, IRQ and IOMMU-aware DMA | Resource ownership, negative tests and driver-specific emulation | Never enable bus mastering before DMA isolation | Medium | Predicted |
| 10 | Add actual NVMe/AHCI, NIC, HID, graphics and audio device-family drivers | Per-device tests, QEMU matrix and hardware inventory | Requires vendor/device-specific code and hardware access | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** Limine handoff supplies HHDM and memory map; DAK takes over x86-64 paging; the native ISO uses a fixed freestanding source list.
- **Known:** the PCI scanner uses an injectable config backend, and the hardware backend only executes CF8/CFC reads.
- **Known:** the built-in bridge driver checks secondary/subordinate bus numbers. The scanner does not write PCI configuration registers or probe BAR lengths.
- **Inferred:** QEMU q35 exposes enough PCI configuration mechanism #1 compatibility for the scan to return devices; the new smoke gate will test this.
- **Unknown:** real hardware's BDF inventory and whether legacy config mechanism #1 is available; ACPI MCFG entries and physical ECAM mapping; actual vendor driver coverage.

## Safety boundary

No driver may size BARs by writing all ones, enable bus mastering, alter command registers, route interrupts, or start DMA during discovery. An assigned BAR base is metadata only, not a mapped or owned resource. Unknown devices remain visible and unbound.
