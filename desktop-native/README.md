# Mora Browser

Mora Browser is a separate, native user-space browser for Duck, built on Qt 6 WebEngine (Chromium). It is intentionally launched as its own process. The Mora Qt desktop does not embed HTML/WebView windows.

## Features

- Chromium web navigation with tabs, popup-to-tab handling, back/forward/reload and address-bar search.
- Local bookmarks and bounded browsing history.
- User-confirmed downloads with an explicit save location.
- Private tabs with transient in-memory cache and non-persistent cookies.
- Find-in-page and per-tab zoom controls.
- Tube mode: a custom black/white/DAK-yellow viewing workspace, YouTube search, official privacy-enhanced embed player, and a local Watch Later list.
- Camera and microphone permissions are prompted per request; other web features are denied by default.
- Only HTTP and HTTPS navigation is accepted. The browser does not claim anonymity, does not bypass platform restrictions and does not remove YouTube advertising.

The browser profile is stored under the host user's application-data directory. Private tabs do not write their cookies or browsing history to the persistent profile; network requests remain visible to sites and network operators.

## Build

Qt 6.4 or newer with the WebEngineWidgets development component is required for the optional `dak-browser` target.

From the repository root:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_BROWSER=ON
cmake --build build/desktop --target dak-browser dak-desktop
cmake --install build/desktop --prefix "$PWD"
```

On Windows, use the same CMake flow with a Qt 6 kit that includes WebEngineWidgets. The installed browser executable is placed in `release/bin/dak-browser[.exe]`. Mora registers it only when that executable is present and resolves inside the DAK repository. The desktop launches it with QProcess' detached-process API and without a shell.

When Qt WebEngine is unavailable, the browser target is skipped and the application catalogue shows the browser as requiring a build rather than exposing a non-functional launch action.

## YouTube behavior

Tube mode is a presentation layer around the official YouTube service. Searching opens the real YouTube results page; selecting a video uses `youtube-nocookie.com`'s official embed player. Age restrictions, sign-in, ads, content availability and YouTube's own policies are unchanged. Videos saved to Watch Later are stored as IDs in the local Mora Browser settings.

## Maturity

This is a host-native browser application, not a kernel or compositor feature. Its source is integrated into the DAK native desktop build and application catalogue. A working executable still requires a local Qt WebEngine toolchain and an install step.
