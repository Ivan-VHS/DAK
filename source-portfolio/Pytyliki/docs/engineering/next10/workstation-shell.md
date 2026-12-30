# NEXT-10 — Pytyliki workstation shell

| Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect workstream map and native workstation surface | Establish ownership | Shell pages reflect processor/native role | New app ids may emerge | High | Verified |
| 2. Add Reaper page and capability routes | Shell policy belongs to Reaper | Unknown pages fail closed | No renderer binding claimed | High | Ready |
| 3. Add per-page allowed actions | Keeps inspection and execution distinct | Read-only actions separated from confirmed host work | Host contracts may need follow-up | High | Ready |
| 4. Add hardware write denial rules | Prevents policy escalation | MMIO, DMA, firmware and driver actions denied | Native capabilities still require Pytyliki implementation | High | Ready |
| 5. Add positive/negative Reaper fixtures | Protects policy semantics | Test file covers route and action matrix | Reference runtime unavailable in local runner | Medium | Ready |
| 6. Run Reaper checks | Validates syntax and policy | Runtime fixture passes in CI | External dependency/runtime setup | Medium | Blocked |
| 7. Bind desktop host navigation | Follows inspected host contract | Workspace uses existing desktop entry point | Current host implementation is a compatibility adapter | Medium | Predicted |
| 8. Add keyboard and accessibility navigation | Required for full shell adoption | Keyboard-only and high contrast tests | Needs rendered UI evidence | Low | Predicted |
| 9. Validate target profiles and telemetry states | Prevents invented hardware values | Missing data stays unknown | Real hardware unavailable | Medium | Predicted |
| 10. Promote shell integration maturity | Requires host and CI evidence | PR checks and UI evidence attached | Keep partial until proof exists | High | Predicted |

## Known / Inferred / Unknown
- **Known:** Pytyliki owns native mechanisms; the current workstation entry point is desktop/pytyliki_desktop.py; hardware discovery defaults to read-only.
- **Inferred:** A Reaper shell contract can standardize navigation without moving native work into Reaper.
- **Unknown:** Exact set of rendered panels and whether the existing host can load these Reaper contracts directly.
