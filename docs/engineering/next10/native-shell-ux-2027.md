# Native Shell UX 2027 — NEXT-10

## Outcome
Improve the existing Mora Qt desktop catalogue with accessible search/category controls, explicit empty-result explanations, consistent interactive target sizes and visible keyboard focus. Preserve all launcher capability, OS/backend and policy boundaries.

## Known / Inferred / Unknown
- **Known:** Mora is an active native Qt desktop target. The catalogue, launcher and continuum state are existing subsystems. A new C11 UI state contract is consumed by the Qt view.
- **Inferred:** A small pure-C state resolver makes empty-state behavior deterministic and testable independently of Qt layout.
- **Unknown:** Actual rendering and keyboard behavior need supported-host runtime checks; the current CaaS session cannot execute the Windows/Qt GUI.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm Mora native target and app catalog ownership | Avoid UI/backend duplication | desktop-native CMake and source inspected | Preserve OS UI/backend/policy/gate boundaries | High | Complete |
| 2 | Define C11 content-state contract | Empty catalogue and filtered-empty are distinct conditions | Four-state enum and pure resolver | Keep state derived only from counts and active filter | High | Implemented |
| 3 | Add C11 regression vectors | Verify every resolver branch | Empty, ready, filtered-empty and no-visible-app cases asserted | No GUI dependency in contract test | High | Implemented |
| 4 | Integrate contract into Qt target | UI should consume testable model result | CMake links library to desktop executable and CTest | Keep C/C++ linkage valid | High | Implemented |
| 5 | Add named search/category/status controls | Improve assistive-tech and keyboard context | Accessible names/descriptions and StrongFocus | Avoid leaking internal IDs as user labels | High | Implemented |
| 6 | Render explicit empty-state messages | Remove silent empty grid behavior | Separate catalogue-empty/no-match/no-visible branches | No fabricated catalogue entries | High | Implemented |
| 7 | Apply 44px targets and visible focus | Improve hit/focus affordance | Dock, app actions, inputs and QSS focus rules present | Theme and HiDPI require runtime verification | Medium | Implemented |
| 8 | Run C11/Qt build and CTest | Validate integration | Contract and native desktop tests pass in CI | Requires Qt6 toolchain and supported host | High | Ready for CI |
| 9 | Verify launch, keyboard and responsive behavior | Ensure no workflow regressions | Manual smoke of search, Escape, dock and filtered states | Requires desktop runner | Medium | Pending |
| 10 | Review CI/diff and close compatibility issues | Delivery gate | Green CI, resolved review and evidence | Do not add non-existent backend features | Medium | Pending |
