# NEXT-10 — Desktop device-change admission policy

**Task:** make the desktop driver's change-availability indicator match the actual host-side authorization requirements.

## Known / Inferred / Unknown

- **Known:** the inventory includes only an allow-listed set of device classes, but currently reports `state_change_allowed=true` for each row regardless of elevation.
- **Known:** the actual SetupAPI operation independently requires operator confirmation and an elevated administrator session.
- **Inferred:** the UI can incorrectly advertise a state-changing control to a standard user; this is a policy/UI mismatch, not an authorization bypass in the existing mutation path.
- **Unknown:** which device classes and host security products are present on any particular user's machine.

## Rolling stages

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect native hardware inventory, setter and test | Establish existing admission gates | SetupAPI path and test contract reviewed | None | High | Verified |
| 2 | Add a small C11 policy function | Use DAK's required C implementation anchor for a code task | Explicit allow/deny result enum and bounded inputs | Keep it a policy predicate, not a Windows API wrapper | High | Ready |
| 3 | Compute elevation once for inventory | Avoid per-device token queries | Availability flag uses admin state and valid identity | Token query may fail; fail closed | High | Predicted |
| 4 | Recheck class, identity, elevation and explicit confirmation at action time | UI state is not authorization | Operation denies each failed prerequisite | Keep final SetupAPI class check | High | Predicted |
| 5 | Add exhaustive admission truth-table tests | Verify each denial reason | C11 tests cover positive and all negative gates | None | High | Predicted |
| 6 | Update native hardware tests | Existing assertion assumes every row is actionable | Tests no longer assume elevated rights | Windows-only environment may be required for enumeration | High | Predicted |
| 7 | Integrate the C source into the desktop target | Ensure one implementation is used | C11 compile and link | Qt build dependency | High | Predicted |
| 8 | Run host-independent policy tests | No physical device required | CTest result | Build runner availability | High | Predicted |
| 9 | Run native desktop hardware-adapter tests | Verify platform integration | CI on supported OS | Windows runner availability | Medium | Predicted |
| 10 | Review diff and PR checks | Release gate | No new device scope or privilege escalation | No local checkout in this environment; CI is authoritative | High | Predicted |

## Invariants

- Device discovery remains read-only.
- Only the pre-existing safe device classes can be shown as change-capable.
- The UI flag is informational; every state-changing operation re-evaluates identity, class, elevation and operator confirmation immediately before SetupAPI.
- No automatic driver installation, firmware change, power/clock tuning or security-control reduction is introduced.
