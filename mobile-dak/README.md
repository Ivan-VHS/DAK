# DAK ANTHEM

DAK ANTHEM is the first touch-first, installable shell surface in the DAK repository. It is intentionally shipped as a dependency-free PWA foundation so the UX can be exercised on real phone browsers while the native mobile host and kernel session integration are designed and implemented.

## Run

Serve the repository root with any static HTTP server, then open `/mobile-dak/` on a phone or desktop browser. For example:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/`. HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install the shell.

## Mobile ecosystem surface

The app library reads `contracts/ecosystem-catalog.v1.json` and presents the ten accessible DAK ecosystem repositories with explicit per-project mobile boundaries. A catalogue entry is not treated as an implementation claim: bounded native adapters, repository-only references and handbook links are labelled separately.

The native Android companion adds **MEMENTO Pocket** using the upstream C11 RIFT and Capsule v1 implementation. Tasks, memos and alerts persist in the app-private directory; the PWA catalogue does not pretend to share or expose that native store.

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

**Current status:** PWA catalogue and Android companion vertical slices are implemented. Android includes bounded Reaper, Pytyliki, Kaskad, VentuSample and MEMENTO modules plus a typed OPlague evidence boundary. This is still not a bootable DAK mobile kernel, Android ROM or complete privileged OS session.


## BLACKLINE presentation

The PWA entry page uses the BLACKLINE graphite / ivory / red / olive instrument-panel visual system. Shared semantic tokens live in `../mobile/anthem.tokens.css`, with local PWA presentation overrides in `blackline-theme.css`. Both the installed BLACKLINE page and the fallback index use the same offline-cached assets; no remote font download is required.

Command, Archive, Evidence and Terminal are the primary mobile modules. The shell labels native providers as unavailable until they are connected: it does not fabricate resource readings, file counts, evidence events or execute terminal commands. A versioned C11 visual contract in the mobile native library exposes the same dark/light semantic palette and validates minimum contrast and touch-target size without changing the continuum-state ABI.

DAK ANTHEM is the canonical product name; BLACKLINE is its interface design language. The native Android companion scaffold is under android/. This is not yet a ROM or privileged OS integration.


## Shell UX

The touch shell includes a searchable command palette, quick controls, local notification history, timed focus, one-hand and accessibility preferences, app long-press actions, edge-back navigation, and validated settings export/import. These preferences are local to the PWA. A queued change is labelled local-only and is not sent to a server when connectivity returns; an authenticated native DAK transport is a separate integration gate.

The full 55-item desktop/mobile acceptance ledger is in docs/DAK_SHELL_UX_STANDARD_V1.md. Some features (window-manager effects, media preview providers, system notifications, radios, secure user switching and native power scheduling) still require native DAK services.
