# SAMBU-era recovery — NEXT-10 forecast

**Last refreshed:** 2026-12-20  
**Task:** Recover the SAMBU-era project family into the current Ivan-VHS portfolio without inventing missing source or duplicating subsystem ownership.  
**Current outcome:** SAMBU's internal workbench and neutral recovery intake are restored. Pytyliki now has File Integrity and Memory Insights integrated in the desktop app; Reaper has bounded LSP quick fixes; OPlague and CRATE Studio have source-backed stage maps. All changes remain in specialist review branches and exact-head CI is pending.

## Known / Inferred / Unknown

- **Known:** The connected account exposes ten current repositories. The merged DAK governance PR [#77](https://github.com/Ivan-VHS/DAK/pull/77) records SAMBU as an internal workstream, not a separate federation repository. The current DAK recovery register contains 39 unique work items. The original SAMBU source tree is not present in the accessible current DAK tree.
- **Known:** Pytyliki #665, Reaper #990, OPlague #534 and VentuSample #500 are open review branches. Pytyliki contains native File Integrity and Memory Insights app integration; Reaper contains LSP quick fixes; OPlague and VentuSample contain adapted source-backed stage maps. Exact-head checks must pass before any merge.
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

### 4. Integrate the host utility backlog into Pytyliki Workbench
- **Status:** In progress — File Integrity and Memory Insights source/UI are integrated in the review branch; exact-head CI pending.
- **Outcome:** retire the former standalone utility CLI/catalogue surface and expose the recoverable functions through the current Workbench applications.
- **Reason / dependency:** user requested one current application per capability, not a second product family with old names.
- **Evidence / acceptance:** `catalogs/workbench-capabilities.v1.json` (96 primary IDs, 8 source-backed/partial, 88 planned, 4 nested disabled actions); `src/file_integrity.*`; `src/workbench_cli.c`; `tools/memory_insights.py`; `desktop/pytyliki_desktop.py`; C tests and capability validator.
- **Risk / contingency:** planned capabilities must not become executable placeholders. Promote only when source, negative tests, platform support and exact-head CI exist.
- **Confidence:** Medium.

### 5. Complete exact-head CI and specialist review for the app migrations
- **Status:** Blocked pending current head checks, GitHub action approval and review.
- **Outcome:** obtain passing C11/Desktop, Reaper language-service, OPlague platform/schema and VentuSample native-audio/build workflows; repair failures without weakening gates.
- **Reason / dependency:** gates stages 3 and 4 and the stage maps in 6, 8 and 9.
- **Evidence / acceptance:** all required checks pass for the current PR heads: DAK #719, Pytyliki #665, Reaper #990, OPlague #534 and VentuSample #500; reviewer approval; no branch-protection bypass.
- **Risk / contingency:** action-required or queued workflows, baseline repo-wide security findings and unrelated legacy source API drift; distinguish new-change failures from pre-existing gates and keep all checks enabled.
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

Stages 1 and 2 are verified from repository evidence. Stage 3 contains a real audio-analysis source port in VentuSample. Stage 4 contains File Integrity and Memory Insights source/UI integration plus a 96-primary-capability map; eight capabilities have existing/partial source evidence, while 88 planned entries and four nested actions remain disabled. Reaper/OPlague/CRATE stage maps are adapted to current source, not verbatim recovery of missing original definitions. Stage 5 remains blocked pending exact-head CI and review. No source migration or stage is considered release-verified until its owning PR passes.
