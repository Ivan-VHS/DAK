# NEXT-10 — Kaskad K3 workbench shell

| Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect the Tk workbench and exact K3 API | Preserve the actual desktop product boundary | Operands, add/subtract/multiply/compare, parser and representation inspections are covered | New screens require an updated route contract | High | Verified |
| 2. Add Reaper navigation and capability routes | Shell policy belongs to Reaper | Every workbench section has a validated route | Native Tk host is not yet importing Reaper | High | Ready |
| 3. Route pure arithmetic operations | K3 operations are exact and local | Add, subtract, multiply and compare are pure finite computations | Input limits remain host-side validation | High | Ready |
| 4. Add representation inspection routes | K3 representation is part of the product | Parse/format/canonical form, groups, valuation, depth and round-trip views exist | Exactness must remain visible in result presentation | High | Ready |
| 5. Preserve evidence boundaries | A software calculation is not a conjecture proof | Computation cannot promote theorem status | Formal proof remains a distinct evidence class | High | Ready |
| 6. Add report and preference approval | Exports and persistent settings are side effects | Explicit confirmation required | Host validates output destinations | High | Ready |
| 7. Run Reaper shell fixture | Validate contract syntax and behavior | Fixture passes in reference runtime | Reaper package unavailable locally in this run | Medium | Blocked |
| 8. Bind Tk panes to shell states | Required for actual visual integration | Operand/result panes consume shared route IDs | Requires host adapter implementation | Medium | Predicted |
| 9. Test boundary operands, accessibility and resizing | Exact integer input is user-facing | 120-character limit, keyboard and resize tests pass | Needs native UI test environment | Medium | Predicted |
| 10. Promote shell integration | Needs CI and rendered UI evidence | Reaper, Tk and exact arithmetic tests pass | Keep maturity partial until proven | High | Predicted |

## Known / Inferred / Unknown
- **Known:** The current desktop is a Tk K3 workbench with left/right operands, add/subtract/multiply/compare, exact result text, integer conversion, groups, representation depth, trailing zero valuation and round-trip validation.
- **Inferred:** Reaper can describe its route and action policy while the Tk host performs rendering and calls Kaskad's exact API.
- **Unknown:** The existing Tk entry point does not yet consume Reaper shell modules; this PR defines a contract and does not claim a rendered UI replacement.
