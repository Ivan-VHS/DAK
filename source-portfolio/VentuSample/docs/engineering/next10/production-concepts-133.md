# NEXT-10 — Production concepts catalogue 133

**Repository:** `Ivan-VHS/VentuSample`  
**Task kind:** code  
**Primary workstream:** domain-integration-engineering  
**Primary language:** C++20 (existing domain-owned DSP boundary); C11 identifier guard  
**Goal:** import the 133 workbook concepts into the native engine with stable lookup and truthful implementation maturity, without presenting pseudocode as DSP.

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect all 66 workbook sheets and the Ventu engine boundary | Uploaded workbook and repository access | Confirm 133 entries / 12 families; inspect build, APIs and DSP evidence | Workbook pseudocode may not be executable | High | Verified |
| 2 | Define a native catalogue API and explicit maturity states | Stage 1 | API exposes stable IDs, names, family, state and source evidence | Avoid inventing a second DSP API | High | Verified |
| 3 | Add bounded C11 UTF-8 ID validation and stable hashing | Stage 2 | Negative and positive C tests pass | Unicode ID bytes require strict validation | High | Verified |
| 4 | Register the 133 concepts in the C++20 engine | Stages 2–3 | Exact count, 12 families, no duplicate IDs/names/hash collisions | Manual transcription drift | High | Verified; cross-checked against workbook |
| 5 | Attach only source-backed implementation evidence | Stage 1 | Five implemented and four partial entries; all others remain catalog-only | Similar feature names are not proof of parity | High | Verified |
| 6 | Integrate sources and tests in CMake/CTest | Stages 3–5 | Core builds and both tests run under project configuration | Full project dependencies not available in this editing environment | Medium | In progress |
| 7 | Publish maturity and non-goals documentation | Stages 4–5 | Document lists all families, state counts, benchmark caveats and DSL boundary | Avoid overstating workbook targets | High | Ready |
| 8 | Run repository CI and the complete core test suite on the PR revision | Stage 6 | CMake build and CTest evidence attached to exact commit | CI runner/configuration may surface unrelated failures | Medium | Predicted |
| 9 | Connect registry browsing to the desktop catalogue workflow | Stages 6–8 | UI query and status filter use the same registry API | UI design may need a separate interaction contract | Medium | Predicted |
| 10 | Implement remaining processors one by one with DSP fixtures | Stages 8–9 | Per-effect reference vectors, tolerance, CPU measurement and regression tests | No algorithm contract exists for many workbook placeholders | Low | Predicted |

## Known / Inferred / Unknown

- **Known:** the workbook has 66 sheets, 133 concept rows and 12 families. Existing native implementations include K-weighted loudness analysis, windowed-sinc true-peak measurement, stereo phase correlation, optional DC removal, and seeded TPDF WAV export. The generator has narrower seeded onset jitter, swing, ghost snare and randomized per-hit audio levels.
- **Inferred:** a compiled metadata catalogue is the safest first integration boundary because most `.rpr` examples are wrappers around an unspecified `apply_dsp` preset.
- **Unknown:** whether every workbook concept has an intended DSP algorithm or is only a product/UX label; measured CPU cost for each entry; full multitrack, bus and real-time-host acceptance evidence.

## Verification performed locally

- `cc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow ...` — C identifier-guard test passed.
- `g++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow ...` — C++ catalogue test passed.
- Independent comparison of compiled catalogue family/name data against all workbook rows — 133/133 matched across 12/12 families.
- Full repository CMake/CTest was not run in this editing environment; PR CI is the integration gate.
