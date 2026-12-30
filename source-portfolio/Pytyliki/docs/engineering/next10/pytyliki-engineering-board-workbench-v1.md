# Pytyliki engineering-board workbench

## Outcome
Restyle the existing supported desktop workbench (Tk host adapter over the verified CLI) with off-white surfaces, black structural rules, cobalt interaction accents and red warning status. Do not change the native measurement CLI, processor mechanisms or evidence model.

## Ten-stage forecast
1. Update the existing host adapter's semantic palette. Status: implemented in branch.
2. Restyle the output/log pane. Status: implemented in branch.
3. Preserve worker queue and CLI invocation behavior. Status: pending diff review.
4. Run supported workbench CLI contract tests. Status: pending.
5. Run native C11 core tests relevant to command output. Status: pending.
6. Verify disabled/missing CLI state remains clear. Status: pending.
7. Check Windows DPI scaling and keyboard focus. Status: pending native execution.
8. Confirm this remains a compatibility UI over the canonical native core. Status: preserved by scope.
9. Capture an actual Windows run with CLI connected. Status: pending; current preview is illustrative.
10. Review and merge after required CI. Status: pending.

## Known / inferred / unknown
- Known: CMake identifies this Python desktop file as the supported workbench over the verified CLI; the historical Win32 GUI is disabled by default.
- Inferred: palette-only changes preserve the worker/CLI contract.
- Unknown: native Win32/Tk rendering and font metrics on real Windows until executed there.
