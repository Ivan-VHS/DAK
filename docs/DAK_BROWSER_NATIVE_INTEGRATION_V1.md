# DAK Browser — native integration v1

## Product boundary

DAK Browser is a first-party user-space application launched by Mora. The browser
chrome and its new-tab surface are native Qt Widgets. The web renderer is Qt
WebEngine (Chromium), kept in its own browser process/profile boundary. The
browser is not part of the freestanding kernel and does not gain kernel or host
device authority.

C++20 is compiled by the platform toolchain into native machine code. The
current DAK language profile does not include a qualified JVM, Java AOT toolchain
or Java desktop runtime. Therefore Java is not added as a required boot/session
dependency. Adding an unqualified JVM to the standard desktop path would make
browser availability depend on a runtime that the OS does not currently ship.
A future Java adapter must be optional, isolated and admitted only after its
runtime, packaging, memory limits and process boundary are tested.

The rendering engine is Chromium through Qt WebEngine, not Mozilla Gecko. This
implementation adopts familiar browser workflows (tabs, private sessions,
bookmarks, history, downloads, find-in-page and zoom) and DuckDuckGo as the
default search provider; it does not claim Gecko engine compatibility or full
DuckDuckGo Tracker Radar parity.

## Implemented integration

- CMake writes the executable to `release/bin/dak-browser`, the path checked by
  Mora's application catalogue, and installs it to `bin/dak-browser` under the
  chosen prefix (for the DAK image, `CMAKE_INSTALL_PREFIX=/usr` means
  `/usr/bin/dak-browser`).
- Mora launches the browser with `QProcess::startDetached`, without a shell,
  after verifying that the executable is inside the selected DAK repository root.
- The browser accepts one initial HTTP(S) URL and a `--kiosk` startup flag.
- The system-session launcher prefers `/usr/bin/dak-browser`; an explicitly
  configured `DAK_BROWSER` or legacy `DUCKOS_BROWSER` path is honored. Firefox
  ESR remains a fallback only when no browser override is configured and the
  native DAK binary is absent.
- The browser's own start page is rendered with native Qt Widgets, not an HTML
  document. Ordinary web pages continue to use the browser's web renderer.
- The browser frame uses layered dark glass surfaces, translucent borders,
  soft depth shadows and the DAK black/white/yellow palette.

## Browser capabilities already present

The browser engine/profile implementation includes persistent user data,
private in-memory profiles, tabbed browsing, bookmarks, bounded local history,
user-selected downloads, page search, zoom controls, HTTP(S)-only top-level
navigation, site media permission prompts and a YouTube-focused Tube workspace.
Private tabs use an in-memory cache and do not persist cookies.

## Build and verify

Build from the repository root:

```sh
cmake -S desktop-native -B build/desktop -DDAK_BUILD_BROWSER=ON
cmake --build build/desktop --target dak-browser dak-desktop
```

The browser target is enabled only when Qt 6 WebEngineWidgets is installed.
The target is emitted at `release/bin/dak-browser`; CMake installation places
the executable at `usr/bin/dak-browser` under the selected install prefix.
The DAK Live image installs `qt6-base-dev`, `qt6-webengine-dev` and
`qt6-qpa-plugins`, builds the browser in its chroot hook, installs it under
`/usr/bin`, and starts it from the `dak-session` script ahead of the Firefox
ESR fallback. Windows packaging verifies the WebEngine helper process, resource
archive and locale directory after `windeployqt`.

Repository integration tests include the application-catalogue gate: when the
browser binary exists at the expected path, the `mora-browser` entry must be
launchable as the native `browser` action; otherwise it remains visibly
`needs-build`. A successful host build is not evidence of a full DAK kernel
boot or of WebEngine runtime availability in every image profile.
