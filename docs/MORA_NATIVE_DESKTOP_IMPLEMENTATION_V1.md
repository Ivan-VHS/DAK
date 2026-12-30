# MORA Native Desktop — DAK

**Product:** Duck  
**Desktop shell:** Mora  
**Native host:** Qt 6 Widgets / C++20  
**Delivery surface:** `desktop-native`  
**Status:** host-native desktop implementation; not yet a kernel-owned compositor session.

## Visual source and adaptation

This native shell adopts the useful visual grammar of the connected Figma launcher reference, **Reaper2 — Launcher / Desktop / 2026**, and reconciles it with DAK's MORA / BLACKLINE shell standard and the existing local `mora/theme.json` contract.

The Figma file currently available to the connected workspace is a launcher reference, not a file titled “Mora OS”. It is not treated as the canonical Mora source document. Its practical patterns are adapted: top application identity and search, persistent navigation, central application catalogue, category/context information and explicit installation/session status.

The native desktop uses Mora's black/graphite foundation, warm signal-gold primary actions, white text and fine borders. Text and interaction states remain readable without relying on blur or wallpaper. The QSS is a native Qt style sheet; no WebView, remote font, network asset or browser runtime is required.

## Shell composition

The Qt host has one coherent root composition:

1. **Top system bar:** Mora identity, global app search, notification access, quick settings, host/Continuum status and local time.
2. **Left application rail:** Start/catalogue, Home/Studio/Play/System local workspace profiles, built-in app shortcuts and the four connected product workbenches when present in the native catalogue.
3. **Central workspace:** contextual page title, focus mode, featured launch actions, category selector and the responsive native application grid.
4. **Right Orbit rail:** catalogue grouping summary, honest host-session boundary and quick-start actions.
5. **Single dock:** Start plus shortcuts resolved only against the existing native application catalogue.

The older duplicate vertical catalogue and its second dock have been removed from the main-window composition. The Qt window retains a single central widget, a single catalogue grid and one dock.

## Interaction

- `Ctrl+K` or `Ctrl+Space`: open the native application launcher.
- `Ctrl+Shift+F`: toggle focus mode; `Escape` leaves focus mode.
- `Alt+1` through `Alt+4`: switch the local Home, Studio, Play and System catalogue views.
- `F11`: toggle full screen.
- `Ctrl+Q`: quit the native host window.

Search and category selection filter the existing `ApplicationCatalog`. Workspace switching changes the current catalogue context and is stored as a local UI preference. These workspaces do not claim to move kernel-owned top-level windows or to create isolated compositor desktops.

Every launcher card retains the existing maturity semantics: `NATIVE`, `READY`, `INSTALLED` or `NOT PORTED`. External workbench launches continue through the existing fixed-target `ApplicationLauncher` and require a user-initiated action. The shell does not execute manifest command strings or pass commands to a shell interpreter.

## System truth and boundary

- The shell is a Qt 6 host-native application. Window movement, activation and lifecycle are still owned by the host operating system.
- The current Duck kernel stage does not yet own this GUI session, input router, display service or compositor.
- System counters remain provider-backed. Unknown or unavailable host values are not fabricated.
- The Orbit panel's session note communicates this boundary in the visible UI.
- Search, launcher and presentation settings do not grant device, driver, firmware, power or process privileges.

## Verification

Configure and build the native host:

```sh
cmake -S desktop-native -B build/desktop -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --target dak-desktop dak-mora-shell-tests --parallel 2
QT_QPA_PLATFORM=offscreen ctest --test-dir build/desktop --output-on-failure -R 'native-mora-shell-composition|native-desktop-smoke|native-desktop-catalog'
```

`native-mora-shell-composition` creates the Qt window offscreen and checks the top bar, left rail, central canvas, Orbit rail, dock, global search, native app grid, notification/quick-settings actions and four workspace profiles.

The test is a host-native UI composition check. It does not qualify a kernel compositor, GPU acceleration, device actuation or a process-backed Duck graphical session.
