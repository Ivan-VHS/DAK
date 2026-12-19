# DAK Reproducible Build Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Restore DAK's reproducible build path from repository contracts through native/host tests, ISO assembly, QEMU boot evidence and installer-package verification.

**Architecture:** Repair contracts at their canonical source paths instead of restoring obsolete directories. Correct test fixtures where they contradict documented semantics; change implementation only when a current failing test and source trace prove a defect. Keep the release pipeline pinned, deterministic and fail-closed; do not publish or replace a public release from this repair branch.

**Tech Stack:** C11/C17, CMake/CTest, Node.js test runner, Python 3, Reaper policy sources, Git submodules, Limine BIOS/UEFI image builder, QEMU, GitHub Actions.

**Spec:** `AGENTS.md`, `NEXT10_DEVELOPMENT_FORECAST.md`, `docs/CONTINUITY_DOCTRINE_V1.md`, `docs/REPOSITORY_STRUCTURE_PROFILE.md`, `docs/PROCESSOR_CONTROL_PLANE.md`, `boot/build-release-iso.sh`, `boot/test-qemu.sh`.

## Global Constraints

- Do not write to `main`; work on `chatgpt/agent/dak-reproducible-build-20261219` and submit a draft PR.
- Preserve boot protocol, ABI, syscall, manifest, package and serialized-data formats.
- Keep DAK as OS owner; Reaper owns policy/toolchain; Pytyliki owns qualified native mechanisms.
- Preserve native standards; use a meaningful C implementation anchor for executable-source changes.
- Every fix needs a regression test and a current CI result; stale, missing, queued, skipped or cancelled checks are not green.
- Do not modify secrets, credentials, branch protection or security permissions.
- Do not publish a GitHub Release or overwrite existing installer assets until the PR is reviewed and the exact boot/package gates pass.
- QEMU boot evidence applies only to the tested BIOS/UEFI profiles and Stage 1 path; do not overstate whole-OS or hardware readiness.

## Review Focus

- Windows checkout filters and CRLF conversion must not make patch provenance checks reject valid base files.
- Windows drive-letter paths must be escaped before embedding in Reaper string literals.
- Scheduler ordering must preserve deadline precedence and round-robin only within equal scheduling classes.
- ISO payload and checksum generation must remain deterministic and reject missing or unexpected binaries.
- BIOS and UEFI tests must prove the boot marker and failure markers, not merely accept a QEMU timeout.
- Federation pins must match the peer revisions actually checked out.
- Manifest validation must keep strict bounded strings, digest length and version/sequence constraints.
- Browser-shell paths must resolve to the canonical `ecosystem/mora/` implementation, not an obsolete root-level tree.
- The repository layout and traceability registry must refer to real, maintained source paths and actual test symbols.
- A skipped toolchain, absent firmware, queued runner or unavailable submodule remains an explicit blocker rather than a pass.

---

### Task 1: Establish evidence baseline and repair task records

**Files:**
- Create: `docs/engineering/next10/dak-reproducible-build.md`
- Create: `.vhs/tasks/dak-reproducible-build-20261219.json`
- Create: `docs/superpowers/plans/2026-12-19-dak-reproducible-build.md`

- [ ] Record exact current main SHA, branch base SHA, relevant run IDs and the known/inferred/unknown evidence.
- [ ] Record selected languages and ownership rationale in the task manifest.
- [ ] Confirm the existing remote repair branch still points at the intended base.

### Task 2: Restore repository layout and taxonomy source contracts

**Files:**
- Modify: `.architecture/repository-layout.v1.json`
- Modify: `tools/validate_software_taxonomy.mjs` only after identifying the real canonical Reaper source.
- Test: `tests/repository-layout.test.mjs`, `tests/software-taxonomy.test.mjs`

- [ ] Update stale path declarations to the canonical paths recorded by the repository structure profile.
- [ ] Add/adjust validator regression coverage for the corrected canonical path.
- [ ] Run the two focused Node test files in CI and confirm the validators pass.

### Task 3: Repair traceability evidence and CTest fixture contradictions

**Files:**
- Modify: `evidence/requirements.v1.json`
- Modify: `tests/test_game_engine.c`
- Modify: `native/processor_control/tests/test_processor_control.c`
- Test: `tests/traceability.test.mjs`, native CTest targets

- [ ] Replace stale frame-allocator test symbols with existing tests that prove the requirement.
- [ ] Link every existing allocator regression test to an appropriate requirement.
- [ ] Correct the game input timestamp test to expect the API's stable stale-sequence error.
- [ ] Make the scheduler round-robin fixture's deadline class equal while retaining a separate deadline-priority assertion.

