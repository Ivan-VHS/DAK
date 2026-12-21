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

## M7 · OS/firmware track (separate)
Only if target hardware and platform ownership are specified: Android fork/device tree, kernel/HAL, boot/recovery, verified boot, licensing, OTA and physical test. Never conflate with APK release.

## Completion rule
Each milestone requires a linked PR, successful CI, test evidence, docs and an explicit limitations record. Contract declarations alone do not count as integration.
