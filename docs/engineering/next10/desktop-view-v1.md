# NEXT-10 — DAK desktop semantic view v1

## Known / Inferred / Unknown

**Known**
- DAK already has a Reaper desktop policy, Qt native desktop, compositor/shell executables, desktop capability broker, IPC and Mora theme contract. This task adds a semantic desktop view and strengthens control accessibility validation.

**Boundary**
- The Reaper model does not replace Qt rendering, kernel services or the compositor. Desktop effects remain capability-gated. No kernel privilege or policy bypass is exposed by the view.

**Unknown**
- The native toolkit and exact renderer path exercised in every supported deployment.
- Whether platform accessibility APIs and full input routing are available on all targets.
- No pixel-level or end-to-end host integration is claimed by a semantic Reaper view model.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect desktop policy, native host and theme contract | Identify current shell, host and capability boundaries | Existing Reaper desktop policy, Qt host, C theme contract | Keep host/kernel maturity distinct | High | Verified |
| 2 | Add desktop surface catalog and semantic node tree | Give the native host a stable view contract | 13 desktop surfaces and 14 semantic nodes | Do not duplicate existing window policy | High | Implemented |
| 3 | Add interactive-control accessibility validator | Enforce name, minimum target and visible focus in C | C regression vectors for valid and invalid controls | Keep validation independent of Qt runtime | High | Implemented |
| 4 | Run DAK native theme tests | Prove the new C contract compiles and passes | dak-mora-theme-contract CTest | Toolchain must be available | High | Pending |
| 5 | Bind semantic roles to Qt widgets | Replace parallel hard-coded labels with tested mappings | Qt desktop smoke test and per-view assertions | Do not alter public window/IPC ABI | Medium | Predicted |
| 6 | Connect taskbar, launcher and notifications | Use existing session and notification services | Native host event tests | Services may have incomplete targets | Medium | Predicted |
| 7 | Wire file manager and quick settings | Reuse the existing file workbench and preference APIs | File dialog and settings host tests | Do not persist transient presentation state | Medium | Predicted |
| 8 | Verify accessibility and focus restoration | Connect visible focus to actual native controls | Keyboard-only and screen-reader test matrix | Platform API support varies | Medium | Predicted |
| 9 | Verify compositor and multi-monitor behavior | Use native output/window services only where admitted | Native multi-output integration tests | Hardware target not guaranteed | Low | Predicted |
| 10 | Publish native host support matrix | Record proven Qt/platform paths separately | CI logs, screenshots and rollback note | No kernel compositor claim without boot evidence | High | Predicted |

## Current milestone

The local semantic view source and regression fixtures have been added to the task branch. A Reaper executable was not present in the current execution environment, so runtime checks are still pending; no test pass is claimed here. Native rendering and host event dispatch remain later integration stages.
