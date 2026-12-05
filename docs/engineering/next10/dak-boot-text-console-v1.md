# NEXT-10: DAK Boot Text Console v1

**Task:** integrate the Reaper-inspired 80x25 character-cell console into the DAK-owned x86_64 Limine Stage 1 path.
**Branch:** `feat/boot-text-console-v1`
**Base:** `main` at `fcf0d0a8a47d6b6fc7192e6776caed19513fbc70`
**Scope:** fixed-capacity logical text console, ARGB32 renderer, Limine framebuffer/compositor integration, serial fallback, host tests and boot documentation. No direct VGA physical-memory mapping, no change to Boot Info v1, and no claim of a production terminal or Reaper-native privileged runtime.

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Reconcile boot, framebuffer, compositor, build and ownership contracts | Must preserve the existing Limine and Boot Info v1 path | Source/CI/build graph inspected; Known/Inferred/Unknown recorded | Legacy framebuffer code may contain an unused path; retain it and integrate narrowly | High | Verified |
| 2 | Define fixed 80x25 VGA-compatible cell and cursor contract | Port the useful Reaper sample semantics without importing unsupported syntax into the kernel | Fixed-width cell encoding, bounded writes, cursor and scrolling contract | Avoid treating VGA cell format as a physical VGA text-mode device | High | Ready |
| 3 | Implement heap-free text-cell core | Kernel boot must not depend on libc, allocator or hosted runtime | Strict C11 tests for cell packing, bounds, colours, cursor, controls and scroll | Fixed buffer only; reject unsupported bytes and overlong writes | High | Ready |
| 4 | Implement bounded ARGB32 renderer | Reuse current Limine framebuffer and DAK compositor | Padded-pitch, colour and buffer-bound tests | Only valid 32-bpp RGB targets; otherwise use serial fallback | High | Ready |
| 5 | Connect renderer to existing compositor and Stage 1 entry | Current entry allocates a boot surface but does not initialize the compositor | Framebuffer target and surface accepted before setting ready state | On any invalid descriptor or compositor failure, keep boot progressing on serial | Medium | Ready |
| 6 | Populate boot diagnostics from validated Limine/Boot Info data | Replace the example's invented Multiboot argument with actual DAK-owned handoff facts | Screen and serial include protocol, Boot Info version, memory, kernel and cursor | Never dereference physical boot addresses; print physical values only | High | Ready |
| 7 | Add positive, negative and boundary tests | Protect buffer ranges and preserve existing compositor semantics | Strict C11 test binaries pass; invalid target never writes output | Sanitizers where available; no real MMIO in host tests | High | Ready |
| 8 | Wire into the freestanding ISO build, CMake/CTest and CI path filters | Host-only tests are not kernel-image integration evidence | New translation units appear in both CMake and the explicit ISO object graph | Keep compiler flags and link order aligned | High | Ready |
| 9 | Document the boot-console maturity boundary | Prevent claiming legacy VGA hardware or a full terminal | Docs distinguish logical VGA-compatible cells, RGB framebuffer and serial fallback | Keep Boot Info v1 and graphics ABI unchanged | High | Ready |
| 10 | Build, QEMU-boot and review the full diff; refresh forecast | Final proof must match the exact firmware/image path | Host tests and BIOS/UEFI smoke marker recorded from actual runs | If network/toolchain/QEMU is unavailable, report the blocker and retain only proven host evidence | Medium | Predicted |

## Known / Inferred / Unknown

**Known**
- DAK Stage 1 uses Limine on x86_64, validates Boot Info v1, initializes an early frame allocator and reports `DAK_BOOT_OK stage=1`.
- DAK already contains a kernel framebuffer compositor and an off-screen boot pixel buffer.
- The current boot entry does not call compositor initialization and does not set its framebuffer-ready flag to true.
- The Limine framebuffer response supplies address, width, height, pitch, BPP and RGB channel masks.
- The existing compositor writes a 32-bit pixel target and accepts bounded caller-owned surfaces.

**Inferred**
- A bounded 80x25 logical text grid rendered into the existing off-screen ARGB32 surface can provide the requested boot banner without changing the display ABI.
- A 32-bpp Limine RGB framebuffer can be the scanout target when its descriptor passes all current compositor checks.

**Unknown**
- Whether the current runner environment has the complete DAK checkout, compiler/linker, pinned Limine archive, QEMU and OVMF available for an end-to-end BIOS/UEFI run.
- Whether every supported display configuration advertises 32-bpp RGB. The implementation must use the serial path when it does not.

## Change log

- Initial reconnaissance completed against the exact `main` head and repository guidance.
- Initial strict-C compilation of the text-cell core and ARGB32 renderer succeeded locally; renderer regression tests are being added before repository publication.
