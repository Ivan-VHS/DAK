# Native Shell UX 2027 — NEXT-10

## Outcome
Improve the existing Mora Qt desktop catalogue and the separate DAK Wayland/EGL shell preview with accessible search/category controls, explicit empty-result explanations, consistent interactive target sizes, visible keyboard focus and tested responsive preview geometry. Preserve all launcher capability, OS/backend and policy boundaries.

## Known / Inferred / Unknown
- **Known:** Mora is an active native Qt desktop target. The separate native Wayland/EGL shell is a graphical bring-up preview, not the complete desktop; it has no text shaping, input actions or accessibility layer. The catalogue, launcher and continuum state are existing Qt subsystems. C11 content-state and shell-layout contracts are tested independently.
- **Inferred:** Pure-C content-state and geometry resolvers make empty states and responsive card geometry deterministic and testable independently of Qt and EGL rendering.
- **Unknown:** Actual Qt/Wayland rendering, EGL compatibility, keyboard behavior and accessibility need supported-host runtime checks; the current session cannot launch the Windows/Qt or Wayland preview.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm Mora Qt and DAK Wayland preview ownership | Avoid UI/backend duplication | desktop-native CMake and source inspected | Preserve OS UI/backend/policy/gate boundaries | High | Complete |
| 2 | Define C11 content-state contract | Empty catalogue and filtered-empty are distinct conditions | Four-state enum and pure resolver | Keep state derived only from counts and active filter | High | Implemented |
| 3 | Add C11 regression vectors | Verify every resolver branch | Empty, ready, filtered-empty and no-visible-app cases asserted | No GUI dependency in contract test | High | Implemented |
| 4 | Integrate contract into Qt target | UI should consume testable model result | CMake links library to desktop executable and CTest | Keep C/C++ linkage valid | High | Implemented |
| 5 | Add named search/category/status controls | Improve assistive-tech and keyboard context | Accessible names/descriptions and StrongFocus | Avoid leaking internal IDs as user labels | High | Implemented |
| 6 | Render explicit empty-state messages | Remove silent empty grid behavior | Separate catalogue-empty/no-match/no-visible branches | No fabricated catalogue entries | High | Implemented |
| 7 | Apply 44px targets and visible focus | Improve hit/focus affordance | Dock, app actions, inputs and QSS focus rules present | Theme and HiDPI require runtime verification | Medium | Implemented |
| 8 | Run C11/Meson/Qt build and tests | Validate both native surfaces | Content-state CTest, Wayland layout Meson test and native desktop build pass in CI | Requires Meson, Wayland/EGL/GLES and Qt6 toolchains | High | Ready for CI |
| 9 | Verify launch, keyboard and responsive behavior | Ensure no workflow regressions | Manual smoke of search, Escape, dock and filtered states | Requires desktop runner | Medium | Pending |
| 10 | Review CI/diff and close compatibility issues | Delivery gate | Green CI, resolved review and evidence | Do not add non-existent backend features | Medium | Pending |
