# DAK UI Foundry Renderer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (\`- [ ]\`) syntax for tracking.

**Goal:** Add a reusable native renderer foundation for detailed DAK application shells while keeping layout deterministic, bounded and separate from kernel presentation.

**Architecture:** A hosted C11 geometry core calculates a pre-order scene tree into logical and physical rectangles. An optional Qt Quick/QML studio consumes the core through a narrow C++ adapter and supplies reusable material, depth, fold and accessible interaction primitives. The existing Qt Widgets desktop remains the primary Mora shell.

**Tech Stack:** C11, CMake/CTest, Qt 6.4+ Quick/QML/Quick Controls/Quick Shapes, C++20 adapter, QML and Node.js static integration checks.

**Spec:** docs/UI_FOUNDRY_RENDERER_V1.md and docs/visual-system.v1.json.

## Global constraints

- Maximum 256 nodes per layout transaction and 32 columns per grid.
- Viewports are bounded to 32768 logical pixels per axis and scale factors up to 8.
- Geometry uses fixed-size C storage and validates before publishing results.
- DAK/Mora keeps the IVHS Triad black/white/yellow semantic visual system.
- Qt Quick is an optional host-side scene studio; it does not replace Qt Widgets or establish kernel compositor capability.
- Freestanding kernel targets must not acquire Qt or hosted runtime dependencies.
- Preserve current DAK public contracts and framebuffer compositor boundaries.

## Approaches

1. Extend the existing Qt Widgets shell: lowest integration cost, but scene complexity and material composition remain coupled to widget painting.
2. Build a separate Qt Quick scene layer over a C11 geometry core (selected): keeps the primary shell unchanged, enables declarative high-fidelity surfaces and makes geometry independently testable.
3. Use browser/WebGL/WebView: rejected because Mora's native desktop architecture excludes HTML/WebView as its shell runtime.

## Review focus

- Invalid parent indexes and scenes above the node budget must be rejected without partially writing results.
- NaN, infinity and extreme dimensions must not reach pixel conversion.
- DPI scaling and safe-area insets must produce deterministic physical rectangles.
- Nested grid/row/column scenes must arrange in stable pre-order.
- The Qt adapter must reject unknown enum strings and malformed input maps.

---

### Task 1: Bounded C11 layout core

**Files:** desktop-native/ui-foundry/include/dak/ui_foundry_layout.h, src/ui_foundry_layout.c, tests/test_layout.c, CMakeLists.txt.

**Produces:** dak_ui_foundry_layout(...) and dak_ui_foundry_error_string(...).

- [x] Write tests for safe-area/DPI, flex, alignment, grid, aspect ratio, invalid tree, capacity and invalid viewport.
- [x] Verify missing core fails before implementation.
- [x] Implement fixed-budget layout and preflight validation.
- [x] Add regression tests for nested scenes, space-between, max constraints and extreme geometry.
- [x] Run standalone CMake and CTest.

### Task 2: Qt Quick layout adapter

**Files:** foundry_layout_engine.hpp/.cpp and main.cpp.

**Produces:** LayoutEngine.solve(...) and lastError.

- [x] Define strict map-to-C conversion and named enum parsing.
- [x] Bound scene size and reject invalid values/parents.
- [x] Register the type in the native Qt Quick application.
- [ ] Compile against Qt 6.4+ and run on a target host.

### Task 3: Material and interaction primitives

**Files:** Theme.qml, MaterialSurface.qml, DepthCard.qml, FoldSurface.qml, PrismButton.qml, ScenePill.qml.

- [x] Add reusable gradients, layered elevation, folded vector corner, focus/keyboard interaction and state pills.
- [x] Add static component and accessibility contract assertions.
- [ ] Run qmllint and QML compilation on a Qt-enabled host.

### Task 4: Studio and repository integration

**Files:** Main.qml, desktop-native/CMakeLists.txt, tests/ui-foundry.test.mjs, docs/UI_FOUNDRY_RENDERER_V1.md, docs/engineering/next10/ui-foundry-renderer.md and .vhs/tasks/ui-foundry-renderer-v1.json.

- [x] Add the native scene studio and optional Qt Quick target.
- [x] Integrate the portable core and tests into the desktop-native build.
- [x] Add implementation and NEXT-10 documentation.
- [ ] Run full repository tests and review their existing failures by name.
- [ ] Verify the remote branch contents and CI evidence after publishing.
