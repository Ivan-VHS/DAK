# kaskad brutal research workbench v1

## Outcome
Refresh only the existing desktop presentation to the light engineering-board system: warm-white workspace, sharp black borders, cobalt selection/action and restrained red warning. Domain calculations and records remain untouched.

## Acceptance horizon
1. Update the existing palette tokens. Status: implemented in branch.
2. Restyle the text/result surface. Status: implemented in branch.
3. Preserve all event handlers and domain entry points. Status: pending diff review.
4. Run existing positive/negative input tests. Status: pending.
5. Check boundary-length and malformed input cases. Status: pending.
6. Verify keyboard focus and readable selection states. Status: pending.
7. Launch the desktop adapter on Windows. Status: pending.
8. Check 100%, 125% and 150% scaling. Status: pending.
9. Capture a true native Windows screenshot. Status: pending; current preview is illustrative.
10. Review and merge only after appropriate checks. Status: pending.

## Known / inferred / unknown
- Known: the UI is an existing host compatibility adapter; the domain API and calculations stay unchanged.
- Inferred: token-only restyling leaves the existing workflow behavior intact.
- Unknown: exact native widget rendering at every Windows DPI until executed on Windows.
