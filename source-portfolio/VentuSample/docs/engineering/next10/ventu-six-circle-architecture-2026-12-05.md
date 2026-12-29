# NEXT-10: Ventu six-circle architecture

**Date:** 2026-12-05  
**Repository:** `Ivan-VHS/VentuSample`  
**Baseline:** `4b4cb9c01d8d756e28b62967655a969a085fd2e3` (`main`)  
**Working branch:** `docs/ventu-six-circle-architecture`  
**Outcome:** Reconcile the supplied six-circle manifesto with the actual offline audio/DSP product and record a durable, testable architecture decision without introducing incompatible kernel, device, network or language assumptions.

## Known / Inferred / Unknown

### Known
- The repository's project contract declares C++20, optional Qt 6 Widgets, CMake and a portable scalar offline renderer.
- The accepted architecture keeps Qt outside the core, uses bounded C11 compatibility DSP, and puts WAV/manifest/Reaper adapters at I/O boundaries.
- The repository contains explicit generator, stochastic routing, audio evidence, diagnostics, telemetry, mastering, session/preset and UI modules with native tests.
- Existing project constraints prohibit hardware/driver control, implicit native-library loading, live capture, real-time playback and network telemetry.
- The current main branch has CI runs queued; their completion has not yet been observed.

### Inferred
- The supplied six-circle model can be adopted as a conceptual dependency/ownership map if each circle is translated to VentuSample's existing domain.
- Existing source ownership and build targets should remain the implementation source of truth; no directory-wide reorganization is needed.
- The manifesto's general discipline principles can strengthen architecture rules, but its C17, hardware, interrupt, TCP/IP, secure-boot, AES/TLS, and SAMBU assumptions do not describe this product.

### Unknown
- Whether any lower-level module currently violates the mapped dependency rules beyond the evidence in the reviewed architecture/build documents; a full source-level dependency audit is outside this documentation change.
- Whether current queued upstream CI runs will pass on main or on this branch.
- Whether all public APIs have exhaustive tests; no blanket coverage claim is made.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository contract, architecture, build graph, tests and CI state | None | Relevant files and exact baseline revision captured | Large repository; restrict audit to ownership and governing sources | High | Verified |
| 2 | Translate the six-circle model into six VentuSample domain layers | Stage 1 | All six layers mapped to existing ownership and explicit non-goals in ADR-0003 | Avoid implying a kernel, real-time engine or network stack | High | Verified |
| 3 | Record the adaptation as an architecture decision | Stage 2 | ADR-0003 created with rules, language policy, scope and verification gates; remains Proposed pending review/merge | Must not conflict with ADR-0001/0002 | High | Verified |
| 4 | Reconcile the architecture guide with the decision | Stage 3 | `docs/ARCHITECTURE.md` contains the mapping and dependency direction | Avoid duplicating existing target ownership material | High | Verified |
| 5 | Connect contributor and architecture indexes to the canonical decision | Stages 3–4 | ADR index, docs index and AGENTS instructions all link to ADR-0003 | Keep references canonical and relative | High | Verified |
| 6 | Validate changed Markdown structure and internal references | Stage 5 | All 66 relative Markdown file links across five changed documents resolve against the branch tree | Remote-only editing limits local checker availability | High | Verified |
| 7 | Check language/build scope and CI source-of-truth statements | Stages 3–5 | CMake, project contract, README, AGENTS and language profile agree on C++20/C11/offline scope; removed a duplicate unused workflow-name override because the auto-merge script reads its canonical policy file | Do not claim the aspirational SAMBU toolchain exists; verify the exact workflow diff | High | Verified |
| 8 | Activate dormant native C11 regression tests in CTest | Stage 1 | `tests/test_wav_boundaries.c` and `tests/test_dsp_engine.c` are registered as separate CTest executables linked to the existing `ventusample_core`; the fixture name now identifies VentuSample rather than the compatibility tree | Ensure C include paths and C++ link language resolve in the supported CMake generators | High | Verified |
| 9 | Validate native test configuration and execute focused CTest/CI checks | Stage 8 | CMake configure/build and both new test cases complete on the supported Linux and Windows CI matrix; otherwise record exact failure and repair | No local checkout is available through the repository connector; hosted CI is the required execution evidence | Medium | In progress |
| 10 | Open and review the focused test-coverage pull request | Stage 9 | PR #312 merged at `fc862e39947519e98f6b2f0004860be5d2a7cd66`; follow-up test wiring is proposed separately in PR #313 | Preserve the already-merged architecture decision; do not alter it in the test-only follow-up | High | In progress |

## Execution log

- **2026-12-05 — Reconnaissance:** inspected the 695-entry recursive tree, `AGENTS.md`, repository contract/hierarchy, architecture guide, CMake ownership, ADR-0001/0002, quality standard, tests inventory and current main workflow queue.
- **Decision boundary:** implement the six circles as conceptual product layers, not as a forced filesystem layout. Preserve C11/C++20 and the existing audio domain contract.
- **2026-12-05 — Stages 2–5:** translated the six circles to current audio ownership; created ADR-0003 (Proposed); updated the architecture guide, ADR index, documentation index and `AGENTS.md`.
- **2026-12-05 — Stages 6–7:** checked 66 relative Markdown file links across five changed documents against the 697-entry branch tree; all resolve. Reconciled the language/build statements with `.vhs/language-profile.v1.json`, `project-contract.json`, `CMakeLists.txt`, README and existing ADRs. Confirmed that the auto-merge script reads `required_workflows` from its versioned policy file and does not consume the duplicate workflow environment variable; removed that unused override from `.github/workflows/verified-auto-merge.yml`.
- **2026-12-05 — Stage 8 (follow-up quality pass):** identified that `tests/test_wav_boundaries.c` and `tests/test_dsp_engine.c` existed but were not registered in `CMakeLists.txt`/CTest. Added dedicated native CTest targets linked to `ventusample_core`, supplied their `src/native_dsp` include directory, and renamed the WAV fixture to `ventusample_native_wav_boundary_fixture.wav`.
- **2026-12-05 — PR #312:** merged into `main` as `fc862e39947519e98f6b2f0004860be5d2a7cd66`; ADR-0003 and six-circle governance are now in the default branch. The post-merge native-test wiring is intentionally isolated in a separate follow-up branch and pull request.
