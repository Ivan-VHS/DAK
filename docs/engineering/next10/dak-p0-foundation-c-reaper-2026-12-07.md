# DAK P0 foundation and native C/Reaper delivery — NEXT-10

**Branch:** `feat/dak-p0-foundation-c-reaper-20261207`  
**Baseline:** `2f6515bca3fe9b358cce350d3b61951826ddd366`  
**User outcome:** implement the DAK audit remediation and staged system foundations using DAK-owned C for native mechanisms and Reaper for OS policy/contracts; submit reviewable changes to GitHub.

## Outcome and boundaries

- Keep kernel, privileged ABI, resource enforcement and freestanding mechanisms in DAK-owned C.
- Keep portable OS policy and deterministic system contracts in DAK-owned Reaper `.rpr` modules.
- Keep DAK as owner of its OS source; do not move DAK code into the Reaper compiler/toolchain repository.
- Do not describe policy contracts or host tests as kernel enforcement.
- Do not write directly to `main`, publish a release, or claim physical-hardware qualification.
- Preserve the user's existing repository naming and ownership boundaries.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency / rationale | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Recover CI baseline: repair schema/catalog drift, stale paths, DABI64 C API/test mismatch, structural validator mismatch and build integration | Latest main has multiple reproducible red checks; new kernel work must start on a buildable base | Relevant schema/structure/Reaper/CMake workflows pass on exact branch head | Several failures may be unrelated; split follow-up fixes and retain exact evidence | High | In progress — fixes committed; final branch CI evidence pending |
| 2 | Reconcile DAK build graph and boot graph; make actual freestanding object list explicit and testable | CI recovery and inspection of boot scripts/CMake | No unreferenced kernel objects silently presented as booted; build manifest/test matches actual link graph | Legacy parallel kernel paths may conflict; quarantine rather than merge unverified path | High | Predicted |
| 3 | Capability enforcement seam: connect Capability Ledger with process/handle/syscall ownership in native C | Stage 2 boot/build graph and existing C ledger | Generation-bound grants are checked at every privileged object operation; C positive/negative/stale-generation tests | Existing scheduler/process code may not yet run in current Stage 1 image | Medium | Partial — C ledger and Reaper parity gate wired; process/syscall callsites pending |
| 4 | Memory foundation: reusable frame lifecycle, checked page-table ownership, W^X and isolation contracts | Stages 2–3; paging callbacks and current allocator | Allocate/map/protect/unmap/free tests, overflow and reserved-region rejection, QEMU mapping/fault evidence where safe | No SMP/TLB shootdown or per-process address spaces yet; explicitly gate them | Medium | Predicted |
| 5 | DABI64/process execution boundary: syscall table, userspace pointer validation, process/thread lifecycle and context-switch integration | Stage 4 memory and stage 3 capability checks | ABI conformance tests, privilege-boundary tests and QEMU user-mode smoke test | Existing process/syscall code may be disconnected or unsafe; integrate incrementally | Medium | Predicted |
| 6 | Kernel-enforced bounded IPC and service messaging | Stages 3–5; existing Reaper IPC policy | C queue/handle/capability tests for bounds, cancellation, ownership and backpressure; Reaper tree-walk/VM parity | Zero-copy lifetime and cross-process mappings require stable VM first | Medium | Predicted |
| 7 | Persistent storage and VFS: block-device contract, mount model, crash-safe metadata and recovery | Stages 3–6; existing VFS policies | Deterministic host/emulator block tests, malformed filesystem rejection, interruption/replay vectors | Device and journal durability not yet available; begin with read-only supported format | Medium | Predicted |
| 8 | Drivers and network core: PCI/ACPI discovery, capability-scoped driver lifecycle, DMA/IOMMU policy, basic virtual NIC/network path | Memory, IPC and storage contracts stabilize | QEMU virtio discovery/IO tests, resource conflict, DMA isolation and packet-path tests | Hardware-specific drivers require separate qualification | Low | Predicted |
| 9 | System environment: native Service Manager, Mora session integration and opt-in AETHER-PULSE adapters | Process, IPC, VFS, drivers/network foundations | QEMU service graph/session smoke; AETHER-PULSE permission/lifecycle/privacy tests | Qt host shell is not the native compositor; maintain explicit maturity labels | Medium | Predicted |
| 10 | System lifecycle: complete AUR trusted verifier, durable WAL, slot writer/boot-control adapter, health-gated update and rollback | Stable boot chain, filesystem, service manager and recovery image | QEMU BIOS/UEFI A/B power-loss, anti-rollback, corrupted slot and failed-boot recovery tests | AUR C11 core alone is not a production updater; never arm a slot without durable evidence | Medium | Predicted |

