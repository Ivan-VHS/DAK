# Duck implementation gap matrix v1

**Review date:** 2026-12-26  
**Baseline:** DAK main as inspected on 2026-12-26; integration changes are separately proposed in PR #995.  
**Rule:** an architecture document, Reaper policy module, host-side library, fake backend or source file outside the active boot/build graph is not evidence of a working kernel feature.

This matrix replaces the stale assumption that every domain is either fully missing or fully implemented. It records the verified native boundary and the next executable acceptance gate.

## Language and ownership rule

| Layer | Implementation owner | Allowed role |
|---|---|---|
| Duck boot, kernel, MMU, interrupt entry, device/architecture drivers | C11 + x86-64 ASM | Privileged code, hardware entry, interrupt context, page tables, DMA/IRQ ownership |
| Reusable low-level target mechanisms | Pytyliki C11 bootstrap, migrated toward the Pytyliki native language/toolchain | Bounded memory/ISA/MMU/DMA/IRQ/codec primitives; versioned, freestanding interfaces |
| OS policy, service descriptions, typed workflows and user applications | Reaper .rpr, with its C17 compiler/toolchain as a bootstrap | Policy, typed service logic, compiler output, capability requests; never direct privileged access |
| Build orchestration and tests | CMake, shell and CI workflow glue | Build, verify and package; not a product runtime |

Reaper effects and requested capabilities are not grants. The kernel derives identity, address-space ownership and capability grants from kernel-owned task state. Pytyliki validators do not replace kernel page-table mutation or privilege enforcement.

## Current implementation boundary

| Domain | Evidence in the repository | What is not yet a complete native feature | Next acceptance gate |
|---|---|---|---|
| Boot and kernel handoff | Limine BIOS/UEFI Stage 1, boot-info validation, frame allocator, owned page tables and kernel section protections | A successful kernel handoff does not prove user session or OS startup | Build the exact ISO; QEMU BIOS and UEFI must reach the same versioned boot evidence |
| Physical/virtual memory | Early frame allocator, x86-64 page tables, map/protect/unmap and address-space code; PR #995 wires the first private address space into Stage 1 | Demand paging, COW, reclaim, page-fault recovery, user-copy policy at scale, per-CPU roots and SMP TLB shootdown | Positive/negative map tests, W^X/user-supervisor isolation, page-fault tests and multi-CPU TLB shootdown |
| Ring 3 / DABI64 | Existing single-shot PID 1 loader, private PML4, ELF64 PT_LOAD validation, user stack, CPL3 iretq entry and vector 0x80 dispatch; PR #995 adds the missing active-build/boot integration | The smoke image is hand-written ASM. Its syscalls now use the shared Reaper System IDs (console.write=0xB001, process.exit=0x1004); a freestanding System operation registry is linked into the boot image and the kernel admits calls using operation metadata plus kernel-owned capability grants. Only console.write and process.exit have kernel handlers so far. No general process table, reaping, threads or preemptive switch | Run a Reaper-generated ELF in CPL3; bridge calls to the versioned System ABI; reject invalid pointers/handles/capabilities; add create/wait/exit and context-switch tests |
| Interrupts, time and scheduling | Owned GDT/TSS/IST, exception vectors and a bootstrap interrupt gate; a separate cooperative scheduler prototype exists | External IRQ routing, APIC/IOAPIC, timer source, AP startup, per-CPU state and preemptive scheduler are not in the active Stage 1 path | QEMU APIC/EOI, monotonic clock, timer wake-up, preemption, SMP startup and cross-core scheduling tests |
| Storage and VFS | native/storage block-device layer and native/vfs VFS library plus tests are present on main after merged PR #985 | A host library is not a kernel-mounted filesystem. Persistent disk driver, mount lifecycle, crash consistency and reboot-persistent user profiles are not yet proven in booted Duck | Booted block-device discovery, kernel VFS mount, initramfs/tmpfs/devfs/procfs, selected persistent FS, write/fsync/reboot and power-loss fault tests |
| ACPI / PCI / devices | ACPI MADT/MCFG parsers, PCI config/enumeration logic, BAR/capability parsing and device registry code exist | No complete active-boot enumeration + resource broker + DMA isolation + driver lifecycle; no qualified xHCI/virtio/USB HID/Bluetooth stack | QEMU ACPI/PCI inventory evidence, virtio block/net/gpu device probes, BAR/IRQ/DMA isolation, reset/timeout/unbind tests |
| Reaper compiler and runtime | Reaper has a native C17 frontend/IR/LIR path and scalar DABI64 assembly emission for a bounded subset; a C17 ELF64 writer emits a separate Linux x86-64 ET_EXEC subset | Linux ELF output is not a Duck executable. DAK's smoke image is ASM, not Reaper output. Strings, collections, iterators and host I/O are not yet emitted by the DAK assembly backend; no freestanding Reaper runtime or general kernel System service adapter is booted. The older host-only projects/reaper desktop IPC target contains a separate historical System registry with desktop-specific IDs; it is isolated from the canonical native/reaper System ABI and must be migrated or retired before reuse by Ring 3 services | Pin a reviewed Reaper compiler commit; build the compiler in CI; emit a Duck-target artifact; validate ABI note/entry/segments; load and run it in Ring 3; test failure paths |
| Pytyliki low-level substrate | C11 low-level contract has bounded memory map, DMA range validation, capability-gated fake MMIO, clock/power request and IRQ registry; PR #823 adds x86-64 MMU target validation | Fake MMIO is not physical hardware. The MMU validator does not allocate page tables, write CR3, perform INVLPG/TLB shootdown, handle faults or enumerate devices. The Pytyliki native compiler is not yet production-qualified | Merge/qualify the contract tests, consume the versioned ABI from Duck's C11 kernel, then add real hardware backends only with QEMU/board evidence |
| Network | Kernel Ethernet/IPv4 parser, checksum, route table, UDP socket and firewall components exist | Those components do not by themselves provide a complete NIC driver, DMA/ring lifecycle, timers/retransmission, DHCP/DNS or robust TCP socket service in booted Duck | virtio-net driver, interrupt/poll path, DMA ownership, ARP/DHCP, UDP/TCP socket tests, malformed-packet and reconnect tests |
| Graphics / Mora desktop | Framebuffer compositor and kernel shell code; Mora browser/host-native surfaces and GPU host runtime/guards exist | No boot-to-Ring-3 compositor, display/input device service, window server, session manager or Mora-launched DABI64 app | Boot a user-space compositor, connect input/display services, demonstrate window/focus/multi-client lifecycle, then launch Mora session from PID 1 |
| Audio / GPU / power | Policy contracts, host-side GPU runtime, audio modules and platform discovery code | No qualified native virtio-gpu / audio device / ACPI power driver and no user-space service lifecycle | virtio-gpu resource/fence tests, virtio-snd clock/underrun tests, ACPI power transition/reboot/shutdown tests |

