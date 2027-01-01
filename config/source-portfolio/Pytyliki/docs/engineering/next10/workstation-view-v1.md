# NEXT-10 — Pytyliki Station workstation view v1

## Known / Inferred / Unknown

**Known**
- The Reaper workstation policy already enumerates processor, ISA, benchmark, memory, telemetry, static source review, QCS, trace, snapshot, report and settings surfaces. Generic native mechanisms remain owned by the Pytyliki native track.

**Boundary**
- The view model only projects existing screens and capabilities. It does not probe hardware itself, execute reviewed source, tune clocks/voltages or write drivers/firmware.

**Unknown**
- The native toolkit and exact renderer path exercised in every supported deployment.
- Whether platform accessibility APIs and full input routing are available on all targets.
- No pixel-level or end-to-end host integration is claimed by a semantic Reaper view model.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect existing workstation policy and native ownership | Read current Reaper workstation policy and hardware boundary | Existing screen/action/capability table and tests | Do not duplicate native probes | High | Verified |
| 2 | Add a semantic workstation tree | Need a structured shell for the existing surfaces | 12 screen mappings and 12 view nodes | Keep the UI read-only by default | High | Implemented |
| 3 | Verify navigation-to-capability parity | Prevent UI routes from outgrowing policy | Navigation tests call screen_valid and screen_capability | If Reaper runtime unavailable, keep tests pending | High | Written; not run |
| 4 | Add real host rendering adapter | Semantic nodes need pixels and input | Native host build plus per-screen screenshots | No host toolkit evidence yet | Low | Predicted |
| 5 | Wire bounded measurement actions | Reuse only existing admitted host capabilities | Tests for scope, thermal and user approval | Never call hardware from UI thread | Medium | Predicted |
| 6 | Add focus and screen-reader tree export | Accessibility must match actual rendered controls | Tab-order and accessible-name tests | Native host support unknown | Medium | Predicted |
| 7 | Add responsive layouts | Large processor and memory tables need reflow | Narrow/wide viewport fixtures | Preserve complete data via scroll or sheets | Medium | Predicted |
| 8 | Add offline source/evidence inspectors | Static review and provenance already exist | Negative tests: no source execution or write | Do not invent a complete compiler/backend | High | Predicted |
| 9 | Run the workstation integration matrix | Combine Reaper view and native core tests | Reaper checks plus native C11 suite | No hardware target can be assumed | Medium | Predicted |
| 10 | Publish host maturity and release notes | Separate semantic contracts from built adapters | Versioned docs, test logs and rollback note | Do not claim hardware support without target evidence | High | Predicted |

## Current milestone

The local semantic view source and regression fixtures have been added to the task branch. A Reaper executable was not present in the current execution environment, so runtime checks are still pending; no test pass is claimed here. Native rendering and host event dispatch remain later integration stages.
