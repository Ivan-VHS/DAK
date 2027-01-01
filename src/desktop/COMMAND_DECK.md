# DAK Desktop Browser Preview — Folder Command Deck

**Purpose:** preview the shell's local UI composition and browser-only interactions.

**Maturity:** browser preview, not the native Qt desktop, not a WebView wrapper and not an operating-system compositor.

## Three-region layout

| Region | Responsibility | Contents |
|---|---|---|
| **Left — Capability Index** | Discover preview modules | Sidebar, dock, command palette, local newsroom, appearance/focus/motion/zoom settings |
| **Center — Context Workbench** | Interact with local preview state | App panel, local settings, local search and newsroom presentation |
| **Right — Live State, Schema & Execution Log** | Explain what the preview actually knows | Browser-local preferences, local queue, preview/demo labels and Newsroom API state |

## Capability Index

- **Command palette:** local app/command search and preview navigation.
- **Sidebar and dock:** open and switch preview panels.
- **Appearance and accessibility:** local theme, zoom, motion and contrast preferences.
- **Newsroom:** read from the local DAK Newsroom API; browser code does not call publisher domains directly.
- **Local preview state:** settings and preference backup are browser-side behaviors.

## Context Workbench

The preview may alter only its local model and browser presentation. The Newsroom must show source status and publication time only when the local Newsroom API supplies them. Without the service, explain the unavailable connection rather than invent headlines.

## Live State, Schema & Execution Log

- **Observed:** browser-local settings and Newsroom API responses actually received.
- **Derived:** preview-only layout, focus and preference state.
- **Pending:** native compositor/window manager, system-wide input/notification services, trusted device providers and native app/session lifecycle.
- **Unknown:** physical CPU/GPU/RAM/SSD usage. The current home-screen cards are demonstration values and must remain explicitly labelled SIMULATED.

## Safety and product boundary

No browser preview action may claim to change device, driver, kernel, service, process or system settings. Do not package this folder as the native desktop application. The product desktop is the Qt 6 Widgets target in `../desktop-native/`.

## Verification status

Browser UI checks validate preview behavior only. Native Qt/host workflow evidence is tracked separately in `../desktop-native/`.
