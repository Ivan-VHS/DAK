# NEXT-10 — Duck first DABI64 process hardening

Task: `duck-ring3-first-process-hardening-v1`  
Repository: `Ivan-VHS/DAK`  
Branch: `feat/duck-ring3-dabi64-first-process-20261219`  
Pull request: [#681 — first DABI64 Ring 3 process](https://github.com/Ivan-VHS/DAK/pull/681)

## Known, inferred and unknown

**Known:** PR #681 adds an embedded ELF64 smoke payload, per-process four-level address-space support, a DABI64 interrupt entry and a one-shot Ring 3 process. The bootstrap contract explicitly limits this to a single BSP and two syscalls; it is not yet a scheduler, service runtime or Mora-launched session.

**Known from CI evidence:** an earlier exact-head CI run failed CMake configuration because the branch declared `dak-boot-iso` twice. The native freestanding kernel link also failed with an undefined `memcpy` from the security foundation object.

**Verified locally for this change:** the C11 memory primitives pass strict host tests and ASan/UBSan; the freestanding object has no undefined symbols and exports `memcpy`, `memmove`, `memset` and `memcmp`.

**Inferred:** providing a freestanding memory runtime and removing the duplicate target should clear the two observed blockers, but only the updated exact-head CI run can establish that.

**Unknown:** whether the whole native kernel now links, whether the embedded process reaches CPL3, and whether both BIOS and UEFI QEMU paths emit the user write/exit markers without a fault.

## Ten-step rolling horizon

| # | Stage | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Remove the duplicate boot target | The platform-gated Linux target already defines the compatibility alias. | Exactly one `dak-boot-iso` declaration remains; Linux CMake configure succeeds. | Keep the canonical `dakos-boot-iso` target and its alias unchanged. | High | Implemented; exact-head CI pending |
| 2 | Add a freestanding byte runtime | The no-CRT kernel currently lacks memory symbols used by security code. | C11 implementation supplies byte copy, overlap-safe move, fill and compare plus standard shims in the freestanding build. | Volatile accesses prevent compiler loop-to-libcall recursion. | High | Implemented |
| 3 | Add regression coverage | Memory primitives are kernel-wide runtime dependencies. | CTest checks copy, both overlap directions, fill, comparison order and zero-length behavior. | Keep host tests on prefixed symbols to avoid replacing the host CRT. | High | Implemented; exact-head CI pending |
| 4 | Re-run configure, contract tests and native kernel link | Prove both observed build failures are gone. | Root CMake configure, full CTest and `make -C native/kernel clean all` pass on the exact PR head. | If another undefined runtime symbol appears, add only a needed, tested primitive. | High | Ready |
| 5 | Qualify the first process in BIOS and UEFI | Linking is not proof of user-mode execution. | Both QEMU modes report the kernel audit markers, `DUCK_DABI64_RING3_OK` and clean `process.exit(0)`; no panic/triple fault. | Preserve serial logs and exact image/toolchain hashes. | Medium | Predicted |
| 6 | Make process exit and faults lifecycle-safe | Current smoke launcher is one-shot and BSP-only. | Exit status, process generation, user-copy faults and cleanup are validated with bounded frame reclamation tests. | Do not reuse a PID or address-space root while stale handles exist. | Medium | Predicted |
| 7 | Implement timer-driven scheduling and context ownership | A boot-launched process is not a general userland. | Timer interrupt, saved register frame, CR3/TSS stack switch and at least two runnable isolated processes pass QEMU tests. | Start with single-core cooperative/preemptive scheduling before SMP. | Low | Predicted |
| 8 | Add interrupt-controller, AP and SMP memory safety | Multi-core support depends on stable per-CPU state and address-space lifecycle. | AP startup, per-CPU GDT/TSS, interrupt routing and acknowledged TLB shootdowns pass multicore QEMU tests. | Keep SMP disabled until remote invalidation and locking are proven. | Low | Predicted |
| 9 | Deliver storage, VFS, init and service supervision | Daily use needs persistent files and restartable system services. | Read-only boot filesystem, block I/O, bounded IPC, init/service restart and package transaction tests pass. | Begin with a read-only initramfs and a virtio block device; add writes only with journal/recovery. | Low | Predicted |
| 10 | Bring up the native Mora session and release path | A complete product needs display/input services, install, upgrade and recovery. | Native compositor/input, Mora-launched verified apps, install/rollback and repeatable hardware matrix qualify a versioned ISO. | Host Mora/browser preview remains explicitly separate from the kernel session until this gate passes. | Low | Predicted |

## Verification truth

- **Passed locally:** strict C11 host contract tests; ASan/UBSan run; freestanding object symbol check (`nm -u` empty and all four standard memory symbols defined).
- **Pending:** exact-head CMake configure, repository CTest, native kernel link, BIOS/UEFI QEMU user-mode markers and all repository CI jobs.
- **Not claimed:** production readiness, preemptive scheduling, SMP, VFS, device drivers, a kernel-owned compositor, installation or physical-hardware qualification.
