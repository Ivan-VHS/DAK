# NEXT-10 — Mora Native Shell / Pytyliki

**Task:** Add the native responsive geometry contract and apply the shared three-zone shell to the supported Pytyliki Workbench.

## Known / Inferred / Unknown

- **Known:** The supported UI is `desktop/pytyliki_desktop.py`; it invokes `pytyliki-workbench-cli` through bounded local subprocess calls.
- **Known:** `src/win_gui.c` is a historical disabled GUI and must not be used as the current desktop entrypoint.
- **Known:** The workbench remains read-only and measurements stay bounded.
- **Inferred:** Panel geometry can be computed in C11 and passed through the existing CLI without a new runtime.
- **Unknown:** Native UI behavior across all desktop DPI/font combinations requires host screenshots.

## Rolling NEXT-10

| # | Outcome / gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|
| 1 | Inspect supported Tk UI, C11 workbench CLI and CMake targets | Keep legacy Win32 source disabled | High | Verified |
| 2 | Define responsive three-zone geometry and collapse order | Preserve a minimum central workspace | High | Verified |
| 3 | Implement C11 panel planner and boundary tests | Reject invalid or too-narrow viewport | High | Verified |
| 4 | Expose planner through explicit CLI option | Existing profile/suite argument contracts remain unchanged | High | Verified |
| 5 | Validate native JSON in Python and keep a safe fallback | Never trust malformed CLI geometry | High | Verified |
| 6 | Compose navigation, work area and read-only inspector in Tk | Do not block current async CLI workflows | High | In progress |
| 7 | Bind inspector to CLI readiness, repetitions and report state | Avoid static or invented telemetry | High | Ready |
| 8 | Run CTest and Python tests; inspect CMake target graph | Windows-specific UI checks remain host-dependent | Medium | Ready |
| 9 | Verify read-only policy, app manifest and desktop packaging | Do not use historical GUI or privileged operations | High | Ready |
| 10 | Review diff and open PR | Do not merge with failing checks | High | Ready |

## Implementation evidence

The live workbench receives panel geometry via `pytyliki-workbench-cli --shell-layout --width N`; the new C11 function returns an explicit, validated JSON contract. The UI uses a conservative fallback when an older/missing CLI does not expose the option.
