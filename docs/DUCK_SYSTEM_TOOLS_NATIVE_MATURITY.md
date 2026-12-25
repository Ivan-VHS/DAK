# Duck System Tools 3 — native maturity evidence

## Current scope

The canonical catalogue now contains exactly three unique Reaper programs: `DKSYS-0018`, `DKSYS-0083` and `DKSYS-0215`. The old 563-entry catalogue is removed from the active source paths.

## Three retained providers

| Program | Native implementation and test | Boundary |
|---|---|---|
| Boot initramfs verify | `initramfs_validate()`; native kernel build and native CPIO test | Reaper checks a copied native result; DABI64 dispatch is not connected |
| Physical frame accounting | `DAK_frame_allocator_accounting_valid()`; C11 allocator and CTest | Reaper checks a copied counter snapshot; allocator is not exposed through a live system call |
| Firewall rules verify | `dak_net_firewall_validate()`; C11 firewall and CTest | Reaper checks a copied rules snapshot; no live NIC datapath or DABI64 handler |

## Maturity and execution

All three Reaper records remain `policy-catalogued` and `native-adapter-required`. Reaper enforces capabilities, request IDs, sequence numbers, argument budgets, and structural validity of the bounded native result snapshots.

The dispatcher still reports 0 live DABI64 handlers. The C11 provider/test targets are evidence of native implementation, not proof that Mora can invoke those functions in a booted Duck session. The initramfs validator is linked into the current boot kernel, but its DKSYS operation is not registered as a system call.

Mora exposes exactly three entries for discovery and evidence. It never invokes the host shell or substitutes browser JavaScript for kernel execution.

## Promotion requirements

A program can become callable only after a kernel-owned DABI64 handler copies the native result into a bounded ABI structure, derives caller identity and capabilities from kernel state, repeats the authority check, journals the operation, and passes positive, negative and boundary tests. QEMU and hardware qualification remain required where appropriate.
