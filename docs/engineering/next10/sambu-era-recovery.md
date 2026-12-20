# SAMBU-era recovery — NEXT-10 forecast

**Last refreshed:** 2026-12-20  
**Task:** Recover the SAMBU-era project family into the current Ivan-VHS portfolio without inventing missing source or duplicating subsystem ownership.  
**Current outcome:** SAMBU's internal workbench home is restored; two source-level adoption slices are on specialist review branches. Exact-head CI is pending.

## Known / Inferred / Unknown

- **Known:** The connected account exposes ten current repositories. The merged DAK governance PR [#77](https://github.com/Ivan-VHS/DAK/pull/77) records SAMBU as an internal workstream, not a separate federation repository. The current DAK recovery register contains 39 unique work items. The original SAMBU source tree is not present in the accessible current DAK tree.
- **Known:** Pytyliki #665 and VentuSample #500 are open review branches. They contain source edits described below; their exact-head workflows were queued/pending at the last inspection.
- **Inferred:** `workbench/experimental-lab` is the intended home for SAMBU's recovered coordination/inventory role, not a replacement product or a new OS.
- **Unknown:** The exact internal SAMBU feature set and original source artifacts; the full contents of the former CO, Fragile-Baby, Luci, Hellduck and 9circ work; item-level definitions for O7–O14 and V7–V14.

## Rolling ten-stage horizon

### 1. Recover the historical boundary and canonical owners
- **Status:** Verified
- **Outcome:** establish whether SAMBU was a repository or an internal workstream; inventory the ten current owners and the 39 legacy work items.
- **Reason / dependency:** prerequisite for safe source placement.
- **Evidence / acceptance:** merged DAK PR #77; `ecosystem/legacy-work-register.v1.json`; `docs/LEGACY_WORK_RECOVERY_AND_INTEGRATION_V1.md`; repository-name searches.
- **Risk / contingency:** a deleted/private historical repository cannot be inferred from current account visibility; keep source fidelity marked unknown.
- **Confidence:** High.

### 2. Restore the SAMBU internal workbench home
- **Status:** Verified
- **Outcome:** create `workbench/experimental-lab/` with a README and versioned manifest that points to the canonical register and specialist owners.
- **Reason / dependency:** gives the recovered workstream a stable DAK home without creating a false separate repository.
- **Evidence / acceptance:** `workbench/experimental-lab/README.md`, `manifest.v1.json`, root README and docs-index links; manifest parses as JSON.
- **Risk / contingency:** the historical implementation is unavailable; label this as a scaffold, not a clone.
- **Confidence:** High.

### 3. Move C11 signal-analysis ownership to VentuSample
- **Status:** In progress — source port committed on review branches; CI not yet complete
- **Outcome:** transfer the analysis ABI, numeric genre-profile code, tests and specifications to VentuSample; remove the duplicate Pytyliki module and retired audio GUI.
- **Reason / dependency:** enforce the portfolio's single audio/DSP owner.
- **Evidence / acceptance:** [VentuSample #500](https://github.com/Ivan-VHS/VentuSample/pull/500), [Pytyliki #665](https://github.com/Ivan-VHS/Pytyliki/pull/665), `src/analysis/`, focused CTests and CMake target.
- **Risk / contingency:** Windows/Linux compiler or test failures; keep both PRs open and repair exact-head CI before merging.
- **Confidence:** Medium until workflows pass.

### 4. Implement the first bounded ToolNG/Kloz utility
- **Status:** In progress — source, tests and build registration added; CI pending
- **Outcome:** ship a read-only C11 streaming `hex-diff` CLI with capped output and EOF-aware reporting.
- **Reason / dependency:** turn one candidate from the 96-name historical catalogue into an actual tested module.
- **Evidence / acceptance:** Pytyliki `src/hex_diff.*`, `tests/test_hex_diff.c`, `docs/HEX_DIFF.md`, CMake target `pytyliki-hex-diff`, CTest `pytyliki-hex-diff-readonly`, catalogue status `accepted/partial`.
- **Risk / contingency:** short-read, large-file, platform and C runtime edge cases; add regressions and keep status partial until exact-head CI passes.
- **Confidence:** Medium.

### 5. Complete exact-head CI and specialist review for the source ports
- **Status:** Blocked — latest DAK/VentuSample workflows report action_required; Pytyliki C11/Desktop/README parity are queued, and Beelzebul failed on a 231-finding repository-wide report (risk score 90).
- **Outcome:** obtain passing C11/native and repository quality workflows, repair failures, then review both diffs before any merge.
- **Reason / dependency:** gates stages 3 and 4.
- **Evidence / acceptance:** all required checks completed successfully for the current PR head SHAs; reviewer approval; no branch-protection bypass. Current PR heads: DAK #719 `e49a0e1206e5873cce345b85e20b6d94bea6f8bc`; Pytyliki #665 `8e49777531589db05579cc90b48e2a781b237b89`; VentuSample #500 `005063cd065dca48df49bc4c82ae92122801bddd`.
- **Risk / contingency:** DAK and VentuSample runs require GitHub action approval; Pytyliki's Beelzebul gate remains failed and the older all-command CLI has unrelated API drift. Re-fetch head SHA after every push and rerun the relevant workflow set.
- **Confidence:** Medium.

### 6. Reconcile ReaperCripple and R7–R14 with current Reaper source
- **Status:** Partial / review proposed
- **Outcome:** preserve stable diagnostics, quick fixes, IDE/LSP/DAP and native C17 boundaries while reconciling every R7–R14 stage against real source.
- **Reason / dependency:** Reaper is the canonical language/compiler owner.
- **Evidence / acceptance:** [Reaper #990](https://github.com/Ivan-VHS/Reaper/pull/990); diagnostic catalogue and tests, including stable `RPR-E0013` references.
- **Risk / contingency:** roadmap-only items may be mistaken for shipped features; keep item-level maturity separate.
- **Confidence:** Medium.

### 7. Reconcile NUN / NUNLauncher heritage with DAK kernel and boot source
- **Status:** Partial
- **Outcome:** map the 95-artifact Reaper OS heritage inventory to DAK destinations, then import only artifacts that pass provenance, license, ABI and native-test gates.
- **Reason / dependency:** DAK is the OS/platform owner; host tools must not be presented as kernel capability.
- **Evidence / acceptance:** `contracts/reaper-os-heritage-import.v1.json`, `docs/REAPER_OS_SOURCE_OWNERSHIP_AUDIT_V1.md`, boot/kernel tests and reviewable source commits.
- **Risk / contingency:** overlapping or stale source; retain exact lineage and do not replace current implementation wholesale.
- **Confidence:** Medium.

### 8. Reconcile OPlague O7–O14
- **Status:** Blocked by missing item-level historical definitions
- **Outcome:** compare each recoverable requirement with current read-only inventory, package and driver evidence.
- **Reason / dependency:** OPlague owns device/driver inspection; missing stage labels do not define behavior.
- **Evidence / acceptance:** [OPlague #534](https://github.com/Ivan-VHS/OPlague/pull/534), source paths, schema/tests, exact item-level specification.
- **Risk / contingency:** invented behavior or accidental privileged mutation; do not implement a stage until its effect and acceptance are explicit.
- **Confidence:** Low.

### 9. Complete VentuSample CineForge / Jungelist-Massive / V7–V14 recovery
- **Status:** Partial / some source exists; stage details incomplete
- **Outcome:** preserve CineForge's existing offline implementation, identify Jungelist-Massive source/catalogue provenance and define each V7–V14 increment before implementation.
- **Reason / dependency:** VentuSample is the sole audio/DSP/sample/plugin owner.
- **Evidence / acceptance:** [VentuSample #500](https://github.com/Ivan-VHS/VentuSample/pull/500), CineForge source, plugin registries, pack provenance and per-stage tests.
- **Risk / contingency:** plugin counts or stage labels may be mistaken for delivered implementations; keep inventories distinct from working processors.
- **Confidence:** Medium for CineForge; Low for undefined V7–V14.

### 10. Resolve remaining unknown SAMBU-era projects and close the portfolio migration
- **Status:** Blocked on source/specification recovery for unresolved items
- **Outcome:** recover CO internals, Fragile-Baby, Luci, Hellduck, 9circ and any missing SAMBU implementation details; reconcile all adoption PRs and update the 39-item register.
- **Reason / dependency:** faithful integration requires actual source, requirements, licensing and tests.
- **Evidence / acceptance:** source archives/repository URLs, provenance records, assigned canonical owners, code/test PRs and exact-head CI.
- **Risk / contingency:** ambiguous names and unavailable source; keep them explicitly unresolved instead of fabricating a subsystem.
- **Confidence:** Low.

## Execution notes

Stages 1 and 2 are verified from repository evidence. Stages 3 and 4 have source-level changes but remain unverified until exact-head CI finishes. Stage 5 is currently blocked by `action_required`, queued workflows and the Beelzebul gate failure; the README parity structure has been repaired in the latest Pytyliki branch but its workflow is queued. Stages 5–10 are not claimed complete. The next ready actions are to approve the requested DAK/VentuSample workflow runs, resolve the Pytyliki baseline security/legacy CLI failures without weakening gates, then continue the specialist source crosswalk in dependency order.
