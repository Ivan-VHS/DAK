# Duck system programs — 56,783-program target v1

## Objective

Build a coherent catalogue of **56,783 distinct system and basic operating-system programs** for Duck, with Pytyliki responsible for qualified native mechanisms and Duck retaining ownership of every OS-specific integration and privilege decision.

The number is a delivery target, not a claim that 56,783 programs already exist. A filename, catalogue row, alias, parser fixture or wrapper does not count as a program.

## What counts as a delivered program

An item is counted only when it has one canonical owner and source, a stable identifier, an explicit input/output contract, declared effects, bounded dependencies/resources, regression tests, a reproducible build artifact, and an installation/integration path. It enters the delivered count only after Duck integration; release claims additionally require target-specific verification.

The catalogue is organized into these domains:

- boot, platform discovery and early initialization;
- kernel core, syscalls, physical/virtual memory and processor/scheduler mechanisms;
- processes, threads, lifecycle, IPC and service discovery;
- VFS, filesystems, block storage, networking and protocol support;
- device inventory, driver contracts, security, capabilities and audit;
- services, daemons, shell/CLI tools, logs, diagnostics and monitoring;
- packages, updates, backup, recovery, integrity and maintenance;
- power/thermal observation, virtualization, compatibility and developer tooling;
- desktop/session support, system applications, localization, accessibility and verification.

The machine-readable target and counting rules are in `catalogs/duck-system-programs-56783.v1.json`.

## First Pytyliki source and machine-code slice

The integration contract is `integrations/pytyliki/duck-system-primitives.v1.json`. The 16-function Pytyliki Core v1 module covers checked arithmetic, bit manipulation, explicit memory views, UTF-8 validation and caller-owned atomics.

The branch now also contains a narrowly scoped DABI64 code generator. It accepts pure `i64` functions that return one of their `i64` parameters, and emits an x86-64 ELF64 `ET_REL` object with Duck's `EI_OSABI=0xD5` and `.note.duckos.abi` record. Two fixture functions exercise first- and second-argument return.

This is genuine machine-code object generation for a small subset, not a general-purpose compiler. It does not yet lower the primitive module's arithmetic, memory, atomic or I/O operations; it does not produce a linked executable, and Duck's current image loader does not yet consume these relocatable objects. The DAK branch now has a compile-time layout parity test for the DABI64 call-frame/value records and a strict DAKBoot ELF admission validator. The user-process source now calls the strict path; CTest covers the active dakboot validator's OSABI/PT_NOTE handling and rejects missing notes, wrong OSABI and incompatible ABI revisions. The whole Ring-3 process target and QEMU path have not yet been proven by this change. The ET_REL object cannot be executed directly; a static linker must turn it into an ET_EXEC and preserve the note as PT_NOTE, and a user startup wrapper must establish the DABI64 R10/R11 call frame.

## Language ownership and trust boundaries

- Pytyliki owns native, bounded mechanisms and target-specific implementations.
- Duck owns boot, kernel, syscall, capability enforcement, services and OS integration.
- Reaper owns general OS policy and orchestration; Pytyliki source must not bypass that policy.
- Imported or checked source is never auto-executed.
- User-mode, service, and kernel execution are separate maturity and privilege stages.
- The existing `integrations/pytyliki/dak-platform.v1.json` remains default-deny and read-only. This task does not grant driver binding, MMIO, DMA, firmware writes, power changes, process creation, network access or mount authority.

## Current baseline

- Target requested: **56,783 programs**.
- New Pytyliki source functions in the first slice: **16**.
- Pytyliki parser/source-check CI: pending.
- DABI64 x86-64 object-codegen CI: pending.
- DAK/Pytyliki DABI64 layout parity CI: pending.
- Linked executable programs: **0**.
- Programs installed into Duck: **0**.

This baseline is intentionally conservative. It creates a build-checked source entry point and a versioned Duck integration contract without pretending that code has been compiled or installed into a running OS.

## Existing Duck building blocks and maturity boundaries

The DAK repository already contains useful partial foundations, but they must not be mistaken for a complete native OS userland:

- Physical memory: bounded frame allocator and page-table code exist in the C11 bootstrap foundation.
- Processes: a DABI64 frame validator and an initial single-process ELF64/Ring-3 smoke path exist; a complete multiprocess runtime and full executable loader are not established by these files.
- IPC: a bounded single-producer/single-consumer kernel ring exists; endpoint authorization, multiparty scheduling and service-grade IPC still need integration.
- Filesystem: the Reaper VFS path-policy source and initramfs packaging helper exist. A complete native VFS, filesystem drivers and persistent-storage stack are not established by those declarations.
- Networking: Reaper source describes DNS, IPv4, TCP and UDP surfaces; source declarations are not evidence of a complete native NIC/protocol stack.
- Services: init/supervisor/dispatch policy sources exist, plus host service components. Native startup, supervision, restart and shutdown need a verified end-to-end service process path.
- Packages/rootfs: a bounded host-side package-store prototype and initramfs root exist. The prototype documentation explicitly records missing signed repository metadata, dependency resolution, service activation and atomic upgrades; it is not yet a production privileged package manager.

## Acceptance gates

1. Pytyliki frontend and DABI64 object-generation tests pass in CI.
2. DAK's DABI64 layout parity test passes against the same fixed-width call-frame/value contract.
3. Extend Pytyliki lowering to constants, checked arithmetic, local values, control flow and calls; add negative and differential tests.
4. Implement a deterministic DABI64 static linker and ET_EXEC output with the agreed relocation subset.
5. Validate DABI64 OSABI/note, segments, permissions and entry point in Duck's user-process loader.
6. Integrate process/memory/IPC/VFS/network/service mechanisms through Duck-owned kernel capability and syscall checks.
7. Add a DABI64 user startup wrapper which validates and constructs the call frame before invoking a generated function entry point.
8. Produce signed package metadata, dependency resolution, rollback and atomic rootfs publication before treating package delivery as production-ready.
9. Boot the image in QEMU and execute the generated DABI64 smoke program through the actual process loader.
10. Count each utility only after it has source, contract, tests, reproducible executable, package manifest, and successful Duck integration evidence.
