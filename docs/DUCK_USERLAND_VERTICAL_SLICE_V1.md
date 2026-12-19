# Duck userland vertical slice v1

**Purpose:** keep the path from firmware boot to a first native system application measurable and honest.  
**Owner:** Duck OS integration in `Ivan-VHS/DAK`  
**Observation:** 2026-12-19  
**Status:** staged readiness baseline; the full vertical slice is not yet complete.

This page describes the *active Limine boot path*. The separate `kernel/src` cooperative prototype, host-side DABI64 reference runtime, ELF inspector, browser Mora and host-native Qt Mora are useful assets, but they are not chained into one booted Duck user session.

## Current implementation map

| Stage | Current status | Real evidence | Not yet proven |
|---|---|---|---|
| Firmware → Limine → Stage 1 | Partial native target path | `kernel/boot/entry.c`, `boot/build-iso.sh`, `boot/test-qemu.sh`, `boot-image.yml` | A user session or process is not started; Stage 1 halts. |
| Kernel bootstrap | Partial native target path | GDT/TSS/IST, exception IDT, page-table takeover, mapping checks, capability-ledger core | Per-process address spaces, APIC/timers/preemption, SMP TLB shootdown and user/supervisor mapping lifecycle. |
| DABI64 kernel boundary | Host contract only | `native/reaper/src/dabi64_process.c`, `native/reaper/src/dabi64_program.c` and native tests | A syscall entry/dispatcher wired into the active Limine kernel. |
| ELF64 → Ring 3 process | Source integrated; QEMU pending | Bounded ET_EXEC/PT_LOAD loader, private address space, RW user stack, `iretq` entry and embedded `duck-init` test executable | Exact BIOS/UEFI QEMU proof, broader ELF coverage, process scheduling and general executable support. |
| Mora session | Host only | Qt host application and browser shell | Duck-native compositor, session supervisor, input service and kernel-launched Mora. |
| System application launch | Catalogue only | `mora/apps.json`, application-manifest schema, browser/host surfaces | A signed/verified Duck-native package started by Mora as a DABI64 process. |

The machine-readable source of truth is [`.architecture/duck-userland-vertical-slice.v1.json`](../.architecture/duck-userland-vertical-slice.v1.json), validated by its [JSON Schema](../.architecture/duck-userland-vertical-slice.v1.schema.json) and [CI validator](../tools/validate_duck_userland_vertical_slice.py).

## First user-process integration slice — 2026-12-19

The implementation branch extends the active Limine image rather than substituting the separate `kernel/src/process.c` cooperative prototype.

- Private PML4 roots, borrowed supervisor-only kernel subtrees, private user pages, W^X checks, CR3 activation and active-root INVLPG are integrated. The mechanism remains single-BSP; SMP shootdown and preemptive scheduling are not implemented.
- The active IDT installs a DPL3 `int 0x80` gate. The assembly stub saves general registers, and kernel code converts the CPU frame to the canonical Reaper DABI64 v1 process-frame before validation. The pure kernel frame validator is a separately tested C module with negative cases for size/version, user range, selectors, alignment and privileged flags.
- A small static ELF64 ET_EXEC image is embedded in the kernel ELF, inspected and mapped into a private user address space with one RW user stack page. The process enters CPL3 through `iretq`.
- The first process is `duck-init` (PID 1, generation 1) with only `console.write` and `process.exit`. It writes a DABI64 marker and exits with status 0.
- User-buffer reads are translated page-by-page and copied through HHDM; the kernel does not blindly dereference user virtual pointers.
- Host contracts and source integration exist. Exact-head BIOS/UEFI QEMU execution remains pending.

**Not implemented by this slice:** general multi-process scheduling, process reaping/restart, argv/envp, a filesystem/VFS, service orchestration, user compositor, input service, kernel-launched Mora, or launching an application from Mora. The first process starts directly from kernel boot to prove the Ring 3/ABI boundary.
 
## Important execution boundaries

### The active boot path

The current Limine Stage 1 enters through `kernel/boot/entry.c`. It validates the boot handoff, initializes early security/audit state, GDT/TSS/IST and the exception IDT, validates memory, activates owned page tables and checks kernel mapping permissions. It then emits the Stage 1 success marker and halts.

This path is the one built by `boot/build-iso.sh` and exercised by the shared QEMU harness. Do not merge its maturity with a separate kernel prototype just because both contain code named process or syscall.

### DABI64 and process execution

`native/reaper/src/dabi64_process.c` validates a process frame and return-state constraints in a host/native contract library. `native/reaper/src/dabi64_program.c` runs a bounded reference program. The separate `kernel/src/syscall.c` and `kernel/src/process.c` prototype uses cooperative kernel-resident tasks and is not part of the current Limine image. None of these is a native Ring 3 DABI64 dispatcher.

`duckboot/core/elf64.c` inspects ELF64 headers and program headers. It does not load segments, construct a user address space, prepare a user stack or enter user mode.

### Mora and system applications

`mora/native/main.cpp` is a Qt host-native application. `ecosystem/mora/index.html` is a browser surface. Both are separate from a Duck kernel-owned desktop session.

`mora/apps.json` and `schemas/mora-application-manifest.v1.schema.json` describe/catalogue host-facing application metadata. The manifest is not an executable process, capability grant or proof of a native Duck launch.

## Required integration order

1. Finish the native kernel base: page ownership, per-process address spaces, user mappings, timer/interrupt scheduling and TLB lifecycle.
2. Add a kernel DABI64 syscall entry/dispatcher to the active Limine image. Bind it to process-generation handles and kernel capability/resource admission.
3. Implement a real ELF64 loader for a tightly bounded executable subset; create guarded user stack, argv/envp and Ring 3 transfer.
4. Launch a minimal Reaper-built user program under QEMU; prove syscall output, return status, isolation and negative-case rejection.
5. Start the Duck user/session supervisor and compositor as supervised user-mode services; launch Mora inside that session.
6. Publish one Duck-native system application with verified package identity, target/ABI/runtime manifest and least-privilege capabilities; launch it through Mora and test IPC, exit and crash recovery.

Each stage must be verified on the exact same pinned source/artifact target. A host unit test, policy fixture, schema check or successful ELF inspection does not complete a native stage.

## Completion condition

The path is complete only when a Reaper-built ELF64 executable boots into an isolated Ring 3 process on the active Limine kernel, successfully calls the kernel DABI64 dispatcher, Mora runs inside the supervised Duck user session, and a first system app launches from Mora with constrained capabilities. The validator deliberately rejects promotion to that state unless the corresponding global evidence flags and stage statuses are updated together.
