# NEXT-10 — Mora application shell

## Outcome
Make the Mora shell's application/page routing and approval rules explicit in Reaper, and add a small tested C11 geometry boundary for the existing Qt desktop host. Do not claim process launch for built-in panels when the manifest marks it unimplemented.

| Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect Mora manifest, Qt host and DAK policy | Defines the current app universe | All manifest IDs and launch maturity captured | Future app additions need manifest sync | High | Verified |
| 2. Add Reaper route catalog and page permissions | Needed for a single shell route authority | Unknown IDs and pages fail closed | No host runtime binding yet | High | Ready |
| 3. Add explicit app/workbench launch policy | Manifest separates panels from host workbenches | No auto execution; allowlist and user confirmation required | Actual process launch remains host-owned | High | Ready |
| 4. Add C11 responsive geometry contract | Qt host needs stable layout metrics | Width boundaries and flags validated | Native host may later require extra profiles | High | Ready |
| 5. Add C11 boundary regression tests | Prevent layout contract drift | C test covers narrow/medium/wide and invalid inputs | CMake toolchain unavailable here | High | Ready |
| 6. Run Reaper source checks | Validate policy grammar | Mora checks execute through the current runtime | Runtime binary/package unavailable in this run | Medium | Blocked |
| 7. Build Qt desktop and C11 target | Validate native host integration | CMake build and CTest pass | Needs desktop SDK on connected runner | Medium | Blocked |
| 8. Bind native window to resolved layout | Host-specific integration follows current source review | No duplicate geometry constants in UI | Requires screenshot review | Medium | Predicted |
| 9. Validate keyboard, touch, high contrast and reduced motion | Shell interaction requirements | Accessibility checklist passes | Needs target Windows display profiles | Low | Predicted |
| 10. Release and promote app-shell maturity | Requires all prior evidence | PR checks and host evidence attached | Keep maturity partial until then | High | Predicted |

## Known / Inferred / Unknown
- **Known:** Mora lists 33 built-in app panels, five native host apps and five ecosystem workbenches. Built-in panel entries declare native process launch as not implemented. Qt6/C++20 desktop host already exists; DAK's native desktop project declares C11.
- **Inferred:** Reaper can act as the policy source while C11 delivers deterministic layout metrics to Qt.
- **Unknown:** Which route/page states are currently rendered by each individual Mora panel. This increment doesn't connect the contracts to all visual controls.
