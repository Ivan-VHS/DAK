# DAK × Reaper native-stack integration v1

This document records the ownership map and verification boundary for the native-stack work. It is intentionally an integration map, not a second implementation of the kernel or the Reaper compiler.

## Canonical implementation ownership

| Layer | Canonical implementation | Reaper contract surface |
|---|---|---|
| Boot handoff | `boot/entry.S`, `kernel/boot/entry.c`, `foundation/boot_info.c` | `DAK/kernel/boot_info.rpr`, `DAK/kernel/boot_info_contract.rpr` |
| GDT and TSS | `foundation/gdt_descriptor.c`, `kernel/arch/x86_64/gdt.c` | `DAK/kernel/arch/x86_64.rpr` |
| IDT and exception entry | `foundation/idt.c`, `kernel/arch/x86_64/interrupts.c`, `kernel/arch/x86_64/interrupts.S` | `DAK/kernel/arch/x86_64.rpr`, `DAK/kernel/dabi64.rpr` |
| Physical frames and page tables | `foundation/frame_allocator.c`, `foundation/page_table.c` | `DAK/kernel/memory.rpr`, `DAK/kernel/vm.rpr` |
| x86-64 address spaces | `kernel/arch/x86_64/address_space.c`, `kernel/arch/x86_64/paging.c` | `DAK/kernel/vm.rpr`, `DAK/kernel/arch/x86_64.rpr` |
| Process and ELF loading | `kernel/process/user_process.c`, `kernel/process/elf64.c`, `native/reaper/src/dabi64_process.c` | `DAK/kernel/process.rpr`, `DAK/kernel/dabi64.rpr` |
| Scheduling | `kernel/processor/scheduler.c` | `DAK/kernel/scheduler.rpr` |
| Syscall admission and entry | `kernel/core/syscall_policy.c`, `kernel/arch/x86_64/dabi64_syscall.S`, `native/reaper/src/dabi64_process.c` | `DAK/kernel/syscall.rpr`, `DAK/kernel/dabi64.rpr` |
| VFS | `kernel/src/vfs.c` | `DAK/kernel/syscall.rpr` and service contracts |

The Reaper files are policy and executable contract modules. They do not replace privileged page-table updates, hardware descriptor loading, context switching, syscall entry, or physical I/O.

## Reaper compiler ownership

The full language/compiler implementation remains in the Reaper repository. The DAK-facing integration uses its existing typed IR, lowering, x86-64 code generator, ELF64 writer/linker, DABI64 headers, and native runtime. The small standalone machine-code workbench delivered with this thread remains a reproducible reference prototype; it is not treated as a replacement compiler or a second DAK kernel.

Relevant Reaper implementation areas include:

- `include/reaper/typed_ir.h`, `include/reaper/lir.h`, `include/reaper/dabi64.h`;
- `src/compiler_frontend.c`, `src/codegen_dak_lir.c`, `src/codegen_x86_64.c`;
- `src/elf64.c`, `src/elf64_linker.c`, `src/dabi64_runtime.c`.

## Cross-layer contract suite

`DAK/kernel/native_stack_contract_tests.rpr` composes existing DAK modules and exercises:

- aligned, bounded memory ranges and overflow rejection;
- virtual mappings, page-fault policy, and copy-on-write admission;
- process descriptors, parent identity, capability attenuation, and lifecycle;
- deterministic ready-task selection;
- syscall descriptor, caller-state, capability, argument-count, and payload checks;
- DABI64 frame and lifecycle validation;
- CPU profile, IDT gate, user context, port-I/O, and IPI admission.

These tests validate policy decisions. A successful policy result is not evidence that a privileged hardware operation was executed.

## Native verification in the same workflow

The `Reaper contract tests` workflow runs the composed Reaper contract on the reference engine and VM, then builds and runs the existing host-native tests for:

- DABI64 process frame and ABI;
- kernel DABI64 frame admission;
- four-/five-level page-table logic;
- private x86-64 address-space composition;
- physical frame allocation;
- GDT/TSS descriptors;
- IDT and exception-frame descriptors.

The full repository CI and boot-image workflows retain responsibility for broader target coverage. An actual hardware or QEMU boot is reported only when a boot workflow produces a successful emulator result.

## Current maturity boundary

This integration does not claim that all user-mode process operations, all planned syscalls, SMP scheduling, every filesystem, every driver, or every Reaper source-language construct are complete. Planned interfaces remain planned until the owning native implementation and its tests demonstrate the behavior.
