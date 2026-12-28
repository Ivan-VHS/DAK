# Engineering Standard 2027 — DAK repository adoption

**Product identity:** Duck OS.  
**Baseline:** [Ivan-VHS Engineering Standard 2027](https://github.com/Ivan-VHS/Reaper/blob/main/.github/ENGINEERING_STANDARD_2027.md), v1.0, 2026-12-28. This record supplements `AGENTS.md`, the OS architecture, boot/ABI contracts and the Reaper/Pytyliki language-fabric boundary.

## Repository-specific acceptance rules

1. Keep OS ownership here: boot, kernel, processes, memory, scheduling, syscalls, VFS, drivers, user space and system policy. Reaper supplies language/toolchain capabilities; Pytyliki supplies bounded native mechanisms. Neither may bypass Duck OS capability enforcement.
2. Keep freestanding kernel targets separate from hosted tools and services. Reject accidental hosted-library dependencies in kernel builds.
3. Preserve boot protocol, ELF layout, DABI64/driver ABI, syscall contracts, memory-map structures and on-disk/package formats through versioned changes.
4. Validate every untrusted boundary: bootloader data, memory maps, ELF/program headers, archive entries, package manifests, IPC and driver descriptors. Check integer overflow before every size/offset/alignment calculation.
5. Bound memory, queue depth, process count, file size, recursion, CPU time and device operations. Define failure and recovery states for allocation failure and partial initialization.
6. Qualify features on explicit emulator and hardware profiles. A successful host build, ISO generation or single QEMU smoke test proves only that tested profile and boot path.
7. Test memory management, COW, page faults, OOM, scheduler transitions, SMP synchronization, syscall validation and VFS error handling independently before end-to-end boot claims.
8. Keep privileged hardware writes behind capability checks and explicit authorization; do not let inspection tools change host devices, firmware or mounts.

## Existing verification and first improvements

- Recursive tree snapshot: **6,638 entries**; **187** workflow definitions.
- Main CI has extensive path exclusions that appear paired with dedicated workflows. Verify every excluded path has exactly one owning workflow and that all relevant PR changes trigger a required check.
- Consolidate duplicated build matrices only after preserving boot-image, ABI, native and subsystem-specific coverage.
- Add reproducible image hashes and QEMU evidence tied to exact source SHA and machine profile; keep host-test, emulator-test and physical-hardware-test labels distinct.

## GitHub protection gap observed

The active API-visible main ruleset contains only a branch-deletion prohibition. It does not itself declare PR requirements, required status checks or a non-fast-forward prohibition. Classic branch protection could not be read by the connected integration (HTTP 403), so separate protection remains unverified.

**Required settings follow-up:** require PR-based changes, force-push prevention, and selected checks for boot/ABI/native CI that actually run on relevant changes. Keep hardware-only qualification as an explicit release gate rather than a permanently required check that cannot run on GitHub-hosted runners.
