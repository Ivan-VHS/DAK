# MORA 2026 — DuckOS / DAK

DuckOS is the desktop/mobile shell of the federation. MORA 2026 supplies the shared material and interaction grammar while the host and Reaper policies continue to own window lifecycle, workspace scope, app launch and command allowlists.

## Architecture

- Presentation: `desktop/index.html`, `desktop/styles.css`, `desktop/app.js`.
- Window and workspace policy: DAK's `dak/ui/*.rpr` contracts.
- Host integration: authenticated loopback Native Host and the existing local broker.
- Native composition: the C X11 compositor/window manager remains independent of the browser presentation.
- App surfaces: federation launch cards and registered application windows.

## Screens

Home / desktop; application launcher and Ctrl+K command surface; four virtual workspaces (home, studio, play, system); application windows; notifications and quick settings; federation catalog; system/settings and inspector.

## Mobile adaptation

The existing 820 px and 560 px breakpoints remain authoritative. The desktop navigation collapses to compact rail/dock patterns; controls keep 44 px targets, focus remains visible and text reflows. No second mobile application or remote service is implied by the CSS shell.

## MORA visual contract

MORA Light and MORA Dark use smoked charcoal, warm porcelain, walnut, brushed gold and muted violet/mint signal accents. Buttons expose idle, hover, pressed and disabled feedback. Dense glass is used only for shell framing and non-critical surfaces; reading and status content retains opaque contrast.

## Trust and capability boundary

The UI cannot elevate privileges. The command palette remains restricted to its fixed registry, and displayed device/system metrics are marked as preview data unless sourced from the host. Theme and motion preferences never dispatch OS, driver, firmware, MMIO, network or process actions.
