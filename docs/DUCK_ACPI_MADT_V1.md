# Duck ACPI MADT Parser v1

**Target:** `dak_pci_inventory`  
**ABI:** `include/dak/platform/acpi_madt.h`  
**Implementation:** `native/drivers/acpi_madt.c`  
**Test:** `dak-acpi-madt`

## Executable behavior

The parser accepts a caller-supplied ACPI MADT byte snapshot and validates it before publishing a parsed topology:

- ACPI signature, minimum/advertised table length and checksum.
- Entry header and per-entry remaining-length bounds before reading entry fields.
- Processor Local APIC and Processor Local x2APIC records, with duplicate UID/APIC-ID rejection.
- I/O APIC records, aligned MMIO base addresses and duplicate IDs/GSI bases.
- ISA Interrupt Source Overrides, NMI Source, Local APIC NMI and Local x2APIC NMI records.
- Local APIC Address Override, applied once and checked for page alignment.
- Interrupt polarity/trigger encodings and reserved flag bits.
- Unknown entry types are skipped only after their length is proven to fit inside the table.

Parsing is transactional: the output structure is replaced only after the whole table and the minimum enabled-processor topology validate successfully.

## Privilege boundary

The parser does not locate RSDP/XSDT/RSDT, read physical memory, map ACPI pages, touch APIC MMIO, program IOAPIC redirection, send EOI or enable interrupts. Production discovery must validate the ACPI root table and map a read-only bounded table snapshot before calling this parser. A later APIC initializer owns MMIO mapping, register programming, interrupt routing, timer calibration and SMP startup.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_acpi_madt_tests --parallel
ctest --test-dir build -R "^dak-acpi-madt$" --output-on-failure
```

The fake-table tests cover APIC/x2APIC CPUs, IOAPIC, source overrides and NMI entries, address override, checksum/signature failure, truncated and malformed entries, unsupported flags and duplicate processor identities. Host parser tests are not proof that APIC hardware is initialized.
