# DAK DABI64 Ring 3 bootstrap v1

**Target:** active Limine x86-64 kernel, single BSP  
**Status:** source-integrated in `feat/duck-ring3-dabi64-first-process-20261219`; exact BIOS/UEFI QEMU evidence pending.

## Active boot path

`kernel/boot/entry.c` remains the entry path for the Stage 1 ISO. It takes ownership of the kernel page tables, verifies two private address spaces, records the boot handoff and starts `dak-init` through `dak_user_process_run_smoke`. The separate cooperative prototype under `kernel/src` is not used.

## Address spaces

- Each process receives a separate four-level PML4 root.
- Only supervisor-only kernel subtrees are borrowed from the kernel root; user mappings remain private.
- Page mappings require USER permissions and reject W+X. Newly allocated data pages are zeroed before publication.
- CR3 activation switches the current BSP address space. Changes to an active address space invalidate pages with `invlpg`.
- Owned private page tables and data pages are released on explicit destruction; an active address space cannot be destroyed.
- The mechanism is single CPU. Per-CPU root tracking, remote TLB shootdown, AP startup and preemptive scheduling are not yet implemented.

## DABI64 trap

Vector `0x80` is installed as a present DPL3 interrupt gate. The assembly entry saves the general registers and preserves the CPL3 return frame. The CPU pushes `RIP, CS, RFLAGS, RSP, SS`; the canonical Reaper DABI64 v1 frame stores `RIP, RFLAGS, RSP, CS, SS`. Kernel code converts between these layouts explicitly.

The first process supports two syscall IDs:

| RAX | Name | Inputs | Admission |
|---:|---|---|---|
| 1 | `console.write` | RDI=stdout handle 1, RSI=user buffer, RDX=length | Requires `console.write`; maximum 512 bytes; every user page is validated and read through HHDM |
| 2 | `process.exit` | RDI=exit status | Requires `process.exit`; marks PID 1 exited and stops the one-shot QEMU smoke image |

Unknown IDs return `-ENOSYS`; invalid handles, lengths, ranges or missing write capability return a negative error. The structural DABI64 frame validator is a standalone freestanding C module with host CTest cases for ABI version/size, user bounds, selectors, stack alignment and privileged RFLAGS. Invalid return frames are rejected before dispatch. This is a narrow kernel DABI64 implementation for one bootstrap process, not a general syscall service.

## ELF64 and first user process

The builder creates a separate ELF64 x86-64 `ET_EXEC`. DAKBoot validates its bounded `PT_LOAD` metadata. The current loader supports a small page-aligned, contiguous, non-overlapping, non-W+X image within the reserved 64 TiB user window. It maps the load segment into private pages, copies file bytes through HHDM, allocates one RW user stack page, updates TSS.RSP0 and enters CPL3 with `iretq`.

The boot builder produces a separate ELF64 `ET_EXEC` from `boot/user/dabi64_smoke.S`, embeds the exact image bytes into kernel read-only data, and passes that image to `dak_user_process_run_smoke` from the active Limine entry path. The launcher maps one private writable user stack page and calls the bounded C11 `dak_user_stack_build_v1` provider before entering CPL3. The initial DABI64 v1 stack contains a 16-byte-aligned `RSP`, `argc`, a null-terminated `argv` pointer vector and a null-terminated `envp` pointer vector. The current boot fixture passes `argv[0]="dabi64-smoke"` and two fixed environment entries (`DAK_OS=DAK`, `DAK_ABI=DABI64/1`). The Ring 3 smoke ELF checks the vector terminators and exact strings itself, writes `DAK_DABI64_RING3_OK` through `console.write`, checks the returned byte count and calls `process.exit(0)`. This proves the bounded initial-stack boundary, not a general launch-metadata pipeline: no auxiliary vector, TLS setup or argv/envp derivation from a mounted executable namespace is implemented yet. A Reaper-compiler-produced user executable is also not yet wired into this loader. The BIOS/UEFI QEMU harness requires the kernel-side `DAK_USER_STACK_READY argc=1 envc=2` evidence, supervisor and DABI64 dispatcher markers, Ring 3 output, PID 1 exit and status-0 markers before it reports this smoke path successful.

## Freestanding memory runtime

The native kernel build includes `native/kernel/src/memory.c` for bounded byte-wise
`memcpy`, `memmove`, `memset` and `memcmp` support. Volatile byte accesses prevent
the compiler from turning the implementation back into recursive libc calls.
The host CMake target builds the same implementation with the standard-symbol
shims disabled and exercises overlap direction, byte ordering and zero-length
operations through CTest.

This supplies a missing freestanding runtime primitive; it does not add a
general C library, heap, process runtime or VFS.

## Explicit limits

This first process starts directly at kernel boot, not from Mora. It is not preemptively scheduled and does not prove a package manager or application catalogue. General dynamic ELF loading and relocations, auxiliary-vector construction, TLS setup, launch metadata from a mounted executable namespace, VFS, IPC, process reaping, multi-process scheduling, SMP TLB shootdown, user-mode service supervisor, display/input services, compositor, Mora session and Mora-launched system application remain subsequent gates.
