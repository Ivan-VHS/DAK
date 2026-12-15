# DAK ANTHEM — staged delivery roadmap

## M0 · foundation (in progress)
PWA identity, native Compose shell, versioned contracts, explicit capability-safe preview, peer integration contracts, CI and threat/release docs.

## M1 · reproducible build
Gradle wrapper and checksum; dependency locking/verification; CI tests/build; APK artifact; clean runner and emulator test. Fix every confirmed failure before advancing.

## M2 · native shell quality
Navigation/back stack, deep links, adaptive phone/tablet layouts, accessible semantics, lifecycle/process restoration, error and offline states, settings persistence with user consent.

## M3 · host security
Native bridge implementation with authenticated app/host identity, explicit grants, session epoch/revocation, quotas, audit evidence and contract tests. No arbitrary shell.

## M4 · repository services
Integrate each adapter against actual public APIs after read-before-write source audit. Peer CI contract tests; no private cross-repo imports; end-to-end tests with provenance and failure behavior.

## M5 · device validation
Declared Android/API matrix, emulator automation, physical device smoke, battery/memory/network conditions, file-picker and permission tests.

## M6 · release candidate
Privacy/data policies, accessibility/security review, signed APK/AAB, SBOM, provenance, checksums, install/update/rollback/uninstall and support docs.

## M7 · Linux mobile OS / firmware track (separate)
The Linux-based DAK ANTHEM OS is a separate product and release track from the Android companion APK. The first host-testable C11 AnthemBus protocol/transport core and Linux peer-credential boundary are implemented under `os/`. Next gates are the service manifest and Reaper policy, `anthem-init`, the bus daemon, then one explicitly selected arm64 phone target, kernel/device tree, hardware bridge, verified boot, A/B recovery and physical validation. No target phone is selected yet; do not build generic images or flash commands. See [Linux OS architecture](os/ARCHITECTURE.md) and [NEXT-10](os/docs/NEXT10.md).

## Completion rule
Each milestone requires a linked PR, successful CI, test evidence, docs and an explicit limitations record. Contract declarations alone do not count as integration.
