# MORA Experience v1

**Status:** implemented host-shell increment on `feat/mora-experience-2027-wave1`.

This increment turns a selected subset of the 2027 experience backlog into working controls in the DAK browser-hosted MORA desktop. These preferences affect the host UI only; they do not claim kernel, compositor, device, cloud-sync or privileged-service capabilities.

## Implemented in this increment

| Experience area | Delivered behavior | Source of truth |
|---|---|---|
| Adaptive composition | Bento, feed, kanban and compact-table layouts | `desktop/shell-ux.js`, `desktop/shell-ux.css` |
| Density | Comfortable, compact and presentation density | Versioned local preferences |
| Appearance | Dark, light and local-time scheduled themes | `desktop/experience-contract.js` |
| Accessibility | High-contrast and reduced-motion preferences | Shell data attributes and semantic CSS |
| Focus | Quiet-canvas mode hides secondary navigation and nonessential panels | Shell presentation state |
| Workspace profiles | General, code, media, reading and presentation presets | Pure profile contract |
| Command access | Searchable command palette, settings actions and keyboard shortcuts | Existing MORA palette extended with new actions |
| Quick access | Context-menu pinning with a persistent quick-action strip | Local preference store |
| Undo | Existing reversible shell actions remain available through the status toast | Shell UX adapter |
| Portability | Versioned JSON preference export/import with schema normalization and a 64 KiB input limit | `dak.mora.preferences.v2` |

The existing shell already provided a command palette, context actions, reduced-motion behavior, a focus timer, preference backup and an undo toast. This increment consolidates those capabilities under a version-2 preference contract and adds the missing layout, density, schedule and profile controls.

## Use

- Open the command palette with `Ctrl+K`; open the expanded settings sheet with `Ctrl+,`.
- Select **Вид** for Bento / feed / kanban / table.
- Select **Плотность** for comfortable / compact / presentation.
- Select **Тема** and choose dark, light or schedule. The schedule uses the device's local clock and supports windows that cross midnight.
- Right-click an application entry to pin or unpin it.
- Export or import `dak-mora-settings.json` from the settings sheet. Imports are normalized against the current contract; unknown layout/theme values are not accepted.

Preferences stay in browser `localStorage`. Importing settings does not import files, accounts, credentials or application data.

## Verification

Run the DAK Node test suite:

```sh
npm test
```

The new `tests/mora-experience-v1.test.mjs` verifies script syntax, time-based theme decisions, overnight schedule handling, preference normalization, profile presets, script load order and the presence of the corresponding layout styles.

## Deliberate non-claims

This is a UI/host-shell increment, not an implementation of all 90 backlog items. Realtime collaboration, AI tool execution, cloud synchronization, passkeys, billing, remote sharing, background sync, telemetry, device haptics, 3D previews and native OS window management require separate trusted services or platform adapters. They remain unimplemented until those dependencies and their security boundaries exist.
