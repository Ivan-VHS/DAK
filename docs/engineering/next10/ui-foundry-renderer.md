# NEXT-10 — DAK UI Foundry Renderer

**Task:** ui-foundry-renderer-v1  
**Date:** 2026-12-21

| # | Outcome | Evidence / gate | Confidence | Status |
|---:|---|---|---|---|
| 1 | Define the C11 scene geometry contract | Unit coverage for safe area, DPI, flow, grid and invalid input | High | Verified |
| 2 | Bound geometry and pixel conversion | Regression rejects extreme offsets, dimensions and aspect ratios | High | Verified |
| 3 | Package a portable CMake library | Standalone build and CTest pass without Qt | High | Verified |
| 4 | Add Qt/C++ layout adapter | Strict input conversion; target Qt build still required | Medium | Implemented / NOT RUN |
| 5 | Add material/depth/fold/button primitives | Static contract checks pass; QML compile still required | Medium | Implemented / static |
| 6 | Add responsive native scene studio | LayoutEngine is used for the multi-panel scene | Medium | Implemented / NOT RUN |
| 7 | Build on Qt 6.4+ Windows and Linux | Qt-enabled CI compile and smoke launch | Medium | Predicted |
| 8 | Add screenshot viewport matrix | 16:9, 16:10, 21:9 and safe-area visual regression | Medium | Predicted |
| 9 | Generate native/web tokens from canonical design data | Deterministic QML/QSS token parity check | Medium | Predicted |
| 10 | Add shader bake and motion-lab adapters | Baked assets, benchmark budgets and motion regression | Low | Predicted |

## Known / Inferred / Unknown

**Known**
- DAK's primary native desktop uses Qt 6 Widgets; standalone Qt Quick scenes are allowed as an optional surface.
- Geometry implementation is C11 and independent of Qt.
- Local C tests pass with strict warnings and AddressSanitizer/UndefinedBehaviorSanitizer.
- Qt SDK/QML tooling is not installed in the current build environment.

**Inferred**
- A standalone studio is the safest first delivery because it allows material experimentation without rewriting the current desktop shell.
- QML can own expressive scene presentation while the C core owns deterministic layout.

**Unknown**
- Qt module/plugin availability and runtime behavior on target Windows/Linux hosts.
- CPU/GPU performance and material fidelity on integrated and discrete GPUs.
- Exact theme adapters required by every other product shell.

**Evidence**
- CTest: 1/1 test passed.
- Sanitizer build: UI Foundry layout tests passed.
- Node static integration checks: 3/3 passed.
- Qt Quick compilation: NOT RUN because Qt Quick, Quick Controls, Quick Shapes and qmllint are absent locally.
