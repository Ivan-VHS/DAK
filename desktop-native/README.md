# Glassinecracks

Glassinecracks is DAK's native user-space browser. It is launched by Mora as a separate process and uses Qt 6 WebEngine (Chromium) for web content and Qt Widgets for the browser chrome. It is not a kernel subsystem and does not embed a web UI into Mora.

## Product direction

**Glassinecracks — Privacy, freedom, control.**

The visual system combines the three previous light concepts into one IVAN VHS direction:

- Warm glassine-paper white, pearl and soft graphite surfaces.
- DAK signal yellow for focus and primary actions, with restrained electric-blue and coral signal details.
- Layered translucent panels, fine scanlines, analog timecode details and soft reflections.
- Native Qt controls; the Chromium document renderer is used only for actual web content and the browser's internal start page.

The browser identity is Glassinecracks. The existing Mora catalogue ID mora-browser and executable name dak-browser remain stable for compatibility with existing DAK package and launcher contracts.

## Current implementation

| Capability | State |
|---|---|
| Chromium navigation, address/search bar, tabs, back/forward/reload | Implemented |
| Local bookmarks and bounded browsing history | Implemented |
| User-confirmed downloads | Implemented |
| Private tabs with non-persistent cookies and memory cache | Implemented |
| Per-tab find and page zoom | Implemented |
| DuckDuckGo private search default | Implemented |
| Tube workspace around the official YouTube player | Implemented |
| Glass Spaces: Personal, Work, Research, Shopping | Implemented as separate persistent WebEngine profiles |
| Request-level blocklist for a bounded set of known third-party trackers | Implemented; list is deliberately conservative and not a full ad-blocking list |
| Global Privacy Control request header (Sec-GPC: 1) | Implemented and user-toggleable |
| Tracking-parameter removal for known URL parameters | Implemented on main-frame navigation |
| Fire Button: clear history, cookies, HTTP cache, visited-link state and open tabs across persistent spaces | Implemented; preserves bookmarks and downloaded files |
| Per-site permission prompts for camera and microphone; other feature permissions denied by default | Implemented |
| Native Mora launch route with package-root and symlink checks | Implemented |
| Firefox WebExtensions compatibility | Not implemented by Qt WebEngine |
| Firefox-style per-site Total Cookie Protection | Not implemented; Glass Spaces isolate separate user contexts, not every top-level site into its own jar |
| Comprehensive ad blocking / cookie-consent automation | Not implemented |
| WebRTC local-interface reduction and canvas-read restriction on Qt 6.6+ | Implemented as partial hardening; may affect sites that rely on local WebRTC candidates or canvas readback |
| Full browser fingerprint normalization | Not implemented |
| Password/passkey vault, encrypted cross-device sync, built-in translation, Reader Mode | Not implemented |
| VPN, Email Alias and data-broker removal services | Not implemented; they require independent services and product/legal review |

The UI does not display synthetic protection statistics. The Privacy Center shows the request-block count reported by the active interceptors for the current browser process.

## Privacy behavior

The request interceptor currently applies a small checked-in host deny-list to requests for known third-party analytics/ad endpoints and adds Sec-GPC: 1 when GPC is enabled. The browser also limits WebRTC to public interfaces and, on Qt 6.6+, disables canvas readback as partial fingerprint-surface hardening. It does not claim that every tracker is blocked. Some domains serve both tracking and essential product functions; the initial rule set is intentionally bounded, and exceptions should be added only with a regression test.

The URL cleaner removes a fixed set of common advertising and campaign identifiers (such as utm_*, gclid, fbclid and msclkid) from main-frame navigations. It preserves unrelated query parameters.

Glass Spaces each have an independent persistent WebEngine profile directory, so cookies and storage are not shared between Personal, Work, Research and Shopping. A private tab instead creates a transient profile with memory cache and non-persistent cookies. These are browser-context boundaries, not OS user accounts.

The Fire Button asks before acting. It clears the history managed by Glassinecracks, cookies, HTTP cache, WebEngine visited-link state and open tabs for the persistent spaces. It preserves bookmarks and files already downloaded. This first implementation does not claim to securely erase every storage artifact or data held by the operating system, DNS resolver, websites, network operator or downloaded files.

## Build

Qt 6.4 or newer with Qt6::WebEngineWidgets is required.

From the repository root:

~~~sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_BROWSER=ON
cmake --build build/desktop --target dak-browser dak-desktop
cmake --install build/desktop --prefix "$PWD"
~~~

The browser is installed at release/bin/dak-browser[.exe]. Mora exposes the catalogue item as Glassinecracks and launches the binary only when it exists as a non-symlink executable inside the selected DAK package root. Launching is user initiated; no shell interpreter or elevated privileges are used.

When Qt WebEngine is unavailable, CMake skips the optional browser target and the Mora catalogue reports that the browser needs to be built.

## Verification status

The repository change adds source, build wiring, catalogue metadata and this specification. A GitHub branch update is not a successful native build. The browser and DAK desktop still require a Qt WebEngine-capable CMake build and runtime smoke tests on the intended host before being marked build-verified or release-verified.
