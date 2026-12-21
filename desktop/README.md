# DAK browser reference desktop

**Status:** legacy browser preview. This directory is not the newer Qt 6 host-native Mora application, not a kernel compositor and not a desktop session launched by the current Stage 1 kernel.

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

CPU/GPU/RAM/SSD cards in this browser preview are illustrative values, not host telemetry. News source status and publication timestamps come from RSS/Atom responses and are separate from device measurements.

## Visual provenance

The repository's `assets/readme/duckos-*.webp` captures document this previous browser preview. They must not be presented as screenshots of the newer Qt 6 native Mora shell. A current native-shell capture belongs in the native Mora documentation only after it is produced from the actual application.
