# DAK Platform Fabric v1

**Contract:** `dak.platform-fabric/v1`  
**Native profile:** C11, freestanding-compatible core API  
**Primary target:** x86-64  
**Status:** operation registry and capability-gated provider broker implemented; concrete providers remain individually qualified.

## Purpose

The Platform Fabric is DAK's native system-call and device-service admission boundary. It provides one typed operation vocabulary for kernel and system services while keeping hardware execution in trusted providers. It is DAK-owned and uses the DAK capability ledger directly; it is not a copy of Reaper's host runtime.

The v1 registry contains 87 operations covering time, processes, threads, scheduling, virtual memory, filesystems, sockets, IPC, services, configuration, devices, drivers, MMIO, DMA, interrupts, GPU, audio, video, cryptography, secure boot, dynamic modules, debug symbols, logs, telemetry, profiling, power, sensors, biometrics, smart cards, virtualization, containers, packages, backup, desktop input/output, accessibility, fonts, DPI and UTF-8 normalization.

## Enforcement path

1. A kernel service resolves the current caller identity from the trusted task object and constructs a `dak_platform_request`. User payloads cannot choose their own principal.
2. The operation registry selects a fixed resource class and required rights. A request cannot lower or replace them.
3. `dak_capability_reserve` checks capability generation and epoch, owner identity, resource identity, rights, range, monotonic sequence, expiry and byte/operation budgets.
4. Only an admitted request reaches the installed provider. No provider means the operation is unavailable.
5. Provider output sizes and committed byte counts are checked against caller-supplied capacities and the reservation before ledger commit. Provider errors abort the reservation.
6. Bounded metrics record calls, denials, failures and committed bytes.

The existing capability ledger remains the authority for expiry, delegation, revocation, quotas and stale-handle rejection. The fabric is not a second permission store.

## Provider contract

A provider is trusted kernel or driver code, not an untrusted plugin. It must validate operation-specific arguments, treat all buffers as borrowed for the duration of the call, never retain request pointers, and return output sizes no larger than supplied capacities. Providers that perform irreversible device or storage effects must use their own prepare/commit or compensation mechanism: a later ledger commit does not physically roll back an effect already performed by faulty provider code.

One fabric context is serialized by its owning kernel service. Independent per-CPU or per-service contexts may be used when the provider and capability ledger permit it. NMI handlers must not call the ledger.

## New resource domains

The capability ledger's resource type set now includes clock, service, configuration, firmware, module, display, input, clipboard, notification, sensor, package, backup, accessibility, biometric, font, video, debug, telemetry, virtual machine, container, smart card and cryptography. Existing process, thread, memory, MMIO, DMA, IRQ, CPU-set, IPC, storage, device, graphics, audio, network, power and event-stream types retain their identifiers.

## What this delivers — and what it does not

| Area | Delivered by this change | Still requires a concrete provider or separate milestone |
|---|---|---|
| ABI and syscall boundary | Typed C11 operation IDs, resource/rights table, bounded provider request/response and status codes | User-mode syscall entry, process-owned handles and full syscall dispatch wiring |
| Authorization | Reserve/commit/abort against DAK's generation/epoch capability ledger | Per-process grant issuance, syscall integration and race/interrupt qualification |
| Memory and files | Map/unmap/protect and VFS operation IDs | Address-space manager, demand paging, persistent filesystems, mount drivers and crash recovery |
| Processes and scheduling | Process/thread/task operation IDs | Preemptive scheduling, full thread lifecycle, priorities, timers and wait queues |
| Network and IPC | Socket and channel operation IDs | TCP/IP stack, NIC drivers, socket objects, transport and namespace enforcement |
| Hardware | Device, driver, MMIO, DMA and IRQ operation IDs with typed grants | Physical bus enumeration, driver model, IOMMU, DMA cache maintenance and real IRQ routing |
| GPU and media | GPU buffers, shader, audio and video operation IDs | Vulkan/DirectX/Metal/OpenGL providers, GPU command submission, audio devices and codec acceleration |
| Security | Crypto, signature, secure-boot and biometric operation IDs | Reviewed cryptographic implementation, certificate store, measured boot and hardware trust anchors |
| Isolation and delivery | VM, container, package, update and backup operation IDs | Hypervisor, namespaces/cgroups/seccomp equivalents, installer, atomic updater and persistent snapshots |
| Desktop | Window, display, input, clipboard, notifications, tray, accessibility, fonts and DPI operation IDs | Kernel compositor, window manager, input drivers, text rasterizer and accessibility provider |
| Observability | Journal, telemetry, profiling, debug symbols and stack-trace operation IDs | Persistent logging, symbol servers, DWARF/PDB integration and panic dump storage |

A registered opcode proves only that the kernel API understands the operation and its authorization requirements. It does not prove the provider exists. Each provider must be marked delivered only after native implementation, negative tests and target evidence pass.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_platform_fabric_tests
ctest --test-dir build -R dak-platform-fabric --output-on-failure
```

The mock provider test checks successful dispatch, operation-to-right enforcement, resource binding, provider failure rollback, invalid output accounting and metrics. It is not a QEMU boot test and does not qualify a physical driver.

## Integration direction

Reaper owns `.rpr` language meaning, grammar, type/effect rules, modules, macros, compiler and DABI64 compatibility. DAK owns privileged service and hardware behavior. Pytyliki supplies measured native diagnostics, OPlague supplies inspection and security analysis, Unified/Ynifed validates source/effect metadata, and VentuSample supplies bounded user-space audio jobs. These projects use versioned manifests and DAK service providers; none receives ambient kernel access.
