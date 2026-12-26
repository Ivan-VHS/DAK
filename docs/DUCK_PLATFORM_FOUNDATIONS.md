# Duck Platform Foundations — Reaper contracts

## Purpose

The Reaper layer groups the requested Duck operating-system surface into 24 versioned domains. It gives system services and diagnostics a consistent vocabulary for boot, kernel, memory, process, storage, devices, graphics, Mora, networking, security, compatibility, gaming, rendering, audio, input, system services and applications, configuration and registry, power, observability, packages, virtualization, toolchain, accessibility and real-time execution.

This is a registry and bounded-snapshot policy layer. It is not a second kernel, a host driver, a GPU backend, a compositor, an audio server or a game engine.

## Source files

- `kernel/reaper-heritage/duck_platform_registry.rpr` — 24-domain registry, unique capability mapping and bounded request admission.
- `kernel/reaper-heritage/duck_platform_snapshots.rpr` — typed Reaper validators for provider snapshots.
- `kernel/reaper-heritage/duck_platform_dabi64.rpr` — validator for the fixed-width native DABI64 snapshot response.
- `include/dak/platform/platform.h` — versioned C11 provider, snapshot, authority and ticket contracts.
- `include/dak/platform/service_registry.h` + `kernel/platform/service_registry.c` — bounded native service catalogue, dependency ordering, lifecycle transitions and restart-loop metrics.
- `include/dak/platform/config_store.h` + `kernel/platform/config_store.c` — bounded in-memory settings registry with typed values, optimistic revisions and FNV-1a integrity checks.
- `kernel/platform/platform_native.c` — read-only snapshots for boot, frame allocator, firewall policy, services and configuration.
- `kernel/platform/platform_authority.c` — capability reserve/commit/abort bridge backed by the kernel Capability Ledger.
- `native/reaper/src/dabi64_platform.c` — DABI64 module and System ABI adapter that authorize, copy and return native provider snapshots.
- `kernel/process/elf64.c` + `kernel/process/elf64.h` — bounded freestanding x86-64 ET_EXEC/PT_LOAD inspection for the Ring 3 bootstrap image.
- `kernel/process/user_process.c` + `kernel/process/user_process.h` — CPL3 INT 0x80 dispatch, kernel-owned process authority, validated user-memory copy-in/copy-out and the live 0x9001 route.
- `kernel/arch/x86_64/dabi64_syscall.S` + `user_entry.S` — hardware trap entry and first Ring 3 entry.
- `boot/user/dabi64_smoke.S` + `dabi64_smoke.ld` — freestanding user ELF that calls 0x9001 and verifies the returned memory snapshot.
- `boot/build-iso.sh` — freestanding kernel link graph now includes process, address-space, platform, Reaper DABI64 and the embedded user smoke image.
- `native/reaper/tests/test_dabi64_platform.c` — C11 capability-ledger, provider, service lifecycle, configuration revision and DABI64 host-adapter tests.
- `tests/test_process_elf64.c` — hosted tests for ELF header, segment, W^X, bounds and entry validation.
- `tests/reaper/duck_platform_foundations.rpr` — positive, negative, boundary and DABI64 response assertions.
- `examples/reaper-heritage/duck_platform_audit.rpr` — read-only fixture audit of the currently evidenced providers.

## Current evidence and limits

Five domains now carry `native-provider-evidence` in this registry:

| Domain | Native C11 implementation | Deliberate limit |
|---|---|---|
| Boot | Validated boot-owned handoff and initramfs evidence | Not a complete UEFI/BIOS boot path or firmware writer |
| Memory | Physical frame allocator accounting snapshot | Not a complete virtual-memory manager, swap or OOM policy |
| Network | Firewall policy table validation and counters | Not a NIC driver, TCP/IP stack or live packet datapath |
| Services | Bounded service registry, dependency checks and lifecycle state transitions | Does not spawn, supervise or restart OS processes |
| Configuration | Typed in-memory settings registry, revision conflicts and checksums | Does not yet persist to VFS or parse JSON/TOML files |

The remaining 19 domains are `contract-only`. Their entries describe ownership and feature boundaries; they are not marked implemented or callable.

## Native C11 and DABI64 vertical slice

The native path now exposes five read-only provider domains:

