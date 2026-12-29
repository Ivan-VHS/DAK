# NEXT-10 — VentuSample Lobster Noir Theme

**Task:** apply the requested coffee / coral / black / bordeaux / graphite palette to the VentuSample Qt workstation.  
**Primary workstream:** domain-integration engineering (product UI only).  
**Branch:** `feat/ventusample-lobster-noir-theme`.

## Rolling horizon

| # | Stage / outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect the native theme, dialogs, artwork and UI contract | Read the existing theme source, Qt shell, local dialogs, UI/UX contract and tests | Some surfaces may be drawn outside Qt stylesheets | High | Verified |
| 2 | Define semantic Lobster Noir tokens and contrast pairs | Exact five user-provided colors mapped to page, surface, accent, selection, border and text roles | Graphite is deliberately a quiet border, never a focus indicator | High | Verified |
| 3 | Add a native palette profile and make it the default | `Theme::LobsterNoir`, default ID and exact palette assertions | Preserve legacy palette API and choices | High | Implemented |
| 4 | Wire the shell, theme selector and settings migration | Main-window QSS, five-color brand stripe, Lobster selector and old-default migration | Preserve Light/Dark and environment override | High | Implemented |
| 5 | Unify secondary dialogs and animated brand artwork | Audio Suite, CineForge, Stochastic Routing and banner use shared semantic colors | Keep processing and worker behavior untouched | High | Implemented |
| 6 | Update product artwork and documentation | Hero SVG, README and product-specific theme contract | Keep shared IVHS Triad contract unchanged | High | Implemented |
| 7 | Refresh palette and contrast regressions | Native palette and UX tests assert new defaults and accessible foregrounds | Build may reveal Qt/toolchain differences | High | Implemented |
| 8 | Run native build and targeted CTest checks | Qt workstation build plus UI material, motion and UX tests | Connector can write code but may not provide a local compiler | Medium | In progress |
| 9 | Inspect complete branch diff and check data-visualization boundaries | 13-file compare reviewed; former blue/red dialog overrides no longer match in repository code search; DSP and measured-data files remain untouched | Visual runtime review still depends on desktop CI | High | Verified |
| 10 | Open PR and inspect GitHub CI evidence | [PR #483](https://github.com/Ivan-VHS/VentuSample/pull/483) opened; workflow runs are queued | Report only completed CI conclusions | Medium | In progress |

## Known / Inferred / Unknown

- **Known:** VentuSample is a Qt 6 Widgets workstation; the shared theme is provided by `src/mora_theme.hpp` and `MainWindow::applyTheme()`. Several secondary dialogs had their own hard-coded blue/red styles.
- **Known:** the canonical UI/UX guidance requires preserving waveform, spectral, meter and measured-data colors.
- **Inferred:** the previous persisted `imperial` value often represents the former first-run default; this branch migrates that value while leaving explicit Light/Dark choices alone.
- **Unknown:** whether Qt 6 and a C++ toolchain are available in this execution environment, and whether all platform-specific visual checks pass.
