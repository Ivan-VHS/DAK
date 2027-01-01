# NEXT-10 — OPlague inspection shell

| Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect Slint desktop and OPlague boundaries | Confirm current scan/export behavior | Shell reflects device and driver evidence use | Host UI may have additional routes | High | Verified |
| 2. Add Reaper navigation contract | Keep presentation policy separate from OPL/OPLAG | Pages cover inventory, driver, package and evidence views | No direct renderer binding claimed | High | Ready |
| 3. Define read-only scan and comparison actions | OPlague must not mutate devices | Scan and candidate comparison are read-only | Device metadata can be incomplete | High | Ready |
| 4. Define export confirmation | Evidence export is user-visible side effect | Export blocked without explicit confirmation | Host adapter must validate destination | High | Ready |
| 5. Add driver-mutation deny tests | Enforces repository safety boundary | Install/enable/remove/execute all denied | Future safe operations require separate versioned approval | High | Ready |
| 6. Run Reaper fixture | Check syntax and decisions | Shell checks pass in reference runtime | Runtime checkout unavailable locally | Medium | Blocked |
| 7. Bind policy to Slint view state | Only after service bridge exists | UI shows maturity and empty/unknown state | Needs an approved IPC contract | Medium | Predicted |
| 8. Test large inventories and source provenance | Core workbench use case | Bounded paging and provenance assertions pass | Needs real dataset fixtures | Medium | Predicted |
| 9. Accessibility review of device tables | Evidence needs legible dense tables | Keyboard, screen-reader and contrast tests pass | Needs rendered native app | Low | Predicted |
| 10. Promote integration maturity | Requires host and CI evidence | PR records tests and UI bridge state | No driver mutation added | High | Predicted |

## Known / Inferred / Unknown
- **Known:** OPlague's desktop UI is Slint-based and has scan/export callbacks; the repository explicitly forbids driver/device mutation.
- **Inferred:** Reaper is appropriate for navigation/action policy while the native Slint host remains responsible for rendering.
- **Unknown:** Whether the current desktop event bridge can consume Reaper policy results without a new adapter.
