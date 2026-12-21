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

The CPU/GPU/RAM/SSD cards on the home screen remain demonstration values. The
Newsroom is separate: its source status and publication times come from real
RSS/Atom responses and are not represented as host telemetry.

## Pomni — local tasks and notes

Open Pomni from the DuckOS application launcher. Create, edit, search, tag and complete tasks; create notes; filter active/completed entries; and export/import a JSON backup. Records are stored in the browser's local storage under a versioned key. Import is size- and record-bounded, validated, and requires confirmation before replacing current entries. No network, host filesystem, process, notification or privileged access is used. Clearing browser storage removes the local data, so keep exported backups.
