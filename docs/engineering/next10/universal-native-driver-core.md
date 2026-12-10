# NEXT-10: DAK Native PCI/PCIe Discovery

## Outcome

Extend the existing bounded C11 driver registry with real x86-64 PCI function
discovery during Limine Stage 1. This milestone uses PCI configuration
mechanism #1 (I/O ports CF8/CFC), a read-only compatible configuration-space
path that can enumerate conventional PCI and PCIe functions exposed through
the compatibility configuration interface. PCIe extended configuration space
and ACPI MCFG/ECAM remain a subsequent backend, not a claim of this change.

## Ten-stage rolling horizon

| Stage | Outcome / dependency | Evidence gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect Limine handoff, HHDM, owned paging and freestanding build graph | Source map and build source list inspected | Existing HHDM does not guarantee an ECAM mapping | High | Verified |
| 2 | Implement bus-neutral PCI BDF scan and BAR identity decoder | Host mock tests for absent devices, multifunction, bridges, BARs and capacity | Malformed config response fails scan | High | In progress |
| 3 | Add x86-64 CF8/CFC read-only config backend | Freestanding object compiles; no config writes exist | Legacy mechanism has only first 256 config bytes | High | Predicted |
| 4 | Register built-in PCI-to-PCI bridge topology driver and bind scan results | Bridge matching and invalid topology tests | Unknown endpoints remain unbound | High | Predicted |
| 5 | Integrate scanner into Limine Stage 1 boot after owned paging | Serial log reports discovered/bound/unbound counts | Boot I/O privilege or emulator topology issue; keep failure non-fatal | Medium | Predicted |
| 6 | Wire root CMake and boot ISO source graph consistently | Host CTest + freestanding ELF link | Link/source drift; single explicit source list | High | Predicted |
| 7 | Add QEMU q35 machine fixtures with known PCI devices | BIOS/UEFI logs include expected vendor/device IDs and counts | Machine defaults vary; add explicit NIC/storage devices | Medium | Predicted |
| 8 | Add ACPI RSDP/XSDT/MCFG bounded parser and ECAM mapping service | Table checksum/bounds tests and ECAM QEMU test | Cache attributes and physical mapping aliasing | Medium | Predicted |
| 9 | Add device-family drivers only with safe resource, IRQ and DMA services | Per-driver conformance and hardware/emulator test | Avoid BAR sizing writes until resource manager is ready | Medium | Predicted |
| 10 | Harden hotplug/concurrency, inventory telemetry and signed module policy | SMP-safe registry, removal/reprobe tests, provenance validation | Registry is currently bootstrap single-writer | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** Limine boot response exposes HHDM and memory map; owned x86-64 page tables are activated; the Stage 1 image is built by `boot/build-iso.sh` from an explicit freestanding source list.
- **Known:** driver registry is bounded, and the current implementation has host regression tests.
- **Inferred:** the q35 emulator's root complex exposes conventional configuration mechanism #1; QEMU smoke test will verify this assumption.
- **Unknown:** actual PCIe endpoint inventory on the user's physical hardware; firmware-specific resource assignment; availability of MCFG apertures in the inherited address space.
- **Unknown:** vendor GPU/NIC/storage device support until family-specific driver implementations and resource services exist.

No driver may size BARs by writing all ones, enable bus mastering, change command registers, or perform device DMA in this discovery milestone. The scanner only reads config space.
