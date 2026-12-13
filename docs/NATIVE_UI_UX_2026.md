# DAK / Mora — Native UI/UX Standard 2026

## Product surface
DAK's canonical desktop is Mora Native Desktop, implemented with Qt 6 Widgets and native processes. It is not a browser or WebView shell. The shell owns app discovery, search/filter, launch, workspace status, clock and settings; each application keeps its own domain UI and process boundary.

## Visual system — IVHS Triad 22
Default to a high-contrast light workspace: Bright Ivory (#FCFBF7), white cards (#FFFFFF), Alabaster (#F2F2F0), Pitch Black text (#0A0A0A), Iron Fog muted text (#4A4A4A), Silver Hairline borders (#D4D4D4), Solar Punch (#FFE600) for primary launch and selected states, Lemon Mist (#FFF9B0) for selection. Black text on all yellow. A dark mode may remain selectable. Do not use yellow as small text on white.

## Information architecture
- Desktop home with clock, workspace status and one global app-search field.
- Application catalogue with categories, readiness and clear launch affordances.
- Dock for pinned/high-frequency applications.
- Search/command palette (Ctrl+K / Ctrl+Space).
- Settings for appearance, display scale, motion and keyboard shortcuts.
- Native status surfaces for unavailable/failed launchers.

## Interaction contract
- App cards report actual catalogue readiness; do not infer installed state.
- Launch opens a real native process or built-in module and reports spawn failures.
- Search and category filters work together and preserve keyboard focus.
- Keep F11 fullscreen and documented quit/search shortcuts.
- Add confirmation only for destructive or privileged actions, not ordinary navigation.
- Respect DPI, keyboard, pointer and reduced-motion settings.

## Native implementation
Continue with Qt 6 Widgets in desktop-native. Preserve the app catalog, launcher API, continuum state contract and process isolation. Any legacy HTML shell is a separate compatibility surface and must not be mistaken for the canonical native desktop.

## Acceptance checks
Build with existing CMake presets, run catalog validation and --smoke-test, test all launch failure states, keyboard-only navigation, 200% scaling and 4.5:1 text contrast.
