# OPlague Brutal Evidence Desk

## Outcome
Refresh the native Slint workbench to the off-white / black-rule / cobalt / red engineering-board visual language while preserving read-only device inspection and existing evidence semantics.

## Ten-stage forecast
1. Restyle the Slint palette and surfaces. Status: implemented in branch; Slint compile pending.
2. Preserve all callbacks, properties and component IDs. Status: pending static diff review.
3. Keep device discovery read-only. Status: unchanged in Rust adapter; pending tests.
4. Keep unavailable metrics explicitly unknown. Status: unchanged; pending test review.
5. Verify all warning/error and selected states remain distinguishable. Status: pending visual test.
6. Run cargo fmt and Slint compile. Status: pending CI.
7. Run OPlague core and hardware adapter tests. Status: pending CI.
8. Validate Windows native packaging. Status: pending CI.
9. Capture real Windows native screenshot and DPI variants. Status: pending; current preview is illustrative.
10. Review scope, evidence maturity and merge gates. Status: pending.

## Known / inferred / unknown
- Known: apps/desktop uses Slint 1.19 and Rust discovery callbacks; hardware discovery reports actual availability and is read-only.
- Inferred: a token-only Slint restyle should preserve the existing callback and property contract.
- Unknown: final cross-platform font metrics until native build and screenshot capture.
