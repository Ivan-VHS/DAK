# NEXT-10 — BLACKLINE desktop system surfaces

**Task:** blackline-desktop-system-surfaces-v1  
**Repository:** Ivan-VHS/DAK  
**Branch:** feat/blackline-desktop-system-surfaces  
**Outcome:** Integrate ten distinct BLACKLINE desktop views and profile layouts into the existing DAK native Qt shell with a tested C profile contract.

## Known / Inferred / Unknown

- **Known:** desktop-native/ is an existing Qt 6 host-native desktop target; it owns the application catalog, package-bound process launcher, file workbench, native hardware panels and host diagnostics.
- **Known:** the native desktop is not currently a kernel-launched DAK session; kernel compositor, device and host UI are separate boundaries.
- **Known:** DAK has C11 and C++20 targets, a native-desktop workflow and C theme-validation tests.
- **Inferred:** the ten supplied screen concepts are intended as distinct shell surfaces and selectable design profiles, not ten simultaneously open windows.
- **Unknown:** target GPU/provider availability, installed Qt SDK and branch CI outcome until the workflow completes.

## Forecast

| # | Stage / outcome | Dependency and evidence gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Reconcile desktop architecture, ownership, build and safety contracts | Read repository engineering agreement, desktop/backend docs, CMake, entry point and native UI | Keep unconnected kernel/driver functionality gated | High | Verified — source inspection complete |
| 2 | Add ten profile definitions and a C11 validation contract | All IDs/layouts unique; malformed input and each definition covered by regression tests | Correct profile metadata if contrast validation rejects it | High | Verified locally — strict C11 + ASan/UBSan passed |
| 3 | Integrate profile registry into the Qt shell | Native executable creates BlacklineShellWindow; profiles change palette, sidebar, dock, density and initial surface | Preserve Qt target and current process launch policy | High | Implemented in branch; remote build pending |
| 4 | Implement ten functional desktop surfaces | Navigation reaches each surface; app catalog, file workbench, launcher and hardware panels use current APIs | Do not fabricate package, network or sensor providers | High | Implemented in branch; Qt compile pending |
| 5 | Preserve host telemetry and privilege boundaries | System screen uses host facts; terminal rejects arbitrary commands; controls do not fake device authority | Mark absent providers Unknown/read-only | High | Implemented; regression review pending |
| 6 | Persist local preferences, workspace presets and event history | Reload restores settings; event history remains bounded at 100 entries | Stay in per-user QSettings scope | Medium | Implemented; runtime check pending |
| 7 | Run native build, catalog, smoke and platform CI | Linux CTest/catalog checks and Windows compilation pass | Qt SDK unavailable locally; use branch CI as evidence | High | CI pending |
| 8 | Review scaling, keyboard navigation, contrast and profile consistency | Validate minimum window, shortcut reachability, focus and target-size contract | Adjust layouts if clipping occurs | Medium | Predicted |
| 9 | Reconcile docs and task language manifest | Documentation matches implementation and host/kernel boundaries | Do not call a preview or sample a live provider | High | Implemented in branch |
| 10 | Review branch diff and open a reviewable PR | No unrelated source changes; report actual CI and commit evidence | Do not merge, release or deploy without a separate request | High | In progress |

## Execution evidence

The C profile contract was compiled with -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror and AddressSanitizer/UndefinedBehaviorSanitizer. The ten-profile regression executable passed. Qt 6 is not installed in this local execution environment, so native C++ compilation must be confirmed by branch CI before full verification.
