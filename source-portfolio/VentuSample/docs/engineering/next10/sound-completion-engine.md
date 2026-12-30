# NEXT-10: Automatic sound completion engine

- **Status:** Implemented on feature branch; CI verification in progress
- **Branch:** `feature/sonic-completion-v1`
- **Primary owner:** VentuSample domain-integration engineering
- **Outcome:** Analyze a selected offline audio buffer, choose only relevant trusted DSP modules from the existing Quantum Audio catalog, build a deterministic inspectable chain, apply it transactionally, and report measurable before/after evidence.

## Known / Inferred / Unknown

### Known
- VentuSample is an offline audio product with a C++20 DSP core and C11 compatibility kernels.
- `quantum_audio` already provides a 133-module catalog and bounded, ordered, transactional chain execution.
- `audio_diagnostics`, `audio_loudness`, and `mastering` provide read-only signal checks, gated loudness analysis, and a linked true-peak limiter.
- The generic `PluginManager` is a command/workflow registry; it does not process audio buffers. It must not be overloaded as a DSP host.
- Arbitrary manifest entrypoints, DLLs, shared libraries, scripts, live audio devices and network fallback are outside the accepted product boundary.

### Inferred
- The safest first implementation is a curated completion catalogue backed by existing built-in Quantum Audio processors, with deterministic rule-based selection.
- “Ideal sound” must be expressed as a target profile and measurable thresholds, not an absolute or guaranteed quality score.
- A plan should be bound to the analyzed buffer so stale plans cannot be applied to changed audio.

### Unknown
- Perceptual quality still requires listening and reference-track evaluation; numeric heuristics can only identify a bounded set of measurable gaps.
- Windows and Linux CI outcomes for this branch are not yet known; the repository's mainline already has separate desktop-build risk, so new failures must be distinguished from baseline failures.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm plugin, DSP, signal-analysis and offline-render contracts | Repository reconnaissance | Existing headers, callers, tests and ADRs reviewed; no API collision | Existing DSP surfaces overlap conceptually; keep the audio catalog separate from command plugins | High | Verified |
| 2 | Define target profiles, measurable signal metrics and curated completion catalogue | Stage 1 | Public header defines typed settings, gaps, analysis, plan and result; invalid settings are rejected | Avoid unsupported “perfect” claims; expose warnings and unknown measurements | High | Implemented |
| 3 | Implement deterministic signal analysis and candidate selection | Stage 2 | Stable metrics and curated IDs; deterministic tests added | Heuristics are conservative and observable, not a quality score | High | Implemented |
| 4 | Implement stale-plan checks and transactional chain + final mastering commit | Stage 3 | Source fingerprint, proposal regeneration, allow-list and private-copy chain; no commit on failed stage | Fingerprint is stale-plan protection, not cryptographic authenticity | High | Implemented |
| 5 | Integrate the module into the existing C++20 core build | Stage 4 | Engine, existing loudness implementation and CTest target added to core build | Desktop Qt target remains separate from portable core | High | Implemented |
| 6 | Add positive, negative, boundary, deterministic and rollback tests | Stages 2–5 | Dedicated CTest covers catalogue, deterministic selection, stereo/mono, silence, malformed samples, stale plan and proposal tampering | Final runner outcome pending; rollback is also covered by existing Quantum Audio chain tests | High | Added; CI pending |
| 7 | Add user-facing documentation and reproducible API example | Stages 2–6 | English/Russian docs, feature matrix, docs index and Qt WAV dialog are connected from the Plugins menu | Keep the user-visible preview explicit and source export non-overwriting | High | Implemented |
| 8 | Run focused build/tests and repair regressions | Stages 5–7 | PR CI will run the portable core, Qt desktop and platform builds | Branch CI has not reported yet | Medium | In progress |
| 9 | Run broader native/quality verification and inspect exact diff | Stage 8 | Review full PR diff and CI job outcomes; distinguish any pre-existing Windows desktop issues | Do not expand into unrelated UI repairs | Medium | Pending CI |
| 10 | Deliver a reviewable feature branch and refresh downstream roadmap | Stage 9 | Open PR with test evidence, limitations and branch link; keep merge decision with the user | Do not merge or publish a release without separate request | High | Pending review |

## Execution constraints

- Use only the existing in-process Quantum Audio DSP implementation and the existing offline mastering API.
- Preserve deterministic processing, bounded buffers, mono/stereo layouts, sample rate, frame count, metadata and source immutability on failure.
- The planner must not add an effect just to fill a chain. It may return an empty chain and concrete warnings.
- Source clipping is irreversible evidence: peak limiting may prevent additional overs, but must not claim to reconstruct clipped samples.
- No general “quality score”, cloud model, automatic download, arbitrary code execution, VST/AU host or live-device path is introduced.
