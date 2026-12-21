# MORA Native Desktop Shell v1 — NEXT-10

**Task:** implement the supplied reference as a premium, native desktop shell for DAK.  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feat/mora-native-desktop-shell-v1`  
**Target:** existing Qt 6 host-native desktop; kernel compositor remains a separate milestone.

## Known / Inferred / Unknown

- **Known:** `desktop-native/` is a Qt 6 Widgets host application. `DesktopWindow` owns the application catalogue and dispatches to existing native panels and external processes. Reaper UI contracts already define window, taskbar, session, motion, accessibility, theme and notification policy. The kernel does not yet own a complete ring-3 desktop session or compositor.
- **Known:** a bounded C11 scene contract calculates scale-aware desktop geometry, icon and dock slots, safe window bounds and motion durations. Its standalone test passes under AddressSanitizer and UndefinedBehaviorSanitizer.
- **Inferred:** the supplied design maps to a Mora shell with a compact top bar, desktop app grid, start menu, running-window dock, workspace selector and right-side system tray.
- **Unknown:** Qt 6.4+ Widgets is not installed on the current execution host, so the C++/Qt source and offscreen smoke test cannot be compiled here. Target-platform input, DPI and multi-monitor behavior remain CI/device verification work.

## Ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect desktop ownership, contracts, CMake and native UI | Read repository instructions, desktop docs, native sources and `policy/specs/ui/` | Preserve distinction between host shell and kernel compositor | High | Verified — source inspection |
| 2 | Add bounded C11 scene geometry and motion budget | Validate display bounds, scale range, icon/dock limits, window clamp and reduced-motion behavior | Integer overflow / impossible layouts; use bounded fields and 64-bit intermediates | High | Verified — C11 implementation |
| 3 | Add valid, invalid and edge-case C regression tests | Strict-warning C11 build with ASan/UBSan | Test does not need Qt | High | Verified — `DAK desktop scene contracts: PASS` |
| 4 | Wire scene core and test into native desktop CMake | Link `dak-desktop-scene`; register `native-desktop-scene-contract` | Qt dependency is required by the existing native desktop project | High | Implemented — build not run locally |
| 5 | Replace launcher page with the MORA desktop surface | Top bar, catalog-backed desktop grid, dock, workspace controls and real application dispatch | Keep existing app IDs and external process behavior | Medium | Implemented — Qt compile pending |
| 6 | Add start menu, quick settings, calendar and local shell notifications | Real catalogue search; persistent local preferences; reduced-motion / eco fallbacks | Do not imply kernel-wide notification delivery or device control | Medium | Implemented — Qt compile pending |
| 7 | Track DAK-owned Qt windows and provide taskbar / workspace actions | Only parented DAK dialogs are tracked; activation, minimize, restore and four workspace visibility | External processes remain under host OS window manager | Medium | Implemented — Qt compile pending |
| 8 | Add safe cascade / tile actions and accessible motion settings | Use C scene clamp; respect 75–200% scale, reduced motion and eco visuals | Multi-monitor and host DPI behavior need platform CI | Medium | Implemented — Qt compile pending |
| 9 | Verify Qt target, offscreen smoke and Windows/Linux behavior | Qt 6.4+ build, CTest, smoke controls, platform matrix | Current host has no `Qt6Widgets`; defer only this verification | High | Blocked — Qt SDK unavailable locally |
| 10 | Update docs, inspect branch diff and prepare review | Separate implemented, host-dependent and kernel-planned behavior; branch review | Avoid claims that a full OS compositor exists | High | In progress |

## Dependency graph

`C11 scene contract -> C test -> Qt target integration -> desktop chrome -> panels / taskbar / workspaces -> window arrangement -> Qt and target validation -> docs and review`.

The first three stages have executable local evidence. CMake/UI integration is committed to the feature branch, but the Qt target has not been built in this environment because Qt 6 Widgets is unavailable.
