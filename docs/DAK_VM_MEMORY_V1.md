# DAK VM Memory v1

## Scope

This is the bounded native memory-management core for the next x86-64 bring-up stage. It supplies a virtual-region registry, demand-page fault resolver, physical-frame reference tracking, copy-on-write clone and explicit out-of-memory reporting.

The implementation is C11. Architecture-specific page-table and direct-map work stays in dak_vm_x86_64_adapter.c; the generic VM core has no port I/O, privileged instruction or host-runtime dependency.

## Runtime model

- Region descriptors are page-aligned, half-open ranges. Overlap is rejected.
- Regions are private, shared or guard regions. Guard regions must have no access permissions.
- Writable+executable regions are rejected. User regions are constrained to the lower canonical user address window.
- A non-present fault in an admitted region allocates a zero-filled physical frame and maps it with the region's protection.
- A present write fault is accepted only for a private COW mapping. A frame with one owner is promoted in place; a shared frame is copied and the faulting mapping is replaced.
- Shared regions remain writable and shared after clone. Read-only private regions are shared read-only.
- Every physical frame is reference-counted. The final release returns the frame to the platform frame allocator.
- OOM, mapping-provider failure, unsupported/reserved-bit faults and permission violations are distinct status values. No fault is silently converted into a successful mapping.

## Provider contract

dak_vm_memory_ops owns physical page allocation, page release and one-page copying. The allocator callback must return a page-aligned, zero-filled physical page or fail without side effects.

dak_vm_space_ops owns page-table map, unmap, protect and replace operations for one address space. A failed map/replace must preserve the previous mapping. A successful unmap returns the exact physical page previously mapped.

Callbacks execute while the VM manager's lock is held. They must not re-enter the same VM manager. Platform adapters must provide their own page-table serialization and TLB invalidation.

## x86-64 adapter

The adapter connects the generic core to dakos_frame_allocator, the validated HHDM window and duckos_page_table_*. It converts VM protection bits to present/user/write/NX PTE flags and rejects operation when NX is unavailable. Its replace operation restores the old PTE if installation of the new PTE fails.

This first adapter is a BSP-only bring-up path. It does not provide remote TLB shootdown, APIC/IPI coordination, per-CPU page-table ownership or lock-free interrupt-context allocation. Those are scheduler/SMP gates, not capabilities implied by this module.

## Integration and maturity

The VM core and x86-64 adapter are registered in CMake and included in the freestanding Stage 1 object link. The host CTest covers lazy allocation, zero-fill, private COW copy, last-owner promotion, writable shared mappings, read-only/guard rejection, OOM accounting, reference release and transactional clone rollback.

The current exception dispatcher has not yet routed vector 14 into a per-process dak_vm_space; the active PID 1 smoke path still uses its existing eager ELF page mapping. Therefore this PR does not claim that the booted kernel already performs demand paging or fork-style process cloning. The next integration gate is to bind the VM space to the DABI64 process object, route validated page faults to this resolver, and prove demand/COW/OOM scenarios under BIOS and UEFI QEMU.

## Build and test

    cmake -S . -B build -DBUILD_TESTING=ON
    cmake --build build --target dak_vm_tests --parallel
    ctest --test-dir build -R dak-vm-demand-cow-oom --output-on-failure
