# NEXT-10 — Spectre-K / AETHER-WIN03 integration

**Date:** 2026-12-04  
**Repository:** \`Ivan-VHS/DAK\`  
**Base:** \`main\` at \`223862d8d723ac69b122ca257073cf029777c5ea\`  
**Branch:** \`feat/spectre-k-aether-win03-20261204\`

## Known / Inferred / Unknown

- **Known:** MORA's canonical global design contract is Imperial Noir & Glass with a fixed black/white/gold shell palette. A separate app may own its content presentation but must not rewrite MORA shell tokens.
- **Known:** The existing browser MORA page and module live under \`ecosystem/mora/\`; \`app.js\` owns the app registry, extension panel markup and window creation.
- **Known:** The current \`app.js\` contains an undefined colour identifier: it declares \`DAK_ACCENT\` while the registry reads \`DUCK_ACCENT\`.
- **Known:** The checked-out MORA web entrypoint references \`category-shell.js\`, \`jora.js\`, \`i18n.js\` and \`news-feed.css\`, which are absent from the \`main\` tree. The service-worker precache list also names missing assets.
- **Inferred:** A self-contained AETHER entry page is necessary to provide a runnable path without masking unrelated missing MORA dependencies.
- **Unknown:** Whether the external CI environment has an alternate generated MORA asset bundle or a maintained browser runner not represented in the repository tree.
- **Unknown:** Whether the existing MORA native Qt host will consume this HTML-based app surface. This task targets the existing browser compatibility/PWA surface only.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect MORA contracts, source tree, CI and NEXT-10 procedure | None | Relevant paths, import graph, design contract and test entrypoints inspected | Re-scope if a separate canonical surface is discovered | High | Verified |
| 2 | Decide application boundary: Spectre-K is AETHER-local, not a MORA theme | Stage 1 | Written scope preserves MORA global palette and shell identity | Avoid palette leakage and duplicate app identities | High | Verified |
| 3 | Define bounded state model and separate app module | Stage 2 | Tasks/routes, four profiles, light/dark and compact modes have explicit validation and bounds | Invalid stored data must normalize safely | High | Verified |
| 4 | Implement responsive Spectre-K presentation and interactive behavior | Stage 3 | App supports task lifecycle, manual route nodes, theme/profile/layout switching and local state | Avoid unsafe HTML interpolation and false route telemetry | High | In progress |
| 5 | Add standalone MORA-hosted entry and home-screen route | Stage 4 | Direct page loads only local AETHER assets and can return to MORA | Keep direct path usable while MORA imports are absent | High | Predicted |
| 6 | Register the app in MORA's launcher/window path | Stage 4 | Registry definition, channel exposure, panel markup and initializer are connected | The existing module graph remains blocked by missing baseline files | High | Predicted |
| 7 | Version the service-worker cache and document the scope/limits | Stages 5–6 | Cache key and assets include AETHER; docs state existing precache caveat | Pre-existing missing precache entries may still fail install | Medium | Predicted |
| 8 | Add focused unit and contract tests | Stages 4–7 | State validation, capacity, empty lists, safe markup, entrypoint and MORA hooks are covered | No DOM implementation in Node tests; keep browser test separate | High | Predicted |
| 9 | Run syntax, focused Node tests and browser/MORA smoke checks | Stage 8 | Exact commands/results recorded; no claim beyond tested runtime | Browser runner and missing MORA dependencies may block full smoke | Medium | Predicted |
| 10 | Review branch diff, refresh forecast and open a draft review PR | Stage 9 | Narrow diff, no main write, draft PR and unresolved blockers documented | Never merge or release without review/approval | High | Predicted |

## Safety and compatibility invariants

- Do not rename MORA or alter its global palette and canonical themes.
- Store only task and manually authored route-node data in the app-local browser profile.
- Do not present sample nodes or notes as GPS fixes, directions, ETAs or sensor output.
- Do not execute commands, launch processes or touch host devices.
- Keep the feature in a review branch; do not write to protected \`main\`.
