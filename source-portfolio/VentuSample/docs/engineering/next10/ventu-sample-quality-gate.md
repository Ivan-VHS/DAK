# NEXT-10 — Ventu Sample Quality Gate

**Task:** add a native, local, read-only sample/audio quality inspection workflow to VentuSample.  
**Branch:** `feature/sample-quality-gate`  
**Forecast refreshed:** 2026-12-21  
**Status convention:** Verified requires an executed check on the exact revision. GitHub source writes alone are not test evidence.

## Known / Inferred / Unknown

- **Known:** the repository already has C++20 PCM diagnostics, integrated loudness analysis, inter-sample peak estimation, bounded WAV import, a Qt 6 workstation and CTest integration.
- **Known:** VentuSample is the owner of offline audio/DSP. Preserve deterministic renders and keep inspection separate from mutation.
- **Inferred:** a unified report and menu entry are a useful first vertical slice before automatic remediation or perceptual evaluation.
- **Unknown:** the Linux, Windows and Qt builds for this branch have not yet been executed. No reference corpus, listening-panel evidence or calibrated perceptual model was supplied.

## Rolling ten-stage horizon

| # | Outcome / dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reconnaissance of existing analyzer, WAV importer, build and policy boundaries | Existing owners/contracts inspected before changes | Keep the change inside Ventu C++20 DSP | High | Verified by source inspection |
| 2 | Define report, thresholds, diagnostic codes and bounded round contract | Public C++ API validates thresholds and round budget | Score could be mistaken for artistic quality; label it technical | High | Implemented; runtime check pending |
| 3 | Implement read-only analysis and bounded spectrum profile | Uses existing analyzers; source samples remain unchanged | FFT must remain bounded to 4096 points | High | Implemented; compile pending |
| 4 | Add deterministic synthetic and negative tests | Silence, clipping, short one-shot, phase cancellation, malformed PCM, NaN, LUFS target and budget cases | Test fixtures cannot replace real production audio | High | **Verified:** `ventusample-sample-quality-gate` passed in GitHub Actions (0.05 s) |
| 5 | Register module and test in CMake/CTest | Core library and named CTest target include new source | Build configuration may expose warning or link issues | High | **Verified:** Linux native C++20 configure/build succeeded; new test executable linked |
| 6 | Add desktop WAV inspection action | Existing WAV importer feeds the same C++ gate; report and recommendations shown | GUI build requires Qt 6; headless CI covers core | High | Implemented; desktop run pending |
| 7 | Document score meaning, measurement limits and repeatability semantics | Documentation distinguishes measured, estimated and unavailable evidence | Avoid claims of parity with Suno | High | Implemented; consistency review pending |
| 8 | Execute native Linux build and focused/full CTest | Exact CI run and CTest output are green | Full-suite failures outside this module remain a merge-readiness risk | Medium | **Partial:** build succeeded; target test passed; full CTest was 39/43 with four failures in genre-contract, project-quality, manifest-fixture and CLife-recovery tests |
| 9 | Execute Qt desktop build and inspect branch checks | Qt build succeeds; menu action compiles and is present | Windows/Qt environment unavailable locally; rely on CI | Medium | In progress: Linux Qt and Windows Qt builds are running |
| 10 | Review full diff, open PR and update the next horizon from test evidence | PR records exact commit, passing checks and remaining limitations | Keep PR unmerged while required checks fail | High | **PR #516 open:** exact tested head `eeb20668880c487a0b472e38e2c225e548faa981`; merge deliberately deferred pending review and CI reconciliation |

## Implementation notes

- `SampleQualityProfile` is configurable; the default is conservative and intentionally not a target curve for every genre or asset type.
- `SampleQualityOptions.maxRounds` is a budget ceiling in [654, 6,548,531,251]. Stable reports stop after three matching complete passes by default, with a hard maximum of eight passes per call. A larger ceiling does not force billions of rescans.
- Inspection never changes input audio. Recommendations do not imply automatic repair.
- LUFS is optional for short one-shots; missing LUFS is informational where no complete gating window exists.
- True peak is an estimate from the existing Ventu inter-sample peak routine.
- Technical score is a transparent deterministic heuristic, not a learned assessment of musicality or a claim of Suno parity.

## Current execution evidence

- Repository branch creation and source-file writes: recorded in Git history.
- Local configure/build/test: **NOT RUN** (repository clone/network access unavailable in the execution container).
- GitHub Actions: pending pull-request checks.
- Windows/Qt visual interaction: **NOT RUN** until the desktop workflow reports success and a runtime screenshot or manual session is inspected.

## CI snapshot for tested head\n\n- Commit: `eeb20668880c487a0b472e38e2c225e548faa981`.\n- Native C++20 compilation: **passed**; all new quality-gate translation units and the test executable compiled and linked.\n- New focused CTest: **passed** (`ventusample-sample-quality-gate`).\n- Full native CTest: **39/43 passed**. Four failures were in `ventusample-genre-contract-v1`, `ventusample-project-quality-v1`, `ventusample-manifest-fixture` and `ventusample-clife-checkpoint-recovery`; none is the new quality-gate test.\n- Python contract suite: **183/185 passed**; two failures are in the pre-existing automation roadmap status/schema tests.\n- Continuity Doctrine self-test: failed because the current validator's partial-status error text and its self-test expectation disagree.\n- Linux Qt and Windows Qt desktop builds were still running at the time of this snapshot.\n- The above failures are outside the files changed for this feature; their status on base `main` has not been independently re-run here, so they are recorded as unrelated observed failures, not asserted to be proven baseline failures.\n