### Task 4: Repair Mora browser-shell references

**Files:**
- Modify: only tests/scripts proven to reference moved Mora web files under `mora/`.
- Canonical source: `ecosystem/mora/`
- Test: all affected `tests/mora-*.test.mjs` and `npm test`

- [ ] Inventory every stale root-relative Mora reference.
- [ ] Update only paths whose canonical target exists in `ecosystem/mora/`; leave the native `mora/` catalogue and hardware inspector unchanged.
- [ ] Resolve the NEXUS expected path only if its registry and contract agree on the same canonical producer path.
- [ ] Run the exact affected tests, then the complete Node suite.

### Task 5: Repair Windows Reaper host-contract failures

**Files:**
- Modify: `projects/reaper/include/reaper/system.h` and/or `projects/reaper/tests/test_system.c` only to remove an obsolete magic operation count.
- Modify: `projects/reaper/tools/reaper_patch.py`, `projects/reaper/tests/test_patch_pipeline.py` for checkout-filter-safe base content verification.
- Modify: `projects/reaper/tests/test_native.py` for Windows-safe path literal encoding.
- Test: affected native C and Python test targets on Windows and Linux.

- [ ] Replace hardcoded operation count with the actual canonical registry invariant.
- [ ] Add a regression test for a CRLF checkout and verify patch provenance remains exact.
- [ ] Pass Windows filesystem paths through a Reaper string-literal encoder or normalized forward-slash path.
- [ ] Investigate the native-lowering heap corruption from fresh logs independently; do not mask it.

### Task 6: Resolve remaining CTest failures from fresh evidence

**Files:** only the source/test files implicated by refreshed current run logs.

- [ ] Re-run/fetch current exact SHA logs for cron validation and AUR manifest validation.
- [ ] If failure is reproducible on the repair commit, add a failing regression test before source changes.
- [ ] Keep validators fail-closed; do not weaken range, digest, clock or schema constraints to force green.
- [ ] Run the complete native CTest suite and record totals.

### Task 7: Restore cross-project federation reproducibility

**Files:** `.gitmodules`, `federation/repositories.v1.json`, federation tests or validator only if current evidence proves drift.

- [ ] Verify every submodule URL, gitlink SHA, license file and repository pin.
- [ ] Ensure the release build checks out the exact declared commits rather than floating peer main branches.
- [ ] Build independent host workbenches and run each project's prescribed tests.

### Task 8: Build ISO and validate BIOS/UEFI boot

**Files:** no release workflow changes unless a demonstrated workflow defect requires a reviewed change.

- [ ] Run the release builder from a clean workspace with locked toolchain and exact peer pins.
- [ ] Confirm the ISO exists, file type and size are plausible, checksums match and manifest records exact commits.
- [ ] Run BIOS QEMU and UEFI QEMU with the project script and available OVMF firmware.
- [ ] Preserve boot serial logs, QEMU version/profile and SHA256 evidence.

### Task 9: Verify installer packages and release payload

**Files:** package manifests/installer build code only when exact build or test evidence identifies a fault.

- [ ] Build all supported x86_64 host packages in a clean environment.
- [ ] Verify payload manifests, checksums, licenses, SBOM/provenance and absence of temporary build files.
- [ ] Test installer/package validation in a disposable, non-privileged environment; do not write to host disks or firmware.
- [ ] Keep publishing to a reviewed follow-up after all gates pass.

### Task 10: Repeat the same evidence-driven cycle for the remaining nine repos

**Scope:** Reaper, Pytyliki, VentuSample, OPlague, Kaskad, MEMENTO, SAM, Ynifed and Kungen.

- [ ] For each repo verify current main SHA, actual build/test workflows, site status, release contents, artifacts and declared platform matrix.
- [ ] Fix only confirmed failures in isolated branches; add regressions and run affected CI.
- [ ] Produce per-repo green evidence or record exact blockers; do not call absent checks green.
- [ ] Open draft PRs and defer public release/deployment until review.

## Completion Contract

DAK is reproducible only when the same pinned inputs yield the same declared image/package outputs; all release-critical tests are green; BIOS and UEFI QEMU smoke checks pass; artifact checksums and provenance verify; and installer validation passes. Any unavailable firmware, toolchain, runner, dependency or required review is an explicit blocker. The other nine projects are reported individually against their own declared build and release matrix.
