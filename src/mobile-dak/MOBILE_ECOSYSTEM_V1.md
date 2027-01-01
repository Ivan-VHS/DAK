# DAK ANTHEM — Mobile Ecosystem Adapter Contract v1

**Status:** integration baseline / adapter contracts  
**Contract:** `dak-anthem.mobile.v1`  
**Primary surface:** DAK ANTHEM in `mobile-dak/`

## Goal

DAK ANTHEM is the primary touch-first entry point for the Ivan-VHS project ecosystem. The shell consumes a local, versioned catalogue and each participating repository owns its adapter descriptor at `integrations/dak-anthem/adapter.v1.json`.

The catalogue is a directory and capability map. It is not proof that every repository already ships a native mobile app.

## Mobile target profiles

| Target | Delivery profile | Boundary |
|---|---|---|
| DAK ANTHEM | Primary PWA shell | Browser host until a trusted native service is connected |
| Android | Responsive browser / installable PWA where supported | No ROM, system permission or privileged service implied |
| iOS | Responsive Safari web surface / web app where supported | No entitlement, reliable background execution or native extension implied |
| Linux Mobile | Responsive browser surface | Phosh/Plasma Mobile integration requires a separate native adapter |

All layouts must preserve safe areas, touch targets, state visibility, keyboard/screen-reader access, reduced motion, text scaling and offline/error states. A native wrapper must not silently widen the browser capability set.

## Adapter contract

Each adapter declares:
- stable `id`, the shared contract identifier and version;
- one capability name and the product's source of truth;
- bounded input/output envelopes;
- maturity/readiness, target profiles and explicit denied operations.

The native bridge must check the requested capability against the host's granted allowlist, bound serialized payload size, bind replies to request ID and session epoch, and reject unknown capabilities. Mobile UI code never manufactures privilege.

## Integration rules

1. Domain logic stays in its owning repository. ANTHEM consumes versioned envelopes, not private source imports.
2. Local data stays local until a user-authorized export or a separately reviewed synchronization adapter exists.
3. Hardware inspection is read-only on the handset. Driver install/update and firmware/device lifecycle actions remain on the reviewed host path.
4. VentuSample is the only repository in this ecosystem that owns audio/DSP functionality.
5. A mobile catalogue tile is not a completed app. Maturity advances through `specified → implemented → tested → integrated → release-verified`.
6. Android/iOS/Linux profiles share domain contracts but may use different native presentation adapters. Do not force one framework or permission model across every target.

## Project integration status

The source descriptors in this branch define the first mobile boundary for Reaper, Pytyliki, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM and Kungen. Until a repository ships its own mobile UI and tests, its ANTHEM tile opens a repository/adapter description rather than pretending to launch a working native app.

See [integrations.v1.json](integrations.v1.json), [adapter schema](schemas/adapter.v1.schema.json) and [DAK adapter](adapter.v1.json).
