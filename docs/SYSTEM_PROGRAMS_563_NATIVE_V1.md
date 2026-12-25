# Native kernel system-program runtime v1

## Current native implementation

The freestanding native/kernel target contains a C11 kernel-resident dispatcher for all 563 stable system-program IDs. The registry is compiled from system_services_catalog.inc; IDs are contiguous and lookup is constant-time.

There are **24 built-in native query handlers** backed by real kernel-owned state: boot trace, validated initramfs metadata, bootloader memory-map totals, device-registry records, framebuffer presence and known CPU bring-up state. Host C tests execute these handlers against the native boot-trace and device-registry implementations.

Implemented query families include boot event inspection, bounded boot-log export, initramfs inspection, memory-map audit, PCI/USB/ACPI inventory, device bus counts, driver-binding inventory, framebuffer presence, system health and CPU bring-up snapshot.

## Execution boundaries

All 563 IDs are registered. IDs without built-in handlers return provider_unavailable; a handler whose underlying runtime state is absent returns data_unavailable. Those are explicit failures, not simulated success.

State-changing requests are split into prepare and apply. Prepare requires dry-run. Apply requires domain manage capability and explicit operator consent; privileged/device/power effects also require elevation. Actual changes are delegated to a registered native provider. No provider means provider_unavailable.

The present Stage 1 kernel does not yet ship a complete process table, block filesystem, network stack, service supervisor, package database, GPU driver, ACPI enumerator, real-time clock or power controller. Their utilities remain provider-gated.
