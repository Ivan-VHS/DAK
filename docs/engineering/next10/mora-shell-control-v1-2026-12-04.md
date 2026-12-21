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
| 2 | Versioned shell-control contract | Bounded v1 schema, defaults, enum allowlists, storage key, compatibility and accessibility precedence | Separate from legacy preference schema; parity test keeps schema and resolver aligned | High | Implemented |
| 3 | Pure resolver module | Auto/Hybrid/Manual, 14 independently selectable fields, breakpoint logic, environment normalization and per-field locks | Missing browser signals fall back to conservative defaults | High | Implemented |
| 4 | Workspace control UI | Control panel exposes modes, four visual profiles, all 14 fields, locks, reset and import/export | Large control set is scrollable and grouped; test narrow widths | High | Implemented |
| 5 | Atomic quick reconfiguration | Resolve one bounded config and apply root dataset tokens; persist config separately; reset/import/export for recovery | This is a presentation transaction, not an OS/session rollback | Medium | Implemented in browser shell |
| 6 | Responsive integration | Viewport, orientation, pointer, motion/transparency and color-scheme changes re-resolve the shell | Browser signals do not expose all physical/native input and power states | Medium | Implemented in browser shell |
| 7 | Regression and adversarial tests | Test schema parity, malformed storage, breakpoints, modes, locks, accessibility precedence and presentation application | GitHub Actions is the verification authority; no local checkout was available | High | Added; CI pending |
| 8 | Visual and accessibility verification | Add responsive CSS and preference safeguards; verify screenshots, composed contrast and real assistive technology | Visual and device-level QA still required | Medium | Partial; QA pending |
| 9 | Native handoff specification | Document required host/session/compositor/input/display/accessibility capabilities and transactional safety | Native/kernel shell session switching is not implemented | High | Specification complete |
| 10 | Review and delivery | Review changes, run CI, create reviewable PR and report exact evidence and limitations | Do not merge while checks are pending or failing | High | In progress |

## Scope and invariants

- One design identity: **MORA**. Visual influences: Cable (industrial/cybernetic robustness), Jack Harper (clean futuristic geometry), Ging Freecss (exploration and discovery), Shanks (quiet authority); historical interaction principles from Pocket PC / Windows Mobile 2003 and Windows XP are references, not compatibility constraints.
- MORA Light and MORA Dark are themes within the same identity. Presets are configuration profiles, not separate product brands.
- Auto mode follows the actual available window and input context, not a device label alone. Manual mode holds user-selected settings. Hybrid mode automatically adapts unlocked fields and preserves user-locked fields.
- User preference cannot override accessibility or minimum touch-target safeguards.
- Applying a profile is local, deterministic, reversible and non-privileged. It must never execute commands, change host services, drivers, firmware, kernel session, system power plan or hardware state.
- Kernel/OS shell switching remains unavailable until a native session manager, compositor, input/display/accessibility services and capability-checked transaction are implemented and verified.


## Implementation evidence

- `ecosystem/mora/shell-control.js` provides the pure, versioned resolver and presentation adapter.
- `ecosystem/mora/app.js` connects the resolver to the existing Control workspace; user choices remain independent of the legacy preference contract.
- `ecosystem/mora/styles.css` implements theme/profile accents, material modes, responsive layouts, window modes, dock positions/sizes, icon grammar, typography and window chrome.
- `ecosystem/mora/service-worker.js` precaches the resolver and rotates the cache namespace.
- `tests/mora-shell-control.test.mjs` covers the policy; its schema-parity test compares every selectable field and hybrid lock field against the JSON Schema.
- `docs/MORA_SHELL_CONTROL.md` defines the platform principles, field behaviors and native capability boundary.

**Verification boundary:** repository writes were made through GitHub. No local runtime or mobile hardware was available in this session. GitHub Actions status is checked separately and must be reported from its live result.