## Known / Inferred / Unknown

### Known
- The repository is `Ivan-VHS/DAK`; main at baseline commit above.
- The boot image is built from an explicit freestanding C/assembly source graph in `boot/build-iso.sh`.
- The current Stage 1 path validates Limine handoff/Boot Info, initializes early memory support and halts; it is not a complete process/service OS.
- DAK has a native C11 Capability Ledger with fixed-capacity reservations/quotas and an AUR update transaction core; the current feature branch wires the ledger into the root CMake/CTest graph and adds a Reaper parity contract/test on both engines.
- The Reaper parity test is a policy mirror only; no syscall/process callsite or freestanding boot enforcement is claimed.
- Baseline CI failures included catalog schema drift, stale Reaper paths, current DABI64 compile/API mismatches, capability-profile evidence paths, and a validator looking for the wrong canonical source directory. These areas now have branch fixes; current head workflows are still running/queued.
- AUR's trust, WAL, slot-write and boot-control callbacks are still platform seams.

### Inferred
- Several CI failures are repository migration drift: path roots and file schemas are out of sync after the DAK-owned source layout changed.
- Some native C files exist outside the freestanding image link graph; their existence alone is not proof of execution.
- First value is to make source/build/evidence graphs agree before advancing kernel features.

### Unknown
- Whether all repaired CI gates pass together on the exact final branch head; queued Actions runs must complete before claiming a green baseline.
- Whether the security scanner now reports no blocking findings after directory-entry and source-NUL fixes; review-level findings still need human assessment.
- Whether the quarantined legacy DABI64 interpreter source can be migrated cleanly to the current ABI without changing semantics; it is excluded from the active build/test graph for now.
- Which existing kernel process, VM, VFS and scheduler modules are safe to integrate into the Stage 1 image.
- Which physical hardware and firmware configurations can be qualified; no hardware lab evidence is available here.

## Execution log

- 2026-12-07: inspected repository ownership, `AGENTS.md`, NEXT-10 policy, README, implementation status, architecture/core/system-service docs, build scripts, key C files, Reaper contracts, CI definitions and failed GitHub Actions logs.
- 2026-12-07: created this isolated implementation branch from main. No source change has been made to main.
- 2026-12-07: fixed catalog/schema drift, capability-profile and backend-evidence paths, and canonical repository-structure validation.
- 2026-12-07: repaired the current Reaper DABI64 backend header/type boundary; quarantined the obsolete interpreter/test path rather than compiling it against mismatched legacy APIs; fixed the stale desktop operation enum and AUR test NUL terminator.
- 2026-12-07: repaired stale Reaper workflow roots and added a C11 capability-ledger library/test to root CMake/CTest without falsely linking it into Stage 1.
- 2026-12-07: added `policy/specs/security/capability_ledger.rpr` and `policy/tests/capability_ledger_tests.rpr`; `reaper-contracts.yml` checks tree-walk and VM parity.
- 2026-12-07: fixed Beelzebul gitlink-directory handling and removed a literal NUL byte from the existing Go source regex. Regressions covered by an existing scanner test.
- 2026-12-07: latest observed branch head at forecast refresh: `625243b64dcaf74a0682309e622257e0582cbf44` (26 commits ahead, 0 behind main). GitHub Actions for that exact head were still queued; do not report all gates as passed.
- Stage 1 remains in progress pending exact-head CI; stage 3 has a reusable policy/native core but still needs process/syscall integration. Reforecast after CI results.
