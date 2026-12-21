# DAK Desktop Shell

The browser shell contains a built-in application window for **«Вечерний курьер»**.
The newspaper interface is bundled at newsroom/ and reads only from the local
DAK Newsroom API; it never calls publisher domains directly from the browser.

## Native desktop target

This `desktop/` directory is a browser preview, not the native desktop
application and not a WebView wrapper. The product desktop is the Qt 6 Widgets
application in `desktop-native/`; it creates native windows and controls and
does not embed a browser.

Build the native desktop from the repository root:

```sh
cmake -S desktop-native -B build/desktop-native -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop-native --config Release
```

The native target requires CMake 3.21+ and Qt 6.4+. Keep this browser preview
clearly labelled as a preview; do not package it as the native shell or infer
host hardware telemetry from its demonstration cards. Native UI styling follows
the shared [audio-derived tonal UI contract](https://github.com/Ivan-VHS/Reaper/blob/main/docs/UI_UX_2026_CONVERGENCE.md).


## Start the desktop

From the repository root:

    python -m http.server 4173 --directory desktop

Open http://127.0.0.1:4173. Select «Новости» in the sidebar or dock, or press
Ctrl+K and search for «Вечерний курьер».

## Start live news

In a second terminal, from the repository root:

    PYTHONPATH=native/services python -m duckos_services news serve

The service listens on 127.0.0.1:8765, fetches free public RSS/Atom sources on
startup and refreshes every five minutes. It keeps the last successful cache
under ~/.local/state/duckos/news-cache.json. It is safe to start the UI without
the service; the newsroom explains how to connect instead of showing invented
headlines.

## Shell actions

- Ctrl+K — app and command search.
- Sidebar, dock, and search all launch «Вечерний курьер».
- Theme and Reduce Motion remain shell settings.
- News search, category tabs, unread filter, saved articles, manual refresh,
  and original-publisher links are available inside the app.

The CPU/GPU/RAM/SSD cards on the home screen remain demonstration values. The
Newsroom is separate: its source status and publication times come from real
RSS/Atom responses and are not represented as host telemetry.


## Shell UX

- Ctrl+K / Cmd+K opens the unified command palette; Ctrl+Space is an alternative.
- Right-click an app shortcut for contextual actions. Closing an app panel offers a short Undo action.
- The quick-control strip exposes local appearance, focus, motion, zoom, dock and workspace-preview settings.
- The mobile service and native kernel APIs are not implied by this browser preview. See docs/DAK_SHELL_UX_STANDARD_V1.md for the 55-item feature ledger and native gates.


## MORA cinematic desktop

The browser preview now opens in the MORA cinematic workspace: a local SVG scene,
desktop shortcuts, categorized launcher, app dock, Kyiv clock, local task list,
calendar and a thirteen-scene wallpaper collection. Existing app IDs, the file
workbench, newsroom and command palette remain the host integration points.

For art direction, run the local server from the repository root and open
/tools/mora-art/. The artboard offers wallpaper previews, aspect-ratio framing,
safe-area/grid overlays, overlay lighting controls and browser print/export.
Run node tools/mora-art/validate.mjs to validate the local wallpaper pack and
shared design tokens.

This remains a browser preview. The native Qt application is the host desktop
and kernel compositor support remains a separate implementation boundary.
