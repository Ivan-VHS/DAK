# VentuSample procedural synthesis core — NEXT-10

**Task date:** 2026-12-21  
**Scope:** integrate the supplied synthesis proposal into the existing offline C++20 core.  
**Primary workstream:** Domain & Integration Engineering.  
**Non-goals:** new C# product runtime, live audio device support, VST/AU hosting, drivers, network services or changes to existing render formats.

## Known / Inferred / Unknown

- **Known:** the repository owns offline audio/DSP; the product core is C++20, with bounded C11 DSP and CMake/CTest.
- **Known:** caller-owned spans and deterministic render seeds fit the existing offline boundary.
- **Inferred:** reusable oscillator/envelope primitives can serve future Tone Lab generators without changing existing pack output.
- **Unknown:** full-repository CI result for this branch until GitHub Actions runs; allocation and throughput budgets for future larger synthesis graphs remain unmeasured.

## Rolling stages

| # | Outcome and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Read architecture, ownership and build contracts | AGENTS, workstream map, language profile, ADRs and CMake inspected | Re-route if a conflicting owner is found | High | Verified |
| 2 | Define a C++20 caller-owned block and format contract | AudioFormat and AudioBlock reject invalid dimensions and preserve bounded spans | Keep API local to synthesis namespace | High | Verified |
| 3 | Add deterministic waveform oscillator | Five waveforms, PolyBLEP saw/square, fixed-state PRNG and repeatability tests | Keep unsupported frequency ranges fail-closed | High | Verified |
| 4 | Add corrected ADSR lifecycle | Exact frame-count transition tests, zero-duration and invalid-parameter handling | Preserve explicit linear-stage semantics | High | Verified |
| 5 | Add seeded kick synthesis with bounded output | Caller-owned output, ten-second render ceiling, seeded transient and clipping bounds | Refuse invalid pitch/drive/size | High | Verified |
| 6 | Wire module and tests into core CMake/CTest | Core target compiles source and registers a named CTest | Existing full repo cannot be cloned locally; GitHub CI is the integration gate | High | In progress |
| 7 | Review signal behavior against golden vectors and tolerances | Golden waveform samples and named tolerances | Keep the first slice narrow; do not change pack renderer output | Medium | Predicted |
| 8 | Measure allocations and throughput on supported toolchains | Reproducible benchmark and allocation counter | Avoid real-time performance claims from offline measurements | Medium | Predicted |
| 9 | Reconcile architecture note, evidence ledger and CI outcome | Docs and C001–C100 ledger agree with implemented scope | Record full CI as NOT RUN until observed | High | In progress |
| 10 | Review complete diff and define next synthesis slice | Branch diff, tests, known gaps and next forecast | No merge until review and required checks pass | High | Predicted |

## Execution record

- Local focused compile and tests: g++ with C++20 and strict warning flags — **PASS**.
- Local focused AddressSanitizer/UndefinedBehaviorSanitizer run — **PASS**.
- Full project CMake/CTest and GitHub CI — **NOT RUN** at forecast creation.
