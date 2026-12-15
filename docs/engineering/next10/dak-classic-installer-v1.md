# NEXT-10 — DAK classic installer safety and workflow v1

**Task:** turn the classic text/graphical installation sequence into one auditable, fail-closed installer contract while preserving the current plan-only hardware boundary.  
**Branch:** `feat/dak-classic-installer-v1`  
**Baseline:** `main` at task start.  
**Status:** execution in progress.

## Outcome

Provide one installation workflow for the classic text mode and the Mora graphical mode. Both presentations consume the same ordered stages, target snapshot, partition-plan validation, explicit destructive confirmation, data-safety evidence, source-trust evidence and transaction transitions. Implement a host-testable C11 safety core and a Reaper policy contract. Do not add physical disk writes, format operations, boot-entry mutation or claims of a completed interactive installer.

## Known / Inferred / Unknown

### Known (repository evidence)
- `dak/system/installer.rpr` already validates a plan-only target, signed source record, A/B system layout and recovery partition.
- `dak/system/secure_install.rpr` describes a transaction whose durable journal, signature verification, media writes and boot-entry updates belong to native services.
- `dak/image_layout.py` is a dry-run planner and explicitly reports `write_performed: false`.
- `policy/specs/storage/vfs.rpr` recognizes FAT32, ext4 and NTFS names, but explicitly denies NTFS writes; filesystem names do not prove driver availability.
- The initramfs documentation says PID 1 / desktop execution is not yet implemented in the current kernel bring-up path.
- Root CMake uses strict C11 for its existing low-level contracts and supports CTest.
- The repository engineering agreement requires a meaningful C implementation anchor and regression tests for executable-source changes; Reaper owns OS policy and DAK owns OS-specific integration.

### Inferred
- The safest first implementation slice is host-side validation of disk identity, target/source separation, geometry, LBA partition ranges, typed erase confirmation, explicit data-safety evidence and workflow state transitions.
- Text and graphical interfaces should remain presentation adapters around the same policy and native validation contracts.
- A/B system slots plus recovery are the existing install-layout convention and should be retained.

### Unknown
- No verified DAK block-device write backend, journal-safe filesystem writer or installer boot-entry service was found in the inspected paths.
- No production TUI or Mora installer frontend is present in the inspected install paths.
- Controller compatibility depends on the actual detected controller and a qualified driver; changing BIOS IDE/AHCI mode cannot be prescribed generically.

## Frozen v1 decisions

- Treat the disk stable identifier as an opaque OS-provided identity token; do not expose raw serial numbers in logs or UI.
- Re-read and compare the complete target snapshot immediately before any future destructive backend action.
- Never select by enumeration index alone. Reject the current boot medium and the medium carrying the installer source.
- Removable targets require a separate explicit opt-in.
- Require an exact target-specific erase phrase, a reviewed layout and either a verified backup or independently verified empty-target evidence.
- Use 64-bit byte/LBA accounting and checked subtraction before range addition; allow at most 4096 partition descriptors in the bounded host-side validator.
- Require UEFI/BIOS layout parity with the selected boot mode, exact A/B system slots and one recovery partition; user data remains optional.
- Return `backend-not-ready` until block writes, a write-capable filesystem, durable recovery journal and boot-entry service are all qualified.
- The core only validates and returns policy decisions. It never opens block devices, formats filesystems, writes sectors or modifies firmware.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit existing installer, storage, initramfs, build and language ownership | Repository source paths and current maturity statements inspected | Missing historical docs; prioritize executable source and existing policy | High | Verified |
| 2 | Freeze v1 safety descriptors, limits and install phases | Decisions above; no on-disk ABI changes or raw I/O | Reject unsupported formats instead of inferring support | High | Verified |
| 3 | Implement C11 host safety core | Device snapshot, typed confirmation, checked LBA layout, commit gate and phase transitions compile cleanly | Keep all arithmetic overflow-safe and host-only | High | In progress |
| 4 | Add native regression tests and CMake/CTest wiring | Positive/negative cases for source disk, boot disk, removable target, stale identity, overflow, overlap and commit gating | No test may touch a real device | High | Predicted |
| 5 | Add Reaper workflow policy contract | Same phase graph, backup/consent gates, driver readiness and plan-only outcomes | Use existing grammar and tuple conventions | Medium | Predicted |
| 6 | Add Reaper policy conformance tests and CI execution | Tree-walk plus VM pass for positive and fail-closed cases | Pinned Reaper runtime may reveal grammar limitations | Medium | Predicted |
| 7 | Document paired text/graphical installer flows | Every user-visible step has matching verification and recovery/error state | Do not imply a shipped frontend | High | Predicted |
| 8 | Reconcile current installer policy and storage capability language | No unsupported NTFS/ext4 write claim; target identity and source separation are explicit | Preserve existing contract tuples unless additive extension is safe | High | Predicted |
| 9 | Run CMake build, focused CTest, Reaper checks and inspect complete diff | Exact commands/results recorded; no physical device tests | External submodule/runtime may be unavailable locally | Medium | Predicted |
| 10 | Refresh maturity notes and open a reviewable PR | Branch diff scoped, CI evidence truthful, no merge or hardware-write action | Leave draft if runtime or integration evidence is pending | High | Predicted |

## Safety / maturity boundary

A valid plan is not an installed system. Until the backend dependencies above are verified, the installer may enumerate, inspect, preview and explain; it must not mutate a physical disk. The first implementation does not alter the boot protocol, filesystem ABI, partition-table format or kernel storage ABI.


## Latest execution snapshot — 2026-12-15

- Implemented: C11 host safety API/core, native regression test source, Reaper installer policy, Reaper policy test, documentation, language task manifest and CI integration.
- Additional boundary coverage added after initial implementation: valid BIOS layout alongside UEFI, maximum descriptor-count rejection, and terminal/failure phase parity.
- Pull request: [#610](https://github.com/Ivan-VHS/DAK/pull/610), open as a draft.
- Latest relevant GitHub Actions runs are queued/pending for head `c01de8bf2b12c9cd7cdccc9de63aafde791b085a`; no passing build, test or runtime result is claimed yet.
- No physical disk, firmware boot entry or filesystem was modified.
