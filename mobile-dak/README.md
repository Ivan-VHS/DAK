# DAK ANTHEM

DAK ANTHEM is the first touch-first, installable shell surface in the DAK repository. It is intentionally shipped as a dependency-free PWA foundation so the UX can be exercised on real phone browsers while the native mobile host and kernel session integration are designed and implemented.

## Run

Serve the repository root with any static HTTP server, then open `/mobile-dak/` on a phone or desktop browser. For example:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/`. HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install the shell.

## First implementation slice

- safe-area aware portrait layout and compact responsive viewport;
- touch-sized app shortcuts, app library search, navigation and informational app panels;
- an Android-only, explicit opt-in CHRONO-SYNAPSE accelerometer/gyroscope summary with foreground lifecycle cleanup;
- live local clock and explicit host-preview/kernel-disconnected status;
- local appearance control and reduced-motion support;
- web app manifest and offline static-asset cache.

## Engineering boundary

This is a mobile shell UI, not a mobile DAK kernel, Android ROM, bootable image, native system service or privileged device-control layer. App cards are informational surfaces; they do not execute host processes. The service worker caches only this static shell. The PWA does not collect telemetry. The Android CHRONO-SYNAPSE module separately requires an explicit foreground opt-in and keeps only bounded motion magnitudes in process memory; it clears them on stop/background and does not collect text, key data, coordinates, network data or telemetry.

## Next integration gates

1. Reconcile the mobile UI against the DAK interaction/accessibility contract and Mora catalogue.
2. Define a versioned mobile session, input and capability contract in Reaper before any native service connection.
3. Complete Android host integration around the initial motion collector, then prove device/emulator sensor lifecycle and sampling behavior; assess iOS only as a separate target.
4. Connect only implemented DAK services; surface unavailable capabilities as unavailable, never synthetic live readings.
5. Add release signing, app packaging, update and rollback policy after the native target is buildable.

**Current status:** Mobile UI/PWA foundation and an initial Android foreground motion collector are implemented as partial foundations. Desktop/mobile peer synchronization, full OS session integration, graph rendering and production-signed packages remain unimplemented.


DAK ANTHEM is the canonical product name; BLACKLINE is its interface design language. The native Android companion scaffold is under android/. This is not yet a ROM or privileged OS integration.


## Shell UX

The touch shell includes a searchable command palette, quick controls, local notification history, timed focus, one-hand and accessibility preferences, app long-press actions, edge-back navigation, and validated settings export/import. These preferences are local to the PWA. A queued change is labelled local-only and is not sent to a server when connectivity returns; an authenticated native DAK transport is a separate integration gate.

The full 55-item desktop/mobile acceptance ledger is in docs/DAK_SHELL_UX_STANDARD_V1.md. Some features (window-manager effects, media preview providers, system notifications, radios, secure user switching and native power scheduling) still require native DAK services.
