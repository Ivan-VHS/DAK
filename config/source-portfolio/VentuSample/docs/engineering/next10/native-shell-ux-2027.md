# Native Shell UX 2027 — NEXT-10

## Outcome
Bring the separately constructed, active CINEFORGE Qt dialog under the same accessibility and target-size contract as the main VentuSample window. Preserve local deterministic WAV rendering and current pack/export behavior.

## Known / Inferred / Unknown
- **Known:** `src/cineforge_dialog.cpp` is the active dialog included by the desktop build; the similarly named `cineforge_window.cpp` is not part of this target. Shared defaults are implemented in `src/ui_ux.cpp`.
- **Inferred:** Applying the shared defaults to the dialog closes the gap between the main window and a secondary workflow.
- **Unknown:** Actual widget metrics, translations and offscreen rendering still need Qt runtime verification.

## Ten stages

| # | Stage / outcome | Dependency and reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm active dialog build path | Avoid changing an unused window implementation | Root CMake target references the active dialog source | Do not update the unused source file | High | Complete |
| 2 | Map all CINEFORGE inputs and output controls | Every form field needs a meaningful accessible name | Prompt, BPM, bars, pack size, seed, key, rate, format, output and status mapped | No change to parameter ranges or defaults | High | Complete |
| 3 | Apply shared Qt accessible defaults | Reuse existing helper, avoid duplicate toolkit logic | Dialog calls applyAccessibleDefaults | Helper only affects widgets under the dialog | High | Implemented |
| 4 | Improve title and generation action wording | Make the offline behavior apparent | Accessible window name/description and clear action label | Preserve exact pack-generation behavior | High | Implemented |
| 5 | Extend widget-level regression test | Test real Qt controls, not source-string snapshots | Names, focus policy and min target heights asserted | Headless backend is required in CI | High | Implemented |
| 6 | Register offscreen CTest environment | Ensure deterministic test startup | QT_QPA_PLATFORM=offscreen on the test | CI Qt platform plugin must be installed | High | Implemented |
| 7 | Run Qt build and test suite | Validate compiler and widget assertions | CMake build/CTest results | No Qt SDK execution in current environment | High | Ready for CI |
| 8 | Verify CINEFORGE runtime on desktop | Confirm layout at high DPI and narrow windows | Manual smoke on Windows/Linux desktop | Requires GUI host | Medium | Pending |
| 9 | Check keyboard and assistive-technology semantics | Validate actual accessible tree | Screen-reader and keyboard review | Toolkit/OS-specific differences | Medium | Pending |
| 10 | Resolve review/CI findings | Delivery gate | Green CI and resolved review | Do not change audio export semantics | Medium | Pending |
