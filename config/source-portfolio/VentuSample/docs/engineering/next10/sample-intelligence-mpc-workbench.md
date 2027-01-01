# Sample Intelligence & MPC Workbench — NEXT-10

**Task:** Integrate a native offline sample-selection, chopping and groove workbench into CRATE.
**Branch:** `feat/sample-intelligence-mpc-workbench-20261219`
**Scope:** Existing C++20/C11 audio product and optional Qt 6 desktop. Preserve source WAVs and existing preset/pack contracts.

## Rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reconnaissance and invariants | Inspect audio buffer/WAV contracts, CRATE, phase and mastering modules, UI composition root and CMake. | Re-check actual declarations before integration. | High | Verified |
| 2 | Typed sample-workbench contract | Bounded source, slice, analysis and render options; reject invalid values before allocation. | Cap slices, sequence and render frames. | High | Ready |
| 3 | Core chop algorithms | Grid, transient, micro and asymmetric maps; zero-crossing alignment; deterministic results. | Enforce sensitivity, minimum spacing and 64-slice ceiling. | Medium | Predicted |
| 4 | Groove and time processing | Per-sample swing, pitch/speed resampling, gate and tape-stop; deterministic output. | Fades and boundary tests. | Medium | Predicted |
| 5 | Sample mix analysis and low-end controls | Peak/RMS/crest, 20–110 Hz and 200–450 Hz estimates, stereo correlation, optional HPF/mono-low. | Diagnostics, not mastering certification. | Medium | Predicted |
| 6 | Qt workbench integration | Import WAV, analyze, create map, render and export. | Keep DSP APIs in portable core. | High | Predicted |
| 7 | Native regression suite | Positive, malformed, silence, boundary, deterministic and signal-integrity tests. | Synthetic known signals and conservative tolerances. | Medium | Predicted |
| 8 | CMake / CRATE / documentation integration | Core target, Qt target, CTest registration, feature and workflow docs updated. | No automatic BPM/key/licence or real-time claims. | High | Predicted |
| 9 | Build and CI validation | Compile portable core and desktop where toolchains exist; run CTest/CI. | Report unavailable local toolchains honestly. | Medium | Predicted |
| 10 | Review and delivery | Inspect branch diff, create reviewable PR, state verification. | Leave human review and CI gates intact. | High | Predicted |

## Known / Inferred / Unknown

**Known**
- VentuSample is an offline C++20/C11 audio workstation with optional Qt 6.
- AudioSuiteBuffer, bounded WAV import/export, stereo phase analysis and true-peak-aware mastering already exist.
- The generator's imported source path currently uses four slices; CRATE does not claim automatic transient/BPM/key detection.
- Existing preset/pack formats and deterministic rendering must remain compatible.

**Inferred**
- A separate CRATE Sample Workbench is the least disruptive place to introduce a richer slice map.
- Diagnostic band measurements and a selectable sample-bus guard expose low-end and midrange conflicts without subjective source scoring.

**Unknown**
- Whether GitHub Actions provides a Qt 6 desktop build on this branch.
- Transient-detection performance at the 20-million-frame import ceiling until measured.
- Whether future presets should persist workbench chop maps; this task does not alter preset/pack schemas.

## Implementation record

- Initial repository reconnaissance completed against `main`.

## Milestone update — implementation and integration

- Core API and offline DSP implementation added: source diagnostics, transient/grid/micro/asymmetric chop maps, bounded boundary alignment, per-lane sixteenth-step offset calculation, sample-lane swing, semitone repitch/resample, fades, half-speed parallel layer, rhythmic gate, tape-stop and sample-bus low-end guard.
- Qt 6 dialog added and connected to the desktop Extensions menu. Source import, analysis, map building and rendering use worker-thread processing where appropriate.
- CTest target and synthetic native regression suite added. The suite has not yet been executed against a CMake build; CI evidence is pending.
- CRATE, feature matrix, README and documentation index updated. Legacy four-slice generator and preset/pack schemas intentionally preserved.

**Current status:** stages 1–6 and 8 are implemented in the feature branch; stage 7 is authored but unverified; stage 9 awaits actual build/CI; stage 10 awaits review. Known unknown: no local compile result yet.

## Latest implementation note

- The Qt chop list now supports drag-and-drop sequence ordering; export reads the stored source-slice identity from the reordered rows.
- Sample-bus headroom guard defaults to −6 dBFS sample peak, is configurable from −18 to 0 dBFS, and only attenuates hot material; it does not normalize quiet material up or replace true-peak mastering.
- Tape-stop now follows the entire selected tail with an ease-out source trajectory; a regression test checks the tail traversal and terminal fade.
- Native C++ build / full test / Qt jobs are being checked on the current PR head. Earlier run's sample-workbench low-end test failure was addressed with an offline forward/backward low-side fold; the four unrelated full-suite failures are also present on the unchanged main baseline.
