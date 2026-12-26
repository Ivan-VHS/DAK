# Duck platform substrate v1

This workstream adds a small, reviewable x86_64 platform layer to the existing Duck kernel. It does not replace the current kernel, Reaper system programs, boot protocol, DABI64 contracts, device registry, native graphics stack, or system build graph.

## Ownership rules

- Limine remains the qualified external bootloader for the current image. Duck validates the protocol and consumes its handoff; this change does not claim a Duck-owned BIOS/UEFI bootloader.
- \`duck_cpu_probe\` reads CPUID and returns a fixed-size capability snapshot. Feature bits describe CPU-reported hardware only. They do not imply that the kernel has enabled XSAVE state, paging modes, interrupt controllers, or other dependent facilities.
- \`duck_pci_scan\` is read-only and callback-driven. It does not size or assign BARs, enable bus mastering, configure MSI/MSI-X, route interrupts, or bind drivers.
- \`duck_pci_legacy\` implements PCI Configuration Mechanism #1 (CF8/CFC) only. Use it only after platform qualification and with single-owner access. It is not a PCIe ECAM implementation.
- Reaper \`platform_policy.rpr\` decides whether a declarative request has the required capabilities. It cannot execute privileged instructions or load a driver.
- Native kernel code remains freestanding C/Assembly where required. The Reaper compiler/runtime remains owned by the Reaper project and is linked through the existing DAK-owned ABI adapters.

## Layer integration map

The manifest at \`platform_manifest.v1.json\` is the source of truth for the status of all requested layers. \`implemented\` means a bounded implementation exists in source; it does not mean every machine or device is supported. \`partial\` means only the named slice exists. Hardware support is never inferred from a source file being present.

## New APIs

### CPU information

\`duck_cpu_probe(&info)\` is allocation-free and safe to call during early x86_64 initialization. It reports vendor, brand, family/model/stepping, maximum CPUID leaves, and selected feature flags. The kernel logs only the vendor and basic CPU identity. Callers must independently verify OS-managed prerequisites before enabling AVX, APIC, MSRs, or other privileged facilities.

### PCI discovery

\`duck_pci_scan\` accepts a bounded range of buses and a configuration-read callback. The output is a caller-owned array. Capacity exhaustion is reported explicitly and the count describes the valid prefix. Failed config reads terminate the scan with \`DUCK_PCI_IO_ERROR\`; no partial record is treated as a bound device.

The default kernel build compiles both PCI configuration providers, but does not automatically probe all buses at boot. A platform-specific bring-up step must first discover ACPI tables, validate the MCFG windows, establish the correct uncached/device mapping, select a segment-aware ECAM mapping or qualified legacy config provider, establish serialization, validate firmware resource windows, and test the target under QEMU and physical hardware.

## Verification gates before enabling more hardware

1. Host tests cover CPUID output sanity, PCI parsing and multifunction enumeration, MCFG signature/length/reserved bytes/checksum/window validation, mapped ECAM reads, invalid arguments, capacity exhaustion, and I/O failure.
2. Freestanding kernel target compiles the same CPUID and PCI code with \`-ffreestanding\`, no red zone, no SSE, and warnings as errors.
3. QEMU tests validate the selected firmware / chipset / PCI configuration provider. No claim is made for machines not represented in the test matrix.
4. Device-specific drivers separately validate BAR sizing, resource reservation, DMA masks, IOMMU policy, cache coherency, interrupt delivery, reset, timeout, hotplug, and teardown.
5. Each driver must run behind capability checks and the device registry state machine. Discovery alone must never imply permission to access a device.

## Explicit non-goals for v1

This slice does not implement ACPI root-table discovery and MMIO mapping orchestration, xHCI, USB mass storage, NVMe queues, AHCI, Wi-Fi/Ethernet vendor drivers, GPU command submission, DRM/KMS, a preemptive scheduler, SMP startup, context-switch assembly, a hardware-backed syscall transition, a complete VFS, or the Mora native session. Those require independent implementations and target-backed tests.
