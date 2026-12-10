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
- live local clock and explicit host-preview/kernel-disconnected status;
- local appearance control and reduced-motion support;
- web app manifest and offline static-asset cache.

## Engineering boundary

This is a mobile shell UI, not a mobile DAK kernel, Android ROM, bootable image, native system service or privileged device-control layer. App cards are informational surfaces; they do not execute host processes. The service worker caches only this static shell. No private user data or telemetry is collected.

## Next integration gates

1. Reconcile the mobile UI against the DAK interaction/accessibility contract and Mora catalogue.
2. Define a versioned mobile session, input and capability contract in Reaper before any native service connection.
3. Select and prove a native mobile target (Qt Android first; iOS feasibility separately) with a reproducible toolchain and device/emulator smoke test.
4. Connect only implemented DAK services; surface unavailable capabilities as unavailable, never synthetic live readings.
5. Add release signing, app packaging, update and rollback policy after the native target is buildable.

**Current status:** Mobile UI/PWA foundation implemented; native package and OS session integration remain unimplemented.


DAK ANTHEM is the canonical product name; BLACKLINE is its interface design language. The native Android companion scaffold is under android/. This is not yet a ROM or privileged OS integration.


## Verification status

The current source/CI evidence and explicit physical-device test status are published in [DAK ANTHEM Device Verification Report](docs/DEVICE_VERIFICATION_REPORT.md). For a connected physical Android phone, use the [ADB smoke-test script](android/device-smoke.sh) after a successful debug APK build. The report distinguishes host CI from real-device evidence; it does not claim a handset test that has not been run.

## Shell UX

The touch shell includes a searchable command palette, quick controls, local notification history, timed focus, one-hand and accessibility preferences, app long-press actions, edge-back navigation, and validated settings export/import. These preferences are local to the PWA. A queued change is labelled local-only and is not sent to a server when connectivity returns; an authenticated native DAK transport is a separate integration gate.

The full 55-item desktop/mobile acceptance ledger is in docs/DAK_SHELL_UX_STANDARD_V1.md. Some features (window-manager effects, media preview providers, system notifications, radios, secure user switching and native power scheduling) still require native DAK services.


## Separate Linux mobile OS bring-up track

The Linux-based DAK ANTHEM OS is being developed as a separate, hardware-gated track under [os/](os/README.md). It does not turn this PWA or the Android companion into a ROM. The first host-testable C11 AnthemBus protocol and Linux Unix-socket boundary are implemented and tested; the bus daemon, PID 1, arm64 Linux kernel/device profile, hardware bridge, compositor, package runtime, verified image and physical installation are not yet implemented. See the [Linux OS architecture and current gates](os/ARCHITECTURE.md).
