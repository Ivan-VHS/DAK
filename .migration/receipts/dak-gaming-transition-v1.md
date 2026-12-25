# DAK gaming-session transition migration receipt v1

**Status:** PARTIAL — pure lifecycle planning is represented in Reaper.
**Target:** `DAK/gaming/reaper_transition_policy.rpr`
**Compatibility source retained:** `DAK/gaming/policy.py`
**Related existing policy:** `DAK/gaming/session.rpr`

## Ported behavior

The Reaper module models the six documented gaming-session events, the allowed lifecycle states, idempotent event/state pairs, transition destinations, action plans and identity input validation. It returns plans only and always marks execution as not performed. Process management, priority changes, CPU affinity, clocks, GPU settings, drivers, power profiles and registry changes remain outside its authority.

## Source defect discovered

The Python implementation applies `SAFE_ID = ^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$` to event names, while its event names contain underscores (for example `game_detected`). The Python tests expect those names to work. This is an internal contract inconsistency. The Reaper port uses a closed explicit event allowlist, so the documented transitions are accepted; this is a corrective behavior, not byte-for-byte parity with the current Python guard.

## Not yet migrated

- JSON catalog loading and validation for the 66 gaming rules.
- Provider-evidence assessment and schema validation.
- CLI, file access and catalog path safety.
- Runtime consumer switch and differential execution against Python.
- Native provider authentication and any actual system mutation.

The existing Python module and the existing DAK Reaper session resource policy remain unchanged.

## Retirement gate

Keep Python until the source defect is resolved/versioned, the Reaper tests run in CI, golden transition and malformed-input cases pass, the provider-evidence and catalog surfaces are ported, and the actual DAK planner consumes the Reaper policy without granting it native system authority.
