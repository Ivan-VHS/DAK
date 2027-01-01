# Reaper freestanding kernel bridge v1

**Status:** implementation integrated in the Reaper/DAK work branches; BIOS/UEFI qualification is pending CI.
**Purpose:** execute a small native Reaper-compiled policy module from the already booted DAK kernel without a hosted runtime.

## Build path

The DAK boot-image workflow checks out a pinned Reaper commit, builds its native `reaper-c` compiler, and runs the ELF64/freestanding CTest gates. The kernel Makefile then invokes:

```sh
reaper-c --emit-asm --target reaper-freestanding-x86_64-v1 \
    targets/dak/freestanding_stage0.rpr -o build/reaper-kernel-policy.S
clang --target=x86_64-unknown-none-elf -mno-red-zone -mcmodel=kernel \
    -c build/reaper-kernel-policy.S -o build/reaper-kernel-policy.o
```

The resulting object is linked into `src/native/kernel/build/kernel.elf` by the existing DAK Limine linker script. Before link, Reaper's native `reaper-dak-elf-mark-osabi` utility validates the full DABI64 note and marks the ET_REL object with `EI_OSABI=0xD5`; after link it verifies the final ET_EXEC has the corresponding PT_NOTE and applies the same marker to the kernel ELF. The final ELF is checked for the Limine request sections, the DABI64 note section and PT_NOTE segment, the exported `reaper_kernel_stage0` entry and unresolved symbols.

## Runtime adapter

The compiler emits a SysV-callable `reaper_kernel_stage0()` wrapper. It creates the fixed 48-byte DABI64 call frame on the kernel stack, passes its address in R10 and the result record in R11, calls the generated `dak_fn_1` stage-zero function directly, and checks both the DABI64 status and its zero-valued `i64` result before returning a C status code.

The current source fixture `targets/dak/freestanding_stage0.rpr` is intentionally a scalar, allocation-free stage-zero module. It has no libc, Python, heap, filesystem, device or interrupt dependencies. The kernel calls it from `kmain` after serial initialization and halts if the result is not successful.

The kernel desktop bootstrap now initializes a real bounded `DakDesktopCore`
window model, creates and focuses the `Mora Workspace` window, and draws a
kernel-resident Mora shell directly into the validated Limine framebuffer.
The renderer uses a static 5x7 glyph table, clipped framebuffer operations and
the DAK window snapshot API; it allocates no memory and imports no hosted
runtime. The framebuffer descriptor is bounded to a maximum 128 MiB mapped
surface before any write. The present shell is a first renderable desktop
surface, not yet an interactive compositor or a user process.

A successful QEMU run must contain:

```text
[reaper] freestanding stage-zero module executed; status=passed
[mora] kernel framebuffer shell rendered; input=pending userspace=pending
[initramfs] newc archive validated
[boot] early kernel stage complete
```

The BIOS and OVMF UEFI verifier both require these markers. This proves that a
Reaper-produced freestanding object executed inside the DAK kernel and that
the kernel created its Mora window model and rendered a first framebuffer
shell under the emulated firmware route. It does not prove interactive input,
window event routing, a compositor service, PID 1 or a user desktop session.

## Scope boundary

This is the first executable Reaper-to-kernel bridge, **not** a claim that the entire kernel is written in Reaper. The native source backend remains a constrained scalar subset. Kernel memory layouts, pointers/slices, MMIO, atomics, interrupt entry, ownership and the full freestanding runtime still require native lowering and ABI qualification.

The current kernel desktop path now initializes the bounded window/workspace/session state, creates and focuses a `Mora Workspace` window, and draws a kernel-resident Mora framebuffer shell. A host test compiles the bootstrap and desktop-core sources together, renders into a test RGB framebuffer, and checks the black panel/yellow accent pixels plus invalid-buffer rejection. BIOS and UEFI QEMU also require the explicit shell-render marker.

The shell is not yet an interactive compositor or a userspace desktop. Input routing, application event dispatch, real desktop service providers, PID 1 and the DABI64 user session remain disconnected. Therefore the shell-render marker proves the kernel drew the first Mora surface; it is not a claim that the full Mora Desktop is running.

## Next qualification gates

1. Run the pinned Reaper compiler, linker and freestanding object tests in DAK CI.
2. Build the final DAK kernel ELF and inspect all PHDR/SHDR/ABI sections.
3. Boot that exact image through Limine in BIOS and OVMF UEFI QEMU and require the Reaper marker.
4. Connect a real software compositor to the window/workspace model and the framebuffer surface.
5. Connect an input event source, window focus/move/close operations and actual desktop service providers.
6. Start a bounded DABI64 user session and Mora shell; only then promote the boot result to a live desktop.

Until the latter gates pass, report the state as **Reaper stage-zero executed in DAK kernel; Mora desktop not yet qualified**.
