# DAK Helix Kernel Foundation v1

**Target:** x86_64 · Limine handoff · freestanding C11 and x86-64 assembly  
**Boot artifact:** BIOS/UEFI hybrid Stage 1 ISO  
**Status:** source integration submitted; CI and QEMU evidence remain the acceptance gates

## Design decision

DAK has one kernel image and one machine-authority boundary. It is not a set of independently booted kernels. Its architecture is deliberately hybrid:

- a small hardware-facing bootstrap substrate owns entry, CPU tables, exceptions and memory takeover;
- a monolithic privileged core owns physical resources and the future process/syscall boundary;
- an exokernel-inspired capability ledger makes resource authority explicit and auditable;
- microkernel-like isolation is the target boundary for future user services and drivers, not a second kernel running beside the core;
- “nanokernel” describes the earliest machine substrate; it is not another executable layer.

The labels monolithic, microkernel, hybrid and exokernel describe different architectural properties. They are not five kernels that can all be enabled independently.

## Canonical native boot path

The actual Stage 1 image is assembled by `boot/build-iso.sh`. It compiles a freestanding ELF from the root `kernel/` and `foundation/` source graph. The legacy `native/kernel/` directory is not the source graph for this ISO.

### Firmware and boot

- The ELF entry point is `_start`, defined in `kernel/boot/entry.c` and selected by `kernel/linker.ld`.
- The kernel is ELF64 for x86_64, with separate executable, read-only and writable linker sections.
- The current boot contract is supplied by Limine. The ISO build has BIOS and UEFI paths and uses the repository-pinned Limine toolchain.
- Firmware and the loader establish the environment from which the kernel starts. The kernel currently begins in x86_64 long mode; its own 16-bit real-mode → 32-bit protected-mode → 64-bit long-mode transition is not implemented.
- BIOS and UEFI are firmware interfaces, not kernel implementations. DAK does not contain replacement BIOS or UEFI firmware.
- GRUB is not the loader selected by the current image. It may be supported as a separate future boot path; it is not built into this ISO.
- MBR/GPT partition discovery and DAK-owned FAT32/ext2 drivers are not part of the current kernel path.

### CPU tables and exceptions

- DAK installs its own x86_64 GDT, kernel/user descriptor entries, TSS, RSP0 stack and dedicated IST stacks for double fault, NMI and page fault.
- DAK installs IDT gates for CPU exception vectors 0–31.
- Exception assembly preserves the defined register frame. The dispatcher records vector, error code, instruction pointer and CR2 for page faults.
- Maskable interrupts remain disabled during Stage 1. Exception handling is diagnostic and fatal; it is not yet a recoverable page-fault or process-exception subsystem.
- External IRQ routing, IOAPIC, local APIC, legacy PIC programming, timer calibration and AP startup are not enabled by this boot path.

### Physical and virtual memory

- `foundation/frame_allocator.c` builds a bounded physical-frame allocator from the validated Limine memory map. It tracks exact extents and checks accounting and release operations.
- `foundation/page_table.c` and `kernel/arch/x86_64/paging.c` clone the active four-level hierarchy into owned page-table pages, activate an owned CR3, enable NX where available and set CR0.WP.
- The boot path sets section permissions so text is non-writable, read-only data is not writable, and data/BSS is writable and non-executable where NX is supported. It verifies these mappings and exercises map/translate/unmap.
- `foundation/buddy_allocator.c` contains a bounded bitmap buddy allocator over up to 4096 pages, with external metadata and an atomic spin guard. It is now exposed as a separate host CMake target; it is not linked into `dak_boot_contract` or the current Stage 1 image.
- `tests/test_buddy_allocator.c` is a host-backed contract test for split/merge, page alignment, exact frees, double-free rejection, exhaustion and accounting conservation. It does not test a physical direct map or boot-time memory-map integration. The allocator spin guard is not NMI-safe and must not be called from interrupt context.
- Per-process address-space lifecycle, copy-on-write, demand paging, swap, page-fault recovery and TLB shootdown protocol are not implemented yet. The buddy pool is a bounded allocator; it does not replace the physical frame allocator.

