# Visual Surface Rollout 2027

## Objective

Give every accessible product a coherent, modern working environment without flattening product identity or changing application behavior. The common interaction language is:

- clear page, surface, raised-surface and overlay roles;
- strong readable typography and tabular numerals for measured data;
- compact, predictable navigation and command surfaces;
- consistent focus, selection, disabled, loading, empty, error and success states;
- keyboard-first operation, visible focus and reduced-motion support;
- responsive layouts that collapse secondary rails before clipping primary work.

The shared Duck / MORA family uses graphite, white and signal yellow. A product with a documented identity keeps its own palette while adopting the same component geometry and accessibility contract.

## Repository rollout

| Repository | Surface adapter in this rollout | Coverage |
|---|---|---|
| DAK | `desktop/visual-finish-2027.css` | Browser-native Duck / Mora shell, navigation, Dock, app catalogue, file manager, settings, quick controls, notifications, terminal, command palette, dialogs and overlays. The native QML theme already exposes the same dark signal-accent direction; this pass does not claim the browser stylesheet reaches QML windows. |
| Pytyliki | `desktop/pytyliki_desktop.py`, `src/ui_theme.h`, `src/mora_theme.h` | Tk workbench palette and native Win32 presentation tokens. Telemetry remains a separate data-domain color; errors remain semantic. |
| Reaper | `reaper/ui_theme.py`, `design-system/mora/{tokens.css,components.css}`, `applications/memento/styles-theme-2027.css` | Native Tk light/dark/MORA defaults, shared MORA web tokens and window chrome, MEMENTO PWA light/dark surfaces. Optional atmospheric themes and MEMENTO note-category colors remain available. |
| OPlague | `ui/app.slint` | Legacy Slint surface accent is aligned. The primary `apps/desktop/ui/app.slint` already uses the dark / yellow MORA direction. The read-only evidence and action contracts are unchanged. |
| SAM | `ui/visual-finish-2027.css` | Web control room: sidebar, navigation, cards, metrics, queue tables, filters, safety notes and responsive/focus states. |
| Kaskad | `desktop/triad_theme.py` | Default native Tk triad aligns with Duck / MORA. All optional user theme presets are retained. |
| VentuSample | `src/mainwindow.cpp` | Existing Qt palette and shared `applyTheme()` remain the source of truth; the decorative brand stripe now follows the selected theme and Lobster Noir only appears when explicitly selected. |
| Kungen | `mkdocs.yml`, `docs/assets/css/quiet-prism-surface-2027.css` | Documentation UI loads its existing accessibility rules and receives a Quiet Prism refinement for navigation, reading hierarchy, tables, code, admonitions, search and responsive content. Violet / Haze Grey / Porcelain / Raven identity is preserved. |

## Review links

- [DAK #838](https://github.com/Ivan-VHS/DAK/pull/838)
- [Pytyliki #744](https://github.com/Ivan-VHS/Pytyliki/pull/744)
- [Reaper #1108](https://github.com/Ivan-VHS/Reaper/pull/1108)
- [OPlague #607](https://github.com/Ivan-VHS/OPlague/pull/607)
- [SAM #199](https://github.com/Ivan-VHS/SAM/pull/199)
- [Kaskad #490](https://github.com/Ivan-VHS/Kaskad/pull/490)
- [VentuSample #592](https://github.com/Ivan-VHS/VentuSample/pull/592)
- [Kungen #195](https://github.com/Ivan-VHS/Kungen/pull/195)

All changes are isolated on review branches; the default branches have not been overwritten. Pull requests are drafts and are currently reported as mergeable by GitHub, but their merge state is not yet stable.

## Acceptance before merge

1. Capture every primary workspace and secondary window at 100%, 150% and 200% display scaling where supported.
2. Review dark and light themes; verify that theme selection updates the entire window, including title chrome, menus, dialogs, inspectors and overlays.
3. Visit each navigation destination and catalogue category; verify active, hover, focus, selected, disabled and empty states.
4. Exercise every settings group, input, checkbox, select, slider and confirmation dialog.
5. Review long tables, lists, logs, file metadata, overflow, scrolling and truncation.
6. Check narrow layouts, high contrast/forced colors, keyboard-only operation and reduced motion.
7. Run each repository's native build, test suite and UI smoke tests, recording screenshots and results in the corresponding pull request.

## Verification boundary

The source diffs and stylesheet links have been inspected. CSS brace balance and the primary HTML/MkDocs stylesheet references were checked. The light/dark Reaper foreground/background pairs were checked against a 4.5:1 contrast threshold.

Native application builds, browser screenshot review, Tk/Qt/Win32/Slint runtime smoke tests and repository CI have **not** been executed in this rollout. Treat the work as implementation-ready for review, not as runtime-verified release output.

The rollout is presentation-only: do not alter file operations, permissions, merge policy, system calls, project persistence, audio processing, driver inventory, evidence collection or any other product capability as part of visual refinement.
