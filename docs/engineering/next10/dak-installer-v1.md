# DAK Installer — NEXT-10 execution forecast

**Task:** DAK Installer v1, shared text/graphical frontends and safe storage/installation core  
**Branch:** feat/dak-installer-v1  
**Baseline:** main at 22b4aed5569892f94d8127fdfcec6f6970e7fb00

| # | Stage / outcome | Reason and dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Repository and boot-boundary reconnaissance | Must reuse DAK boot, CMake, policy and test conventions | AGENTS, ARCHITECTURE, boot scripts, installer policy and C11 tests inspected | Repository metadata is not physical-hardware evidence | High | Verified |
| 2 | Installer API and safety invariants | Native modules need stable disk/source/layout/request contracts | Versioned C header, canonical Reaper policy import and invalid-identity fail-closed checks | Preserve current plan-only policy boundary | High | Verified |
| 3 | Storage inventory and GPT planner | Both frontends need consistent stable-ID inventory and deterministic layouts | Provider snapshot, duplicate-ID rejection, UEFI/BIOS layouts, overflow and overlap tests | Unknown device IDs remain unselectable | High | In progress |
| 4 | Transaction engine | Must order source verification, backup, write, verify, publish and rollback | Mock backend covers commit, pre-write abort, rollback and recovery-required paths | No physical writer exists in this slice | Medium | In progress |
| 5 | Shared text and graphical renderers | Avoid separate installation logic per interface | Same view model, text/framebuffer renderers and shared gated wizard transitions wired into canonical Reaper installer policy | Bare-metal input/session runtime is not present | Medium | In progress |
| 6 | Build, tests and review | Native artifacts must be integrated and independently buildable | Dedicated C11 library, TUI executable, CTest and strict-warning compile | Whole-repository build may have unrelated dependencies | High | Predicted |
| 7 | Live-installer boot profile | Current Stage 1 halts after early initialization | Signed initramfs handoff and QEMU BIOS/OVMF boot | Requires process, input and service lifecycle | Low | Blocked by platform maturity |
| 8 | Storage platform backend | Planner must connect to devices without ambient write authority | Read-only discovery, stable IDs, capability-scoped writes and GPT readback tests | No complete DAK block driver/VFS is present in Stage 1 | Low | Blocked by platform maturity |
| 9 | Filesystem and deployment backend | Partition plan must become a usable installed system | Format/mount, copy image, deploy boot files, verify and rollback | Filesystem and boot services are not production-ready | Low | Blocked by platform maturity |
| 10 | QEMU and hardware qualification | Only target-specific evidence can establish a bootable installer | BIOS/OVMF install run, failure injection, hashes and a support matrix | Physical hardware is unavailable in this execution | Low | Predicted |

## Known / Inferred / Unknown

**Known**
- DAK has an experimental x86_64 Limine/DuckBoot Stage 1.
- The current kernel validates boot information, initializes early memory and halts.
- Existing Reaper installer policy is plan-only; a privileged disk writer is absent.
- Root CMake builds C11 native contracts and host-testable libraries.

**Inferred**
- A common C11 view model can serve console and framebuffer adapters without
  duplicating installer policy.
- GPT with 1 MiB partition alignment is the appropriate first layout for the
  currently qualified x86_64 UEFI/BIOS boot path.

**Unknown**
- A production DAK block-device driver and stable hardware identity provider
  are not present in the inspected Stage 1 boot path.
- The final DAK filesystem and its formatter/mount interfaces are not selected
  by the current installer contracts.
- Bare-metal graphical input and user-space lifecycle are not available in
  Stage 1.

## Execution note

This forecast does not authorize destructive host-device operations. The
current implementation is mock-testable and read-only unless a separately
reviewed privileged platform backend is supplied.
