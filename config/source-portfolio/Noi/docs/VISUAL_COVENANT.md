# Noi 1.5.2 — Visual Covenant implementation notes

This document maps the user-supplied interface contract to the active application and separates working behavior from platform-dependent work.

## Attention and layer ownership

| Layer | Owner | Responsibility |
|---|---|---|
| `Layer_Base` | FFplay native video surface | Decode presentation and source media pixels only. |
| `Layer_Overlay` | Tk overlay widgets | OSD, timecode feedback and playback-state announcements; no media decode work. |
| `Layer_Control` | Tk/ttk application shell | Navigation, transport, queue, inspector, settings and input focus. |

The window opens with a cinema-first 16:9 composition, but resizing is not locked to 16:9. The FFplay viewport receives its live size independently. During playback, the main chrome hides after 2400 ms of inactivity. The seek canvas retains its 44 px interaction region while presenting a quiet, thin rail. Pointer polling covers the native child-window case where SDL does not deliver Tk motion events.

## Input and temporal behavior

- Play/Pause, mute and fullscreen are debounced; playback state changes optimistically in the input frame.
- Transport and header controls use custom 44 px hit targets. Timeline is a 44 px focusable canvas.
- Scrubbing snaps to a nearby review marker first, then to the nearest source frame when frame-rate metadata is known.
- Keyboard shortcuts: Ctrl+O, Ctrl+U, Ctrl+K, Space, K, F, M, arrows, comma/period, brackets, Q and I.
- Every shortcut can announce its key/action through the OSD. Seek feedback lasts 1800 ms.
- Playback state order is Error > Buffering > Paused > Playing. The error state stops glints, sweeps, scope sweep and play halo motion until the state recovers.
- Hover is short and interruptible. Reduced-motion stops nonessential material sweeps and control pulses.
- Volume uses a perceptual dB taper while preserving FFplay's 0..100 setting on disk.

## Color and material system

`src/noi/assets/ui_tokens.json` is the runtime source of semantic colors, typography metrics, interaction sizes and motion durations. `materials.py` interpolates animated color transitions in OKLCH rather than gamma-encoded RGB. The palette is dark-first and uses separate roles for accent, focus, pending, warning, success and error. `design/color-covenant-2026.v1.json` records all 50 user-supplied color rules and implementation status.

The bundled contrast test reports WCAG ratios and a local APCA-style Lc estimate. The estimate is a regression guard; it is not a claim of official APCA certification. Calibrated display testing is still required for APCA, HDR and OLED burn-in behavior.

## Motion and accessibility

The app respects `NOI_REDUCED_MOTION` and `NOI_HIGH_CONTRAST` environment overrides, saved preferences, and Windows system preferences where exposed. A high-contrast change applies fully after restart. The Tab traversal order starts with Play, Seek, Volume and settings-related controls. Focus rings are drawn on custom controls. Destructive queue/mod actions request confirmation.

## Known limits — do not overclaim

1. Tk Canvas drawing is CPU/widget driven; it is not guaranteed GPU-composited transform/opacity animation.
2. Tk custom Canvas controls do not yet publish a complete native UI Automation/ARIA accessibility tree. Keyboard operation and visible labels exist; screen-reader parity requires a native bridge.
3. The embedded FFplay SDL child may consume pointer events. The time axis stays focusable and keyboard seek works; direct click routing over SDL depends on platform window routing.
4. FFplay adapter does not provide live waveform/vectorscope samples or decode/render latency. Monitor scope imagery is explicitly decorative and not counted as telemetry.
5. HDR UI tone mapping is currently delegated to the OS compositor; no per-display HDR calibration claim is made.
6. APCA and OLED anti-burn-in compliance need calibrated physical display tests.
7. On non-Windows desktops, reduced-motion/high-contrast system preference discovery may require saved settings or environment overrides.

## Verification

`python -m noi --verify-ui-contract` runs the machine-readable UI gate. `python -m noi --release-check` includes its result in the release receipt. The gate currently checks 22 implementation invariants and fails on missing layer ownership, interaction size, focus/keyboard behavior, state priority, seek snapping, perceptual volume or contrast regressions.
