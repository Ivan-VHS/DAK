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
| 4 | Implement responsive Spectre-K presentation and interactive behavior | Stage 3 | Tasks, manual route nodes, themes, profiles, compact mode and local storage are implemented; helper-level checks pass | Full browser interaction still awaits a runnable MORA dependency graph | High | In progress |
| 5 | Add standalone MORA-hosted entry and home-screen route | Stage 4 | Standalone HTML, scoped CSS/JS and MORA home tile are present; the route imports only AETHER-local assets | Browser runtime still needs a real host/browser smoke test | High | In progress |
| 6 | Register the app in MORA's launcher/window path | Stage 4 | Registry, Tools channel, panel markup and window initializer are connected | Existing `category-shell.js` / `jora.js` imports are absent from the current main tree; window launch is therefore blocked at the baseline entrypoint | High | Blocked |
| 7 | Version the service-worker cache and document the scope/limits | Stages 5–6 | Cache v11 lists the new AETHER entry/CSS/JS; design boundary, app limits and missing-precache caveat are documented | Pre-existing missing precache entries still prevent offline-install verification | Medium | Verified |
| 8 | Add focused unit and contract tests | Stages 4–7 | Eight Node tests cover state validation, bounds, empty lists, profiles, accessible markup, MORA hooks and standalone assets; a dedicated Node CI job is added | Node test result awaits the CI run | High | In progress |
| 9 | Run syntax, focused Node tests and browser/MORA smoke checks | Stage 8 | Helper-level sanity check passed for state, limits, markup, CSS and integration hooks; GitHub CI has been triggered | Node CI and browser/MORA smoke are not yet complete; MORA dependency gap remains | Medium | In progress |
| 10 | Review branch diff, refresh forecast and open a draft review PR | Stage 9 | Draft PR [#373](https://github.com/Ivan-VHS/DAK/pull/373) opened against current main; 11 changed files reported; PR is mergeable but remains draft | CI and browser smoke are pending; do not merge until checks and human review | High | In progress |

## Safety and compatibility invariants

- Do not rename MORA or alter its global palette and canonical themes.
- Store only task and manually authored route-node data in the app-local browser profile.
- Do not present sample nodes or notes as GPS fixes, directions, ETAs or sensor output.
- Do not execute commands, launch processes or touch host devices.
- Keep the feature in a review branch; do not write to protected \`main\`.
