# NEXT-10 — Reaper-first DAK language migration

**Task:** `reaper-primary-language-migration-v1`  
**Repository:** `Ivan-VHS/DAK`  
**Snapshot:** 11 December 2026  
**Target outcome:** Reaper becomes the source language for DAK-owned policy and application logic while native mechanisms, boot boundaries and host adapters remain behind explicit contracts.

## Known / Inferred / Unknown

- **Known:** the inspected Git tree contains 3,295 blobs, including 234 `.rpr`, 523 `.py`, 236 `.c`, 64 `.cpp`, 57 `.mjs`, 9 `.go`, 6 `.java` and 4 `.swift` files. These are extension counts, not semantic ownership.
- **Known:** `AGENTS.md`, `.vhs/language-profile.v1.json` and the Reaper migration audit require incremental copy/adapt/integrate/verify work, preserving ABI and compatibility code until parity.
- **Known:** the compiler/reference runtime is Reaper-owned; its checked-in DAK runner currently depends on Python. C and assembly still own actual boot/interrupt and hardware-facing mechanisms; Pytyliki remains the planned specialist native layer.
- **Known:** this first tranche adds a deterministic Reaper image-layout policy, an independently tested C11 arithmetic boundary, CMake/CTest wiring and reference+VM CI invocations.
- **Inferred:** pure policy and bounded host-side validation are the lowest-risk next migration candidates.
- **Unknown:** whether every first-party Reaper test passes on the current pinned toolchain and whether all Python behaviors can be reproduced without runtime/host-library changes. CI is the acceptance source for that evidence.

## Rolling forecast

### 1. Establish ownership and language inventory
- **Reason / dependency:** required before selecting source to port; prevents confusing file extensions with language ownership.
- **Evidence gate:** inspect tree, `AGENTS.md`, language profile, ownership audit and build/CI boundaries.
- **Risk / contingency:** large mixed tree; classify by subsystem and ownership, not extension alone.
- **Confidence:** High. **Status:** Verified.

### 2. Implement Reaper image-layout policy
- **Reason / dependency:** first bounded policy candidate with no device or filesystem side effects.
- **Evidence gate:** `dak/system/image_layout.rpr` checks partition limits, names, sectors, alignment, duplicate identifiers, overflow, non-overlap and dry-run claims.
- **Risk / contingency:** mismatch in language semantics; run the same fixtures through reference and VM, revise before promotion.
- **Confidence:** High. **Status:** Implemented; CI verification pending.

### 3. Add a real native arithmetic boundary
- **Reason / dependency:** DAK's implementation-anchor rule requires meaningful C behavior for executable-source work.
- **Evidence gate:** C11 checked alignment/range API plus negative tests for bad alignment, sector size, zero length, overflow, limit and unchanged outputs on failure.
- **Risk / contingency:** do not use it as permission for image writes; keep it calculation-only.
- **Confidence:** High. **Status:** Verified locally with strict GCC warnings and the regression executable.

### 4. Integrate native boundary into CMake/CTest
- **Reason / dependency:** local C tests must be part of the repository's normal native test graph.
- **Evidence gate:** configure/build and CTest target `dak-image-layout-native-contracts`.
- **Risk / contingency:** compiler-specific warning behavior; retain C11 and MSVC/GCC-Clang option branches.
- **Confidence:** High. **Status:** Implemented; clean repository build pending.

### 5. Execute Reaper contracts in CI
- **Reason / dependency:** parser and runtime behavior cannot be inferred from static source review.
- **Evidence gate:** CI checks the module and executes its suite using both the reference engine and VM.
- **Risk / contingency:** parser/import/runtime difference; treat any failure as a blocker and repair the source or fixture.
- **Confidence:** Medium. **Status:** Workflow configured; run pending.

### 6. Prove differential parity with the existing Python planner
- **Reason / dependency:** only after Reaper passes both engines; needed before switching callers or retiring Python.
- **Evidence gate:** shared positive/negative fixture corpus compares schema, fields, integer bounds and error classes across Python and Reaper.
- **Risk / contingency:** Python accepts dict descriptors while the canonical Reaper API uses normalized list descriptors; add an explicit adapter contract rather than silently changing inputs.
- **Confidence:** Medium. **Status:** Predicted.

### 7. Route the host CLI through a narrow Reaper adapter
- **Reason / dependency:** follows parity; keeps CLI argument parsing and file access outside pure Reaper policy.
- **Evidence gate:** subprocess or stable runtime API adapter with fixed executable arguments, bounded input/output/time, no shell interpolation and exact JSON output tests.
- **Risk / contingency:** the current reference runner depends on Python and native AOT coverage is incomplete; do not imply freestanding execution.
- **Confidence:** Medium. **Status:** Blocked on stage 6 and a stable serialization/runner contract.

### 8. Migrate another pure, bounded DAK policy module
- **Reason / dependency:** validate that the pattern generalizes beyond image layout.
- **Evidence gate:** choose one owner-confirmed module, add Reaper implementation, dual-engine tests and C/native boundary only where required.
- **Risk / contingency:** avoid broad data-service modules with hidden I/O or crypto dependencies.
- **Confidence:** Medium. **Status:** Predicted.

### 9. Introduce explicit service, storage and capability adapters
- **Reason / dependency:** needed before moving Python SQLite services, process orchestration or host integrations.
- **Evidence gate:** versioned schemas, capability checks, bounded I/O adapters, failure semantics and negative tests; Reaper may request, not bypass, native enforcement.
- **Risk / contingency:** storage transactions and OS privileges cannot be simulated as production parity; keep native owner and inspect-only mode until qualified.
- **Confidence:** Low. **Status:** Predicted.

### 10. Retire legacy implementations only after end-to-end qualification
- **Reason / dependency:** final stage after all required replacements and callers are migrated.
- **Evidence gate:** differential, integration, ABI, QEMU/target, security, recovery, reproducible-build and rollback evidence plus reviewed deprecation.
- **Risk / contingency:** no blanket deletion; retain a justified compatibility/native boundary where parity is not achievable.
- **Confidence:** Low. **Status:** Blocked on stages 6–9 and target evidence.

## Current execution result

- Reaper policy and tests: added; not yet verified by the remote CI run.
- C11 alignment/range helper: strict local GCC build and regression executable passed.
- Build/CI registration and migration documentation: added in this tranche.
- Python planner and CLI: intentionally retained; no parity adapter yet.
- Kernel, driver, boot, web shell, native desktop and third-party application code: not globally converted by this tranche.
