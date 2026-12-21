# IVAN-VHS / BLACKLINE — Mobile OS design and release plan

## Product definition

BLACKLINE is the personality and interaction layer for Mobile DAK: a personal, touch-first mobile computing environment with a distinctive industrial/editorial identity. DAK remains the underlying project and architecture; BLACKLINE is the mobile product design system, not a claim that a new kernel or phone firmware already exists.

## Visual system

- Carbon/graphite surfaces, bone typography, restrained signal red, olive status, amber attention and cold cyan technical metadata.
- Instrument-like status and telemetry panels, deliberate rectangular geometry, compact monospace labels, asymmetric editorial rhythm.
- Original abstract industrial/lunar atmosphere. References inform material, hierarchy and tone; no copied logos, character assets or political insignia.
- Accessibility and clarity remain first-class: touch targets, safe-area layout, semantic controls, reduced motion, clear active/unavailable states.

## Interaction prototype

Open `blackline.html` directly in a modern browser. It includes a startup transition, app catalogue/search, application information surfaces, session-only Field Notes, a Control Center with UI-state toggles and sliders, appearance and reduced-motion controls, and explicit simulation boundaries.

The controls manipulate browser UI state only. They do not toggle physical radios, execute shell commands, access device telemetry, or provide privileged OS functionality. The PWA Mobile DAK shell remains the installation-friendly web entry point; BLACKLINE is the richer visual/interaction prototype.

## Native product release gates

A trustworthy installable native OS cannot be declared complete from an HTML file. Before calling this a phone OS release, the project must close these gates:

1. **Target and platform decision:** define supported Android devices/API levels and a separately scoped iOS companion (iOS cannot replace Android firmware or expose equivalent system privileges).
2. **Native host:** build a reproducible Android app shell, package identifier, signing configuration, permission/capability model and native lifecycle.
3. **System contract:** versioned Reaper/DAK session API for app launch, capability discovery, settings, events, diagnostics and graceful unavailable states.
4. **Security:** threat model, app sandbox, secure storage, permission UX, update signature verification, rollback and recovery.
5. **Integration:** connect only real services; no fabricated sensor, battery-health, kernel or network metrics.
6. **Verification:** CI builds, unit/UI tests, emulator and physical-device smoke matrix, accessibility checks, offline/update tests, crash reporting with opt-in privacy.
7. **Distribution:** signed APK/AAB, release notes, checksums, source/build provenance, install/upgrade/uninstall instructions and recovery plan. A custom bootable image/ROM requires separate device-specific bootloader, kernel, vendor and recovery work.
8. **Release approval:** all release blockers resolved, reproducible artifacts attached, install tested on declared hardware and versioned documentation published.

## Current honest status

- Mobile DAK: responsive PWA foundation and offline shell in the feature branch.
- BLACKLINE: interactive single-file design prototype added.
- Native Android package, system-level integration, bootable firmware and public release: **not yet implemented or verified**.
