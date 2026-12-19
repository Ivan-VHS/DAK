# DAK Gaming Center — NEXT-10 forecast

**Task:** unify the native Mora gaming surface, catalogue every game project found in DAK history, and expose truthful project/PR navigation without pretending unfinished titles are playable.  
**Base:** `main` at `4b1e2047cd7cdff469b3c6df82656a5b7cdbedbc`.  
**Working branch:** `feat/dak-gaming-center-library-v1`.

## Known / Inferred / Unknown

- **Known:** Mora currently maps `mora-boost` to a performance-preferences dialog and `illidia` to a generic string collection. There are no game binaries or installed game slots in the `main` tree.
- **Known:** Potreby (PR #659), Arcade DX (PR #663), Arcade1B DX core (PR #662), and Ponble host integration (PR #646) exist on unmerged branches. PR #659 is still draft and its latest run includes failures/queued checks. PR #663 is open with multiple failing repository checks; it does not claim a Duck-native launch path. PR #646 explicitly says title selection-to-process launch is not implemented.
- **Known:** the canonical Potreby playable roster is Ivan and Mora. The 15-fighter expansion in its current draft PR is not treated as an approved roster change.
- **Known:** ORBITAL BREACH is a one-button orbital extraction/bullet-hell concept, but its named branch currently points to the `main` commit and there are no source files for it.
- **Inferred:** Illidia should open the library tab and Mora Boost should open performance preferences within one shared Gaming Center.
- **Unknown:** whether a later game PR will merge, whether .NET host prerequisites are installed on a target Duck system, and when a qualified game launch adapter will be available.

## Rolling horizon

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect app routing, game-related branches/PRs, contracts, tests and repository rules | Establish accurate project inventory before editing | Paths, branch SHAs, PR states and existing mappings recorded | Repository history may contain unmerged proposals; label them separately | High | Verified |
| 2 | Define a versioned game catalogue and explicit maturity states | UI needs one source of truth; games must not appear launchable without evidence | Schema and catalogue distinguish review, external-pending and planned; all current launchable flags false | Avoid importing proposal data as approved product scope | High | Ready |
| 3 | Add a bounded C contract guard for game IDs/status/launch claims | Repository agreement requires a meaningful C implementation anchor for executable-source changes | C regression covers valid and invalid IDs, status values and launchable-state rejection | Keep the guard narrow; do not duplicate JSON parsing | High | Predicted |
| 4 | Add a QtCore C++ catalogue loader with size/count/URL checks | Native UI should never trust arbitrary local manifest content | Loader tests cover canonical manifest, duplicate IDs, invalid URL, malformed and oversized input | Reject the catalogue visibly rather than silently falling back | High | Predicted |
| 5 | Turn Mora Gaming Center into a two-tab UI: Games and Performance | Current dialog only stores preferences; games are missing | Library cards display title, genre, maturity, summary and source/PR actions; no fake Play action | Preserve existing local preference semantics | High | Predicted |
| 6 | Route Illidia and Mora Boost into the same center with contextual default tab | Keep one canonical gaming surface | Illidia opens Library; Mora Boost opens Performance; repository root is passed explicitly | Preserve unrelated app launch mappings | High | Predicted |
| 7 | Add schema-backed Python regression and update native catalogue checks | Keep the catalogue and desktop registry synchronized | Schema tests, catalogue expectations and C/C++ tests pass | Use existing project dependencies; no broad framework additions | High | Predicted |
| 8 | Verify UI smoke/accessibility and inspect external-link handling | New cards are interactive user-facing UI | Offscreen native smoke and bounded HTTPS-only link checks | Qt runtime may not be available in the editor environment; CI remains authoritative | Medium | Predicted |
| 9 | Run targeted CI for the proposal and repair only proven regressions | A green result is required before completion claim | New PR checks record exact conclusions; no test weakening or unrelated cleanup | Main branch may have unrelated existing failures; distinguish them clearly | Medium | Predicted |
| 10 | Review complete diff and publish a focused PR, keeping game PRs unmerged | Deliver the center without accepting unverified game branches | PR links to game source PRs; no unrelated game PR merged | Do not merge if checks fail or conflicts arise | High | Predicted |

## Non-goals and safety boundaries

- Do not execute game binaries from catalogue metadata.
- Do not add arbitrary shell commands, install runtimes, download external archives, or alter host settings.
- Do not merge Potreby, Arcade DX, Arcade1B DX or Ponble PRs as part of this catalogue task.
- ORBITAL BREACH is shown only as a concept until real source and build evidence exist.
- Performance controls remain local preferences; they are not claimed to change scheduler/GPU/driver hardware state.

## Reforecast trigger

After the catalogue contract, native loader, UI integration and CI results, update this horizon from the observed repository state. Any game PR merge, runtime qualification or playable build is a separate evidence gate.