1. The trusted kernel adapter supplies a per-call `DakPlatformAuthorityV1` containing current-task identity and process-owned capability bindings. The DABI64 argument array cannot supply an identity or capability handle.
2. `dak_dabi64_platform_module_v1()` accepts exactly three I64 arguments: numeric domain code, request ID and capability sequence.
3. `dak_platform_authorize_read()` reserves `DAK_CAP_READ | DAK_CAP_OBSERVE` against `DAK_RESOURCE_PLATFORM_INFO`, including the domain object, range, byte quota, operation quota, expiry and sequence.
4. The registered System ABI operation `DAK_SYSTEM_PLATFORM_SNAPSHOT_READ` (`0x9001`) is gated by `DAK_SYSTEM_CAP_PLATFORM_READ`. The `DakSystemHost` dispatch adapter routes the operation to the versioned DABI64 module.
5. The native provider copies a fixed-width, pointer-free snapshot. On provider failure the kernel capability reservation is aborted; on success it is committed before the DABI64 value is returned. This is a second, domain-specific capability check, independent of the outer System ABI permission.
6. The module returns a 12-element `ARRAY_I64`: ABI version, domain, request ID, provider generation, metric count and seven metric slots. The Reaper contract in `duck_platform_dabi64.rpr` validates the exact response shape and domain-specific invariants.

The current C11 providers read the boot-owned initramfs validation record, the existing physical frame allocator and firewall policy table, plus the new in-memory service registry and configuration store. The service registry validates an acyclic registration order (dependencies may reference only earlier registrations), gates RUNNING on ready dependencies and counts repeated failures. It does not execute service binaries. The configuration store uses typed bounded values, revision-checked writes and FNV-1a integrity checks; persistence and VFS-backed JSON/TOML parsing remain future adapters. The network snapshot is evidence of a validated policy table, not proof of a NIC driver or live packet path. Provider mutations must be serialized by the owning service; the provider contract accepts paired lock/unlock callbacks for that purpose.

The native test target is `dak_reaper_dabi64_platform_tests` / CTest name `dak-reaper-dabi64-platform`. It exercises all five native providers, capability issuance and reservation, denied access, invalid snapshots, dependency readiness, service restart accounting, configuration revision conflicts, sequence advancement after abort, owned DABI64 result memory and release.

## Ring 3 integration and qualification

The previous host-only boundary has been carried into the Stage 1 boot graph:

1. `boot/build-iso.sh` compiles the x86-64 process loader, address-space implementation, DABI64 frame validator, syscall entry assembly, native providers and Reaper System/DABI64 adapters into the freestanding kernel.
2. The same script builds `boot/user/dabi64_smoke.S` as a bounded ET_EXEC ELF and embeds it into the kernel image. The first Stage 1 process is loaded into a private user address space and entered through the actual CPL3 `iretq` path.
3. The Ring 3 process invokes `INT 0x80` with `RAX=0x9001`. The kernel validates the hardware return frame, copies the request through translated user pages, requires the memory domain, replaces the user sequence with a kernel-owned sequence, and calls `dak_system_invoke()`.
4. The process's principal and the memory-domain capability handle are created by the kernel at process setup. The user buffer never carries a principal, capability handle or accepted sequence. The native DABI64 provider reserves/commits against the Capability Ledger.
5. The kernel validates the fixed 12-element response and copies it only into a writable user range. The smoke ELF validates the ABI version, domain, request ID, generation, metric count, page size and physical-frame accounting before printing `DAK_DABI64_RING3_PLATFORM_READ_OK` and exiting successfully.

The smoke route is deliberately single-process and single-domain: the first process receives memory-read authority only. It is not yet a general per-process capability-handle table or a multi-process supervisor. The new `dak-kernel-process-elf64` hosted test covers parser bounds and W^X; the full QEMU BIOS/UEFI Stage 1 run is still the required runtime qualification.

No QEMU success is claimed until the repository's Stage 1 verification job actually boots the updated image and captures both `DAK_DABI64_RING3_PLATFORM_READ_OK` and `DAK_STAGE1_SMOKE_OK`.

## Trust boundary

- Reaper validates copied, bounded records only. It never dereferences kernel pointers.
- Admission requires the capability named by the domain registry, a positive 32-bit request ID and sequence, and an argument budget no greater than 65,536 bytes.
- The kernel-owned DABI64 dispatcher must derive caller identity and authority from kernel state and repeat the capability check before any effect.
- Device writes, DMA setup, firmware changes, driver loading, filesystem repair, package mutation, service restarts and power actions remain disabled until separately implemented and authorized.
- Host previews and fixture-based Reaper tests are not evidence of a booted Duck session.

## Validation

The repository's `.github/workflows/reaper-os-heritage.yml` validates all Reaper heritage sources and runs this contract suite with both Reaper execution engines. The expected marker is `DUCK_PLATFORM_FOUNDATIONS:PASS`; it is a contract-test result, not hardware qualification.
