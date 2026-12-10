# NEXT-10: DAK Native PCI/PCIe Discovery

## Outcome

Add real x86-64 PCI/PCIe configuration discovery to Limine Stage 1, select
registered native drivers, and keep unsupported devices inert. The discovery
path prefers ACPI MCFG/PCIe ECAM and falls back to read-only CF8/CFC
Configuration Mechanism #1.

## Rolling horizon

| Stage | Outcome / dependency | Evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect Limine handoff, HHDM, owned paging and freestanding build graph | Source and boot graph inspected | ACPI mapping depends on Limine base revision | High | Verified |
| 2 | Implement bounded read-only BDF scanner, identity and BAR metadata | Mock tests: absent functions, multifunction, bridges, 64-bit BAR and capacity | Failed config reads stop scan with partial count | High | Implemented; CI pending |
| 3 | Add native x86-64 CF8/CFC backend | Freestanding object in Stage 1 link | Legacy mechanism exposes only 256-byte space | High | Implemented; CI pending |
| 4 | Parse RSDP/XSDT/RSDT/MCFG and validate ECAM allocations | Host checksum, length, overlap and capacity tests | Firmware malformed tables fall back to legacy | High | Implemented; CI pending |
| 5 | Map one ECAM bus window at a time and scan 4 KiB config space | C11 backend, QEMU q35 serial inventory and PCIe Extended Capabilities | Cache aliases / reserved mappings; use HHDM only after UC protection, else dedicated uncached window | Medium | Implemented; CI pending |
| 6 | Probe built-in PCI bridge driver and preserve unmatched inventory | Host binding test plus boot inventory | Other endpoints remain unbound until a concrete driver exists | High | Implemented; CI pending |
| 7 | Keep host CMake and freestanding ISO source graphs in sync | CMake/CTest and boot-image workflow pass | Link/source drift | High | Implemented; CI pending |
| 8 | Require non-empty PCI inventory in BIOS and UEFI q35 smoke | Serial logs include discovered count and at least one BDF | Emulator firmware / device topology varies | Medium | Implemented; QEMU pending |
| 9 | Add resource manager for BAR sizing/mapping, IRQ and IOMMU-aware DMA | Resource ownership, negative tests and driver-specific emulation | Never enable bus mastering before DMA isolation | Medium | Predicted |
| 10 | Add operational NVMe/AHCI, NIC, HID, graphics and audio drivers plus signed package policy | Per-device tests, QEMU matrix, provenance and hardware inventory | Requires device-family code and hardware access | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** Limine Base Revision 6 is requested. Its protocol defines the RSDP pointer and ACPI table mapping through HHDM; ACPI root-table entries are physical addresses.
- **Known:** DAK has an owned x86-64 page-table hierarchy and a bounded frame allocator.
- **Known:** PCI scanner reads conventional identity/configuration registers and PCIe capability chains. The ECAM backend can read 4 KiB only for MCFG segment-0 bus ranges.
- **Known:** PCI config reads are read-only; BAR sizing, Command-register writes, bus mastering, IRQ routing and DMA do not happen.
- **Inferred:** QEMU q35 firmware exposes a usable segment-0 MCFG window and at least one PCI function; the BIOS/UEFI smoke gate will test each boot path.
- **Unknown:** actual physical machine BDF inventory, MCFG layout, whether ECAM pages are already HHDM mapped, and actual endpoint driver compatibility.

## Safety boundary

No driver may size BARs by writing all ones, enable bus mastering, alter command
registers, route interrupts, or start DMA in the discovery milestone. An
assigned BAR base is metadata, not a mapped or owned resource. Discovered but
unsupported endpoints remain unbound. Automatic loading currently means
automatic selection/probing of registered built-in drivers; a dynamic ELF
module loader and endpoint driver portfolio remain future work.