### Scheduler and contexts

- The x86_64 scheduler module uses fixed-capacity CPU/thread tables, explicit CPU and thread state transitions, affinity masks, priority/deadline ordering and a bounded time quantum.
- The x86_64 context helper and assembly switch routine save and restore ABI-preserved register state and flags.
- The Stage 1 image links these objects and initializes one bootstrap CPU as online. This is scheduler-core initialization, not evidence of running user tasks.
- The image still leaves interrupts disabled. No APIC/PIT/HPET timer is armed, no preemption occurs, no AP is brought online and no ring-3 task is entered.
- Existing process, syscall and VFS source experiments outside the Stage 1 graph are not promoted to kernel services by linking the scheduler.

## Contracts still pending

| Area | Current boundary |
|---|---|
| Ring 3, privilege transition, syscall/sysret, DABI64 | Not wired into the boot image; no user-mode authority boundary yet |
| Process manager and address spaces | Scheduler data structures exist; process creation, isolation and lifecycle are not implemented in Stage 1 |
| Heap, slab and general allocator integration | Existing allocator experiments are separate; the buddy pool is the only newly wired allocation domain |
| PCI, ACPI, device tree, DMA and MMIO broker | No native discovery or general driver loading in Stage 1 |
| APIC/PIC, timer, SMP and preemption | Not enabled; bootstrap CPU only |
| VFS, mounts, FAT32, ext2, block devices, sockets and pipes | Not implemented as a native Stage 1 storage/network stack |
| Locks, semaphores, mutexes and IPC | The scheduler's internal lock is not a complete public synchronization or IPC API |
| ELF/PE loading and user runtime | The kernel image is ELF64; general user executable loading and PE compatibility are not implemented |
| Crash dumps, symbols and interactive debugger | Serial boot/exception diagnostics exist; a full debugger and dump pipeline do not |
| ARM64 and RISC-V | Architecture ports are not implemented; x86_64 is the only current native target |

Reaper ownership, lifetime, result/error and ABI contracts can describe intended semantics, but a policy contract does not enforce kernel memory safety unless a native adapter is connected.

## Build and verification

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
bash boot/build-iso.sh --work-dir build/dak-boot --output build/DAK-Stage1-x86_64.iso
bash boot/test-qemu.sh --iso build/DAK-Stage1-x86_64.iso
```

The root CTest suite includes a focused host-side buddy allocator test. It checks only the allocator contract over a test arena; it is not proof that the allocator is called by the boot path. The QEMU gate is the evidence for the integrated Stage 1 image and exercises BIOS and UEFI through the repository's pinned loader path. A source file or passing host unit test alone does not prove successful boot on physical hardware.

## Security invariants

1. Firmware memory is untrusted input until the versioned Boot Info validator accepts its ranges.
2. Reserved, bad and MMIO regions never become allocatable RAM.
3. Every physical allocation has an exact size and release record.
4. A buddy allocation is freed only by its exact starting physical address; double free and interior free are rejected.
5. The kernel does not enable maskable interrupts before an owned interrupt-controller/timer path is ready.
6. W^X and supervisor write-protect permissions are verified after page-table takeover where hardware supports them.
7. User pointers, syscall handles, DMA buffers and driver resources must not be trusted until their future owner/capability checks exist.

## Source ownership

- `boot/build-iso.sh` — canonical freestanding source graph and ELF/ISO link.
- `kernel/boot/entry.c` — Stage 1 orchestration and serial boot evidence.
- `kernel/arch/x86_64/` — x86_64 CPU, paging, exception and context primitives.
- `kernel/processor/` — bounded scheduler policy and state transitions.
- `foundation/frame_allocator.c` — physical frame allocator.
- `foundation/buddy_allocator.c` — bounded buddy pool.
- `foundation/page_table.c` — owned page-table operations.
- `tests/test_buddy_allocator.c`, `tests/test_processor_scheduler.c`, `tests/test_x86_64_context.c` — host conformance tests.

The next maturity step is timer/APIC integration and ring-3 entry behind an audited syscall/capability boundary. These must be implemented as separate, testable milestones rather than enabled by a boot-time flag.
