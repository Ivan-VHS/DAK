# DAK browser reference desktop

The browser shell contains built-in application windows for **«Вечерний курьер»** and **Pomni**.
The newspaper interface is bundled at newsroom/ and reads only from the local
DuckOS Newsroom API; it never calls publisher domains directly from the browser.

The browser preview contains a demonstration application window for **«Вечерний курьер»**. The bundled newspaper UI under `newsroom/` reads from the local DAK Newsroom API; the browser does not call publisher domains directly.

## Run the reference preview

From the repository root:

~~~sh
python -m http.server 4173 --directory desktop
~~~

Open `http://127.0.0.1:4173`.

## Optional local newsroom service

The historical service module retains the `duckos_services` Python package name for compatibility. It is a host-side service, not a kernel subsystem.

From the repository root:

~~~sh
PYTHONPATH=native/services python -m duckos_services news serve
~~~

The service listens on `127.0.0.1:8765`, reads public RSS/Atom sources and refreshes its local cache. It is safe to start the browser UI without the service; the newsroom reports an unavailable source instead of inventing headlines.

## Reference-preview interactions

- Ctrl+K — application and command search.
- Sidebar, dock and search open the newsroom demo.
- Theme and Reduce Motion are local preview settings.
- News search, category tabs, unread filter, saved articles, manual refresh and original-publisher links are available inside the demo.

## Pomni — local tasks and notes

## Visual provenance

- Ctrl+K / Cmd+K opens the unified command palette; Ctrl+Space is an alternative.
- Right-click an app shortcut for contextual actions. Closing an app panel offers a short Undo action.
- The quick-control strip exposes local appearance, focus, motion, zoom, dock and workspace-preview settings.
- Modal sheets announce dialog semantics, contain Tab/Shift+Tab focus and restore focus to the launch control when closed.
- In the command palette, ArrowDown enters results; ArrowUp/ArrowDown, Home and End move through actions; Escape returns to search, then closes the palette.
- The browser shell respects the operating system's `prefers-reduced-motion` setting and keeps a visible keyboard focus indicator.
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
