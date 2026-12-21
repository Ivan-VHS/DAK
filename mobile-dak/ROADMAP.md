# DAK ANTHEM — staged delivery roadmap

## M0 · BLACKLINE PWA system surfaces (implemented in feature branch)
Canonical PWA route, ten-shell-surface information architecture, local versioned state, searchable application catalogue, user-picked file and folder metadata with bounded text preview, allowlisted read-only terminal, browser capability monitor, local workspaces, event journal, settings export/import and shell-only quick controls. This is a mobile user-space shell, not an operating-system session.

## M1 · reproducible native Android build
Gradle wrapper and checksum; dependency locking/verification; CI tests/build; APK artifact; clean runner and emulator test. Fix every confirmed failure before advancing.

## M2 · native shell quality
Navigation/back stack, deep links, adaptive phone/tablet layouts, accessible semantics, lifecycle/process restoration, error and offline states, settings persistence with user consent.

## M3 · host security
**Foundation implemented in this branch:** native C11 fixed-capacity capability allowlist, epoch checks, expiry, call quotas, 16 KiB payload bound, revocation and a 32-event audit ring with host tests. The primitive is linked into the Android native target and a serialized Kotlin/JNI session facade is present. Still required before claiming a connected trusted host: authenticated app/host identity, user-consent UX, binding the facade to actual request dispatch, lifecycle/revocation integration and end-to-end broker tests. No arbitrary shell.

## M4 · repository services
Integrate each adapter against actual public APIs after read-before-write source audit. Peer CI contract tests; no private cross-repo imports; end-to-end tests with provenance and failure behavior.

## M5 · device validation
Declared Android/API matrix, emulator automation, physical device smoke, battery/memory/network conditions, file-picker and permission tests.

## M6 · release candidate
Privacy/data policies, accessibility/security review, signed APK/AAB, SBOM, provenance, checksums, install/update/uninstall, data migration, rollback and recovery instructions.

## M7 · Linux mobile OS / firmware track (separate)
The Linux-based DAK ANTHEM OS is a separate product and release track from the Android companion APK. The first host-testable C11 AnthemBus protocol/transport core and Linux peer-credential boundary are implemented under `os/`. Next gates are the service manifest and Reaper policy, `anthem-init`, the bus daemon, then one explicitly selected arm64 phone target, kernel/device tree, hardware bridge, verified boot, A/B recovery and physical validation. No target phone is selected yet; do not build generic images or flash commands. See [Linux OS architecture](os/ARCHITECTURE.md) and [NEXT-10](os/docs/NEXT10.md).

## Completion rule
Each milestone requires a linked PR, successful CI, test evidence, docs and an explicit limitations record. Contract declarations alone do not count as integration.
