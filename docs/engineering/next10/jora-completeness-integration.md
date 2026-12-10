# NEXT-10: DAK integration for Jora completeness

## Outcome

Expose Reaper's Jora completeness audit and safe repair planner through the DAK user-space workbench. Keep Reaper as the generator and semantic authority; DAK remains the UI/store, package trust and platform boundary.

## Known / Inferred / Unknown

- **Known:** DAK contains a Reaper workbench bridge that uses fixed argument vectors, `shell=False`, bounded output and timeouts.
- **Known:** DAK Jora documentation describes the generator as a scaffold builder, not a package manager or native DAK app runtime.
- **Known:** Current DAK kernel/user-space implementation does not provide the complete loader/process/package foundation required for native DAK applications.
- **Inferred:** The existing workbench adapter is the narrowest safe integration point.
- **Unknown:** The checked-in DAK CLI/test import paths and the locally materialized Reaper checkout may differ from the current federation metadata; integration must report unavailable capability instead of silently switching sources.

## Rolling stages

| # | Stage / deliverable | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Confirm canonical DAK CLI and workbench ownership | Repository audit | Actual entry point, imports and tests agree | Multiple compatibility packages exist | Medium | Ready |
| 2 | Define a versioned JSON bridge contract | 1 and Reaper command | Request/report fields and exit semantics are stable | Keep adapter user-space only | High | Predicted |
| 3 | Extend ReaperWorkbench with audit and repair-plan calls | 2 | Fixed argv, shell=False, timeout, bounded output | Preserve current methods | High | Predicted |
| 4 | Validate project and requirements paths | 3 | Reject symlinks, non-files and unsafe roots | Do not broaden file access | High | Predicted |
| 5 | Add `dakos reaper jora audit` and `repair` routing | 3–4 | Machine-readable CLI, no automatic `--apply` | Existing parser variants may be divergent | Medium | Predicted |
| 6 | Add explicit opt-in repair action in desktop workflow | 3–5 | Dry-run default; confirmation required before writes | UI source may be separate/older | Medium | Predicted |
| 7 | Add bridge and CLI regression tests | 3–5 | Verify argv, shell=False, error propagation and no implicit apply | Align tests to canonical DAK package | Medium | Predicted |
| 8 | Add DAK capability reporting and maturity display | 3–7 | Jora audit shown as user-space capability; not kernel feature | Avoid OS-native readiness claims | High | Predicted |
| 9 | Update Jora integration/release docs | 2–8 | Ownership and blocker boundaries accurate | Do not mutate Reaper sources here | High | Predicted |
| 10 | Cross-repository verification and federation review | 7–9 | Exact Reaper revision, test evidence, reviewed diff | Existing pin may not yet include feature | Medium | Predicted |

## Invariants

- No DAK kernel, driver, device, package-manager or privilege changes.
- Never execute generated Reaper sources or helper programs in the bridge.
- DAK does not duplicate Reaper's semantic generator or requirements engine.
- Repair is dry-run unless the user explicitly selects apply.
- Missing Reaper capability is surfaced as blocked/unavailable, never silently emulated.

## Execution log

- Repository reconnaissance completed for DAK main, Reaper copy, CLI, tests and federation metadata.
## Execution log

- Located the bounded user-space bridge at `tools/compat/duckos/desktop/reaper.py` and its CLI at `tools/compat/duckos/cli.py`.
- Added guarded `jora_audit` / `jora_repair` calls, `dakos reaper jora audit|repair` routing, path checks, a 120-second timeout and capability detection.
- Added bridge/CLI regression tests and updated the DAK Jora integration documentation.
- Added draft PR [#375](https://github.com/Ivan-VHS/DAK/pull/375). Its Python and integration workflows were queued at the last inspection; no pass result has been observed yet.
- **Known dependency:** DAK does not duplicate Reaper's quality engine. The new capability remains unavailable until the materialized `projects/reaper` checkout is updated to a revision carrying `reaper/jora_quality.py` and Jora's audit/repair dispatch.
- **Not yet verified:** canonical test import mapping, full DAK CI, and end-to-end invocation against the updated Reaper checkout.
- **Next ready stages:** reconcile CI/test import findings, then update the DAK federation pin/checkout through the project's accepted source-linking workflow after Reaper is accepted.
