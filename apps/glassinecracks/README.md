# Glassinecracks

**Glassinecracks** is the light-theme browser application in the Ivan-VHS portfolio. Its canonical DAK application ID is `dak.browser`; `mora-browser` and `web-browser` are aliases, not separate apps. It is designed as a native desktop window with an embedded Qt WebEngine page renderer.

## Current implementation

- Native Qt 6 Widgets browser chrome; the application UI is not an HTML/CSS/JavaScript shell.
- Multiple tabs, address/search field, back, forward, reload and home actions.
- Local bookmarks stored through QSettings.
- HTTPS-first host resolution and search fallback.
- Main-frame navigation is restricted to HTTP, HTTPS and about:. Non-web schemes such as file:, javascript:, data: and ftp: cannot be entered as top-level destinations.
- Downloads require an explicit save-path selection before acceptance.
- A persistent profile stores browser data and cache in the platform application-data directory.
- Light editorial surfaces, frosted/translucent chrome, signal-yellow action and focus accents.

## Build

Requires Qt 6.5 or newer with the Widgets and WebEngineWidgets components.

~~~sh
cmake -S apps/glassinecracks -B build/glassinecracks -DCMAKE_BUILD_TYPE=Release
cmake --build build/glassinecracks --parallel
ctest --test-dir build/glassinecracks --output-on-failure
~~~

On Windows the executable is located at build/glassinecracks/Glassinecracks.exe; on Linux it is build/glassinecracks/Glassinecracks.

## Security and maturity boundaries

This is the first native browser foundation, not a claim of a hardened browser. It does not yet implement an extension system, private profiles, enterprise policy sync, credential vault, phishing reputation service, content-blocking rules or full permission UI. Site JavaScript is enabled for normal web compatibility. Review the Qt WebEngine security advisories and keep the Qt runtime updated before distributing builds.

The application does not access DAK kernel privileges directly. Network and storage isolation beyond the browser process are host/OS responsibilities until a qualified sandbox provider is connected.
