# Native kernel system-program runtime v1

## Native runtime and catalog

The freestanding `native/kernel` target now compiles a kernel-resident C11 dispatcher for all 563 stable system-program IDs. The 563-entry descriptor table is contiguous and statically linked. Each descriptor declares its group and effect class.

At this stage **42 IDs have built-in native query handlers**. These are backed by state held by the kernel rather than hard-coded success responses:

- Boot trace, stage failures, bounded boot-log export and boot timing observations.
- Validated initramfs integrity and bounded CPIO entry listing (name, mode, size and archive offset).
- Limine memory-map backed physical page allocation and free/used page counts.
- Native heap allocation counters and peak usage.
- Cooperative process table snapshots with parent IDs, current-process status and run-queue state counts.
- RAM-backed VFS node, descriptor, quota/free-node and zero-byte-file metrics.
- PCI device inventory, vendor/device IDs, class/subclass, interrupt line/pin and read-only BAR snapshots.
- PCI BAR occupancy/type audit and GPU-class inventory based on PCI class codes.
- Security event-ring counts and kernel service registry list/status/health queries.
- Kernel-owned Ethernet/IPv4 frame inspection through the existing checksum-validating parser.

The freestanding boot path calls the dispatcher for a real process snapshot during the init task and a system-health query during kernel bring-up. The host CTest suite exercises the dispatcher with boot, process, memory, heap, VFS, security, service-registry, PCI-inventory, network-frame and initramfs fixtures.

## Explicit capability and effect rules

- Inspect/query requires the observe capability for the program's domain.
- Prepare for a mutating program is dry-run only.
- Apply requires the domain manage capability and explicit operator consent.
- Privileged, device and power effects additionally require the admin capability and elevated consent.
- Actual changes are delegated to a registered native provider. Missing providers return `provider_unavailable`; unavailable data returns `data_unavailable`. The dispatcher never reports a simulated hardware action as success.
- Query input/output pointers are kernel-owned. User requests must be copied and validated by the syscall/IPC boundary before using this private kernel API.

## Runtime boundaries still open

The following are intentionally **not** declared complete:

- **Process model:** cooperative single-CPU scheduler and kernel tasks are present; there is no preemptive scheduler, SMP scheduling or distinct thread subsystem. Thread-list remains provider-gated.
- **Virtual memory:** the Limine HHDM-backed physical page allocator is present. A complete per-process virtual address-space manager, page-fault handling and demand paging are not exposed as complete services.
- **VFS/storage:** current VFS is a bounded RAM-backed filesystem. It is not a persistent block filesystem; disk usage, mounts, filesystem repair, quotas on real volumes and restore-to-disk are not implemented.
- **Network:** packet parsing/IPv4 checksums work on kernel-owned frames. There is no NIC driver, RX/TX ring, DMA-backed transport, TCP/UDP socket service or live connection tracker yet.
- **Drivers:** PCI config-space enumeration and read-only BAR inventory work. No PCI BAR sizing/resource allocation, driver loader, signature verification, bind/unbind or USB/ACPI enumeration is connected. PCI inventory is not driver binding.
- **Security:** the native security event/risk engine is initialized and its event-ring status is queryable. This is not yet a complete per-process capability broker or mandatory-access-control system.
- **Services:** the kernel service registry records subsystem state/health. It is not a userspace service supervisor with launch, restart, dependency scheduling or IPC isolation.
- **Power:** the power service remains degraded; there is no platform-specific ACPI power controller, thermal driver or battery controller connected.
- **Recovery:** archive integrity and CPIO metadata listing work for the boot initramfs. Block-device snapshots, persistent backups, restore transactions, boot repair and disk recovery remain unimplemented.
- **Hardware inventory:** USB and ACPI scan readiness remain false; the corresponding requests return `data_unavailable`. GPU inventory is a PCI class-code view, not a graphics driver or VRAM manager.

## Build and verification

Build the freestanding kernel:

```sh
make -C native/kernel CC=clang LD=ld.lld
```

Build and run host-side native provider contracts:

```sh
cmake -S native -B build/native-system-services -G Ninja -DBUILD_TESTING=ON
cmake --build build/native-system-services --target duckos_system_services_tests --parallel 2
ctest --test-dir build/native-system-services --output-on-failure -R duckos-native-system-services-563
```

GitHub Actions are configured to run the freestanding kernel and native provider tests. The latest available Actions attempts did not produce job-level test output, so the native compile/test result is not yet confirmed. Do not treat this change as release-ready until those jobs execute successfully and a boot test verifies the image.
