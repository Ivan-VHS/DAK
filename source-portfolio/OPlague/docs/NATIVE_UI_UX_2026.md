# OPlague — Native UI/UX Standard 2026

## Product surface
OPlague is a read-only Windows hardware and driver-package inspection workbench. The canonical desktop is the Rust + Slint application (ui/app.slint, apps/desktop). The UI must not imply that driver installation, firmware changes, privileged ring-0 operations or system mutation are available when they are not.

## Visual system — IVHS Triad 22
Use white/ivory surfaces (#FFFFFF / #FCFBF7), Alabaster panels (#F2F2F0), Pitch Black text (#0A0A0A), Iron Fog secondary text (#4A4A4A), Silver Hairline borders (#D4D4D4), Solar Punch action/selection (#FFE600 / #FFF9B0). Warning panels use a pale yellow surface and explicit warning text/icon. Status cannot be communicated by color alone. Keep black text on yellow.

## Information architecture
- Overview: detected host and adapter availability.
- Hardware inventory: scan, device counts, source and timestamp.
- Bus topology and device details.
- Package forge: source list, validation, build and verify states.
- Reports: findings, warnings, export and provenance.
- Settings: language, accessibility, reduced motion and appearance.

## Interaction contract
- Keep scan and export actions separate from package build/verify actions.
- Confirm package build and any future privileged action with a clear scope preview.
- Show “adapter unavailable”, “not implemented” and “read-only” as explicit text, not just a coloured badge.
- Batch inspection must expose progress and partial failures without discarding successful results.
- Ensure touch targets, keyboard focus and readable empty/error/loading states.

## Native implementation
Keep Slint as the compiled native UI, with Rust owning hardware discovery and callbacks. Do not wrap the application in Electron or a webview. Preserve the existing no-unsafe core boundary and do not move platform inspection into UI code.

## Acceptance checks
Run cargo test, Slint compile/build, hardware adapter unsupported-platform tests, package size/entry-limit tests, and UI smoke tests. Verify WCAG AA text contrast (4.5:1), keyboard navigation and high-DPI scaling.
