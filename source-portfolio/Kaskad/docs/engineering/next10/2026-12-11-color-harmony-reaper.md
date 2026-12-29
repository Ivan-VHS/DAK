# NEXT-10 — CASCADE-H Reaper implementation

**Date:** 2026-12-11  
**Task:** Add the CASCADE-H color-harmony research and computation module to Kaskad using Reaper source only.  
**Status:** implementation committed to task branch; CI validation pending.

## Known / inferred / unknown

- **Known:** Kaskad owns mathematical definitions and proof status; Reaper is its canonical language; .rpr files are exercised by the Reaper reference runtime in CI.
- **Inferred:** a dedicated research module under research/ is the least disruptive integration because it does not alter K3 semantics.
- **Unknown:** exact numerical error bounds of the hand-written Reaper math helpers across the full floating-point domain; no observer dataset is presently attached.

## Rolling ten stages

| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 01 | Frame color model and contracts | Read Kaskad/Reaper boundaries; define coordinates and no-proof-promotion rules; Reaper source and math docs agree | No native runtime locally; verify in CI | High | Verified |
| 02 | Implement numeric primitives and color transforms | Required by M01-M07 and end-to-end RGB input; Fixed test vectors for sRGB, XYZ and OKLab | Series accuracy bounds remain open | Medium | Implemented |
| 03 | Implement perceptual metrics and composition graph | Required by M14-M26; Pair-distance, adjacency and contrast cases pass | M13 and M26 require externally supplied data | Medium | Implemented |
| 04 | Implement circular geometry and scheme generators | Required by M27-M38; Complement, triad, tetrad, gaps and invariance fixtures | Grid search is approximate | High | Implemented |
| 05 | Implement potentials and optimizer primitives | Required by M39-M53; Energy, finite argmin, Hessian and Pareto fixtures pass | No global continuous optimizer yet | Medium | Implemented |
| 06 | Add end-to-end palette and swatch API | Connect sRGB input, inverse OKLab rendering, scheme selection and gamut fitting; RGB round-trip, out-of-gamut rejection and fitted triad fixtures | Chroma bisection is bounded and profile-specific | Medium | Implemented |
| 07 | Add complete Reaper conformance suite | Exercise all M01-M53 and four pillars; Reaper CI prints KASKAD_COLOR_HARMONY_V1:PASS | Must be run on pinned Reaper reference commit | Medium | In progress |
| 08 | Add mathematical evidence registry and theory | Record assumptions, proof obligations and computational boundaries; 53 model manifest and five claim records are linked | Independent proof review pending | High | In progress |
| 09 | Integrate into Kaskad research navigation and CI | Make the module discoverable and continuously validated; PR workflow checks source and test files | CI execution is an external check | High | Predicted |
| 10 | Independent numerical and perceptual validation | Compare with trusted color-science vectors and observer experiments; Error report and reproducible study protocol | Requires reference datasets and human experiments | Low | Predicted |

## Delivery boundary

This branch delivers the first Reaper implementation, model catalogue, end-to-end sRGB/OKLab palette and gamut-aware RGB swatch APIs, Reaper conformance tests, theory document and claim/manifest records. It does not claim observer validation, certified numerical error bounds, a full continuous global optimizer, or independently reviewed proofs. The Reaper reference runtime in the existing workflow must execute the test suite before the implementation is marked verified.
