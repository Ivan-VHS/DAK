# Graphic Runtime Gap Implementation — DAK ANTHEM

## Scope
DAK is the operating-system and system-shell repository. The mobile product identity is **DAK ANTHEM**. Its system UI must connect to real native services where implemented and use explicit simulation boundaries in browser previews.

## Read-before-write findings
- Canonical system visual contract: `docs/visual-system.v1.json`.
- Existing native UI policy surfaces: `dak/ui/theme.rpr`, `dak/ui/workspace.rpr`, `policy/specs/ui/*`.
- Existing browser/desktop shell: `index.html`, `desktop/index.html`, `desktop/styles.css`, `desktop/app.js`.
- Existing desktop/native integration documentation includes GUI architecture and native shell design transfer.

## Missing implementation targets
1. Define a dedicated DAK ANTHEM mobile shell composition, not a scaled desktop dashboard: lock/home/launcher, notification shade, quick settings, recent apps, settings and system dialogs.
2. Introduce a shared mobile token and component contract mapped to DAK's existing visual-system JSON; do not fork the global palette or silently overwrite existing DAK product identity.
3. Establish state/event contracts for navigation, panels, notification acknowledgement, theme, application launch and recovery.
4. Connect screen state to canonical app catalog, session, window/system services and permission contracts; browser-only controls must identify their demo boundary.
5. Implement safe-area, dynamic viewport, keyboard displacement, 320–430 px profiles, landscape and desktop device-preview behavior.
6. Add reusable icon geometry, touch target/focus semantics, reduced-motion support and accessible state labels.
7. Provide four inspectable design stages (tokens, shell/dashboard, detail/telemetry, panels/component kit) where the prototype is a QA surface—not a substitute for native services.

## Acceptance evidence
- Native/mobile build path and browser prototype are separately identified.
- No false claims of kernel, battery, sensor or privileged device access.
- Structural, responsive and interaction tests are run and their results recorded.