## Required order of implementation

1. **Close the Ring 3 vertical slice.** The active boot graph must link the loader and prove the INT 0x80/iretq bootstrap on BIOS and UEFI. This is the scope of PR #995; it is intentionally not called a general scheduler.
2. **Unify the ABI.** Make the 160-byte canonical DABI64 frame transport-neutral. Specify the current interrupt-gate transport separately from any future SYSCALL/SYSRET transport. Bridge bootstrap operations to the Reaper System operation IDs and kernel-owned capability grants. No ABI aliasing by numeric coincidence.
3. **Qualify MMU and interrupt substrate.** Consume the versioned Pytyliki address/PTE validators in the kernel. Then implement fault handling, TLB rules, APIC/timer and preemption in the DAK C/ASM layer.
4. **Build a genuine Reaper user image.** The Reaper-generated artifact must use a Duck-specific entry/ABI and be launched by the real loader. Linux ET_EXEC is a separate target and is not accepted as proof.
5. **Connect VFS and storage to the kernel.** Reuse the existing block/VFS contracts, but add the real device backend, mount lifecycle and persistent boot tests.
6. **Bring up device drivers.** Start with QEMU virtio and explicit DMA/IRQ/resource ownership before physical hardware claims.
7. **Boot the native Mora session.** Build a user-space compositor and native services on the proven process/runtime foundation.
8. **Complete network, audio, GPU and power services** against real device backends, with fault, reset and lifecycle tests.

## Status semantics

- implemented: code is in the active build/boot graph and its stated tests pass on the exact reviewed commit.
- native_partially_verified: privileged/native path exists, but the stated wider feature is incomplete or lacks the full target evidence.
- host_only: usable library/tool exists outside the booted kernel/user system.
- policy_only: architecture or policy definition exists without the required native mechanism.
- planned: no sufficient implementation evidence found.

PR status and the presence of a source file are not test results. The current DAK Ring 3 and Pytyliki MMU changes remain unqualified until CI, ISO build and QEMU checks finish on their exact heads.
