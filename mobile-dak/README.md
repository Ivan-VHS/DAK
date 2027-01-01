# Mobile DAK

> **Unified project index:** [DAK ANTHEM Mobile Integration Master](DAK_ANTHEM_INTEGRATION_MASTER.md) consolidates the prior mobile concepts, architecture, source ownership, UI, install/build tracks and roadmap. This README remains the runnable-shell entry point.


DAK ANTHEM is the first touch-first, installable shell surface in the DAK repository. It is intentionally shipped as a dependency-free PWA foundation so the UX can be exercised on real phone browsers while the native mobile host and kernel session integration are designed and implemented.

DAK ANTHEM is DAK's touch-first mobile application shell with two delivery surfaces: an installable dependency-free PWA and a native Android companion built with Jetpack Compose and JNI. It is not yet a DAK mobile ROM, kernel session or privileged Android fork.

## Run the PWA

Serve the repository root with a static HTTP server:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/`; HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install it.

The generated catalogue contains 33 first-party Mora application entries, nine peer-repository workbenches, internal DAK projects (including Potreby and Entropy Relay) and DAK platform surfaces. It is a discovery and informational surface: browser JavaScript cannot call Android JNI libraries or launch host processes.

- safe-area aware portrait layout and compact responsive viewport;
- touch-sized app shortcuts, app library search, navigation and informational app panels;
- an Android-only, explicit opt-in CHRONO-SYNAPSE accelerometer/gyroscope summary with foreground lifecycle cleanup;
- live local clock and explicit host-preview/kernel-disconnected status;
- local appearance control and reduced-motion support;
- web app manifest and offline static-asset cache.

Open the [DAK / DAK ANTHEM Download Center](installer/) for the supported target catalog, verified release links and browser SHA-256 check. The companion Python CLI is documented in [tools/dak_device_loader.py](../tools/dak_device_loader.py). The center does not flash devices or claim universal phone support.

This is a mobile shell UI, not a mobile DAK kernel, Android ROM, bootable image, native system service or privileged device-control layer. App cards are informational surfaces; they do not execute host processes. The service worker caches only this static shell. The PWA does not collect telemetry. The Android CHRONO-SYNAPSE module separately requires an explicit foreground opt-in and keeps only bounded motion magnitudes in process memory; it clears them on stop/background and does not collect text, key data, coordinates, network data or telemetry.

The Android target is under `android/` and uses Jetpack Compose plus a shared native C11/C++20 Continuum library. Current peer integration boundaries:

1. Reconcile the mobile UI against the DAK interaction/accessibility contract and Mora catalogue.
2. Define a versioned mobile session, input and capability contract in Reaper before any native service connection.
3. Complete Android host integration around the initial motion collector, then prove device/emulator sensor lifecycle and sampling behavior; assess iOS only as a separate target.
4. Connect only implemented DAK services; surface unavailable capabilities as unavailable, never synthetic live readings.
5. Add release signing, app packaging, update and rollback policy after the native target is buildable.

**Current status:** Mobile UI/PWA foundation and an initial Android foreground motion collector are implemented as partial foundations. Desktop/mobile peer synchronization, full OS session integration, graph rendering and production-signed packages remain unimplemented.


DAK ANTHEM is the canonical product name; BLACKLINE is its interface design language. The native Android companion scaffold is under android/. This is not yet a ROM or privileged OS integration.
