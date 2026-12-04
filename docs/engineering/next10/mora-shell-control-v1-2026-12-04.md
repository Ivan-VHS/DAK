# MORA shell orchestration v1 — NEXT-10 forecast

**Date:** 2026-12-04  
**Repository:** Ivan-VHS/DAK  
**Branch:** feat/mora-shell-control-v1  
**Goal:** Add a versioned, reversible MORA shell-control layer to the existing canonical browser shell, with automatic, hybrid and manual operation, fast profile switching, and an explicit boundary to native/kernel shell services.

## Known / Inferred / Unknown

- **Known:** `ecosystem/mora/` is the maintained browser/PWA shell; `ecosystem/mora/app.js` owns its workspace settings panel; `core.js` persists existing preferences; MORA desktop host is a separate Qt 6 host application.
- **Known:** DAK Stage 1 does not start a user session or kernel-owned compositor. The native host shell is not the kernel shell. Desktop session switching currently has a catalog/policy contract, not an implemented native session switcher.
- **Inferred:** A separate module and versioned config avoid breaking the existing preference schema and keep shell policy testable without DOM or host privileges.
- **Unknown:** Actual mobile-native MORA shell integration, native compositor/window/input service maturity beyond documented claims, runtime physical display/input signals on all target platforms.

## Ten-stage rolling horizon

| # | Outcome | Dependency / acceptance gate | Risk and contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Reconnaissance and integration map | Read AGENTS, NEXT-10, shell entry points, workspace UI, style system, tests and session-switch contract | Canonical entry paths differ between older docs and current tree; use actual tree | High | Verified |
| 2 | Versioned shell-control contract | Define bounded schema, defaults, enum allowlists, persistence key, compatibility and safety invariants; schema validates | Existing preference schema is v1; keep new config separate | High | Ready |
| 3 | Pure resolver module | Unit-test auto/manual/hybrid modes, breakpoint logic, environment normalization and field locks | Browser feature signals can be absent; fail to conservative defaults | High | Ready |
| 4 | Workspace control UI | Expose mode, visual profile, theme, responsive layout, density, navigation, window policy and locks | Existing workspace panel is dense; keep sections progressive and accessible | High | Predicted |
| 5 | Atomic quick reconfiguration | Resolve then apply a single bounded dataset/token update; persist prior state and support rollback | Storage unavailable or CSS token mismatch; preserve last-known-good state | Medium | Predicted |
| 6 | Responsive integration | React to viewport, pointer, keyboard, reduced motion and color-scheme changes; clean up listeners | Browser reference shell does not represent native OS capabilities | Medium | Predicted |
| 7 | Regression and adversarial tests | Invalid config, malformed storage, breakpoint edges, mode and lock matrix, rollback tests | Runtime/browser test environment may be absent; keep pure tests runnable with Node | High | Predicted |
| 8 | Visual and accessibility verification | Check MORA Light/Dark, touch targets, focus, reduced motion, contrast and responsive reflow | Color contrast must be tested on composed materials | Medium | Predicted |
| 9 | Native handoff specification | Document host/native adapter contract and capability boundary; no privileged operation claimed | Native/kernel services are not complete; mark native-only operations as planned | High | Predicted |
| 10 | Review and delivery | Review diff, run available tests, update docs and report branch/commit/evidence/gaps | GitHub-only edit access may limit local execution; report actual evidence only | High | Predicted |

## Scope and invariants

- One design identity: **MORA**. Visual influences: Cable (industrial/cybernetic robustness), Jack Harper (clean futuristic geometry), Ging Freecss (exploration and discovery), Shanks (quiet authority); historical interaction principles from Pocket PC / Windows Mobile 2003 and Windows XP are references, not compatibility constraints.
- MORA Light and MORA Dark are themes within the same identity. Presets are configuration profiles, not separate product brands.
- Auto mode follows the actual available window and input context, not a device label alone. Manual mode holds user-selected settings. Hybrid mode automatically adapts unlocked fields and preserves user-locked fields.
- User preference cannot override accessibility or minimum touch-target safeguards.
- Applying a profile is local, deterministic, reversible and non-privileged. It must never execute commands, change host services, drivers, firmware, kernel session, system power plan or hardware state.
- Kernel/OS shell switching remains unavailable until a native session manager, compositor, input/display/accessibility services and capability-checked transaction are implemented and verified.
