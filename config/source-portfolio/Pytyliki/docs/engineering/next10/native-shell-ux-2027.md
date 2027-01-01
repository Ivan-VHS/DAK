# Native Shell UX 2027 — NEXT-10

## Outcome
Improve the existing processor workbench's keyboard discoverability and visible focus while preserving its read-only diagnostics, native C11 measurement/report semantics and asynchronous execution behavior.

## Known / Inferred / Unknown
- **Known:** The supported desktop launcher is `desktop/pytyliki_desktop.py`; the older Win32 GUI source is superseded/opt-in and is not the default active target. The desktop calls existing diagnostic/measurement operations.
- **Inferred:** Explicit shortcuts, visible shortcut hints and focus outlines reduce interaction effort for repeat diagnostic workflows.
- **Unknown:** Tk focus and shortcut routing must still be confirmed across Windows DPI scaling and supported desktop themes.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Verify active UI target | Ensure no edits to superseded Win32 source | Launcher and build routing inspected | Legacy GUI must remain untouched | High | Complete |
| 2 | Preserve diagnostic command semantics | UI must remain a frontend only | Existing command callbacks unchanged | No synthetic telemetry or writable hardware controls | High | Complete |
| 3 | Add visible ttk focus treatment | Keyboard focus should differ from hover | Focus thickness/color configured | Platform theme may override a style detail | Medium | Implemented |
| 4 | Expose F5 / Ctrl+F5 / Ctrl+S / Ctrl+L | Make profile, suite, report and clear operations discoverable | Explicit labels and bindings map to current methods | Preserve disabled report-export state | High | Implemented |
| 5 | Keep long-running operations on existing execution path | Avoid GUI stalls or duplicate actions | Worker/scheduling code remains unchanged | Shortcut dispatch must not bypass busy guards | High | Preserved |
| 6 | Inspect disabled/empty/error action states | Ensure shortcuts cannot imply unavailable results | Review current guards and output messages | Add no fake data or completion state | Medium | Ready |
| 7 | Run UI and native diagnostic tests | Validate event routing and core behavior | CI test results | Requires supported Python/Tk/Windows environment | Medium | Ready for CI |
| 8 | Verify high-DPI and keyboard traversal | Visual behavior is platform-dependent | Runtime matrix on desktop hosts | Requires interactive Windows runner | Medium | Pending |
| 9 | Review read-only and report-export wording | Keep truthful boundaries | UI communicates measured/unavailable state | Do not alter the diagnostics contract | High | Pending |
| 10 | Resolve CI/review findings | Complete delivery gate | Green CI and review evidence | Supersede scope if backend changes needed | Medium | Pending |
