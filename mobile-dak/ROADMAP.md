# DAK ANTHEM — staged delivery roadmap

## M0 · unified catalogue and shell (implemented in this branch)
- Generated mobile catalogue from canonical Mora registry.
- All nine peer repositories mapped with source, adapter status, supported scope and limitations.
- PWA app discovery reads the shared catalogue and caches it for offline use.
- Android catalogue asset is bundled for the native Compose shell.
- Existing native adapters retained for Reaper, Pytyliki, Kaskad and VentuSample.
- VentuSample remains the only audio/DSP owner.
- Potreby and Entropy Relay are discoverable as internal games with Android-port-required status.
- DuckID and Klipot host services are represented without claiming mobile parity.

## M1 · reproducible Android build (open)
Gradle wrapper and checksum; dependency locking/verification; clean-runner CI; debug APK artifact; emulator startup test.

## M2 · native shell quality (open)
Navigation/back stack, deep links, adaptive layouts, accessible semantics, lifecycle/process restoration, error/offline states and consent-based persistence.

## M3 · host security
**Foundation implemented in this branch:** native C11 fixed-capacity capability allowlist, epoch checks, expiry, call quotas, 16 KiB payload bound, revocation and a 32-event audit ring with host tests. The primitive is linked into the Android native target and a serialized Kotlin/JNI session facade is present. Still required before claiming a connected trusted host: authenticated app/host identity, user-consent UX, binding the facade to actual request dispatch, lifecycle/revocation integration and end-to-end broker tests. No arbitrary shell.

## M4 · repository-native services (partially implemented)
- Reaper, Pytyliki, Kaskad and VentuSample: current bounded native adapters.
- MEMENTO: native RIFT/Capsule integration is implemented for local tasks, memos, alerts, search, lifecycle and due projection.
- OPlague: report importer, schema/digest checks and read-only evidence rendering.
- MEMENTO: extend the current local RIFT adapter with export/import, migrations, advanced graph/history/outbox parity and permission-based notification delivery.
- SAM: read-only queue-plan adapter; future GitHub actions require user intent and scoped credentials.
- Ynifed: read-only archive query/import adapter with schema and provenance checks.
- Kungen: offline curriculum bundle and bookmark reader.
Each adapter requires contract tests, provenance and failure-state coverage. Catalogue inclusion alone is not integration.

## M4b · internal project ports (open)
Potreby: port the eight-cell touch interface, DAK sprite renderer, Reaper authority bridge and deterministic replay before claiming Android parity. Its current source is on open PR #659 and the native host remains X11/C++20. Entropy Relay: preserve deterministic five-phase logic while adding a touch renderer, lifecycle-safe state and local save adapter. Klipot and DuckID require isolated Android capability/identity adapters before host services can be surfaced.

## M5 · device validation (open)
Declared Android/API matrix, emulator automation, physical-device smoke, lifecycle, battery/memory/network conditions and scoped file-picker tests.

## M7 · Linux mobile OS / firmware track (separate)
The Linux-based DAK ANTHEM OS is a separate product and release track from the Android companion APK. The first host-testable C11 AnthemBus protocol/transport core and Linux peer-credential boundary are implemented under `os/`. Next gates are the service manifest and Reaper policy, `anthem-init`, the bus daemon, then one explicitly selected arm64 phone target, kernel/device tree, hardware bridge, verified boot, A/B recovery and physical validation. No target phone is selected yet; do not build generic images or flash commands. See [Linux OS architecture](os/ARCHITECTURE.md) and [NEXT-10](os/docs/NEXT10.md).

## Completion rule
A milestone requires source, contract, tests, passing CI, release evidence and explicit limitations. Specified, catalogued, implemented, tested, integrated and release-verified are separate states.
