# DAK kernel requirements v1

**Contract:** `dak.kernel-requirements/v1`  
**Scope:** the C11 boot-information, physical-frame allocator, GDT/TSS and IDT bootstrap contracts currently present in this repository.  
**Normative language:** MUST and MUST NOT are requirements. This document does not declare the whole DAK operating system release-ready.

The IDs below are stable. Retired IDs are never reused. A behavior change updates this document, its implementation, positive and negative tests, and the traceability registry in one reviewed change.

## DAK-MM-001 — Page-frame eligibility and alignment

The frame allocator MUST return only complete 4 KiB frames wholly contained in usable memory. Returned frame addresses MUST be 4 KiB aligned. Reserved, MMIO and bad-memory regions MUST NOT be allocated.

Related engineering basis: `docs/KERNEL_SCIENCE_INVARIANTS_V1.md` (M2 and M10).

## DAK-MM-002 — Invalid maps and allocator failure

The frame allocator MUST reject overlapping or overflowing memory maps, missing usable memory, and invalid arguments with an explicit result. It MUST NOT convert exhaustion or invalid input into an out-of-range allocation. A failed reinitialization MUST leave a previously valid allocator state unchanged.

## DAK-BOOT-001 — Versioned boot handoff validation

The boot-information validator MUST validate the v1 handoff version, required fields, ranges, memory-map ordering and overlap, reserved fields, framebuffer contract, and consistency of optional initramfs data. It MUST fail closed for invalid input while accepting compatible v1-prefix extensions.

Related contract: `docs/REAPER_BOOT_INFO_V1.md`.

## DAK-X86-GDT-001 — GDT and 64-bit TSS layout

The bootstrap GDT/TSS descriptor builder MUST preserve the specified x86-64 descriptor encoding, TSS size and field offsets, and MUST reject invalid arguments and unsupported TSS limits.

Related contract: `docs/X86_64_GDT_TSS_IST_V1.md`.

## DAK-X86-IDT-001 — IDT gates, exception frame and IST routing

The IDT contract MUST preserve the 16-byte gate layout and exception-frame offsets, route NMI to IST2, double fault to IST1 and page fault to IST3, and reject invalid handlers, selectors and IST indices.

Related contract: `docs/X86_64_GDT_TSS_IST_V1.md`.

## Evidence boundary

These requirements cover host-tested C11 contracts. Their tests do not prove successful boot on physical hardware, AP startup, user-mode isolation, external interrupt delivery, a complete scheduler, NVMe/network driver correctness, or a production kernel. Those claims require separate emulator and hardware evidence.


## Capability ledger requirements — v1

The native authority ledger SHALL satisfy these requirements before a resource operation is admitted:

1. Every active grant SHALL bind to a nonzero principal generation, resource type, object ID and object generation.
2. Rights, half-open address range, byte quota, operation quota and exclusive expiry SHALL be checked atomically.
3. Root issuance SHALL require the configured kernel-authority principal.
4. Delegation SHALL preserve resource identity and monotonically attenuate rights, range, quota and expiry. Child quota SHALL be escrowed from the parent's available quota; delegation SHALL consume one parent operation.
5. A capability handle SHALL include slot generation and authority epoch. Slot reuse SHALL advance generation; epoch advance SHALL invalidate all prior handles and tickets.
6. Admission SHALL require the exact next sequence number and SHALL reserve byte/operation quota before the external effect.
7. Commit SHALL consume actual bytes and refund unused bytes. Abort SHALL restore reserved bytes and the reserved operation.
8. Revocation SHALL invalidate descendants and pending tickets. Unused quota MAY return only to a still-live parent in the same generation and epoch.
9. Expiry SHALL deny new admission. Reaping SHALL cancel pending tickets and invalidate the expired delegation subtree.
10. The native state tables SHALL be fixed-capacity and heap-free. A privileged integration SHALL prevent same-CPU interrupt re-entry while the lock is held; NMI handlers SHALL not call the ledger.
11. Raw ledger handles SHALL not cross into user mode. A syscall dispatcher SHALL resolve process-owned opaque handles and derive caller identity from the current kernel process object.
12. Predictive models SHALL never create, widen, restore or authorize a capability.

The C11 implementation and tests are in kernel/core/capability_ledger.c, kernel/core/capability_ledger.h and tests/test_capability_ledger.c. The Reaper policy mirror is dak/kernel/capabilities.rpr. This requirement set does not imply that the active Stage 1 path or hardware drivers already invoke the ledger.
