# DAK and Mora — Application Layers 2026

**Scope:** product-level completion map for Mora and first-party DAK user-space applications. Kernel and host-application maturity must remain distinct: a browser/Qt shell is not proof of a booted native DAK session.

## Mora shell layer

- **Home and launcher:** app catalogue, pinned/favourite apps, categories, recent items, search and command launcher.
- **Window and workspace manager:** resizable windows, focus/order, multi-workspace sessions, task switcher, snap layouts and persistent session restore.
- **System status:** clock, connectivity, power/battery, audio-device state where supported, storage and service-health indicators.
- **Notification centre:** grouping, quiet hours, priority, action affordances and per-app controls.
- **Settings centre:** appearance, display, input, language, accessibility, privacy, accounts, network, storage and app permissions.
- **Application lifecycle:** manifest validation, install/update/remove state, first-run onboarding, crash recovery, logs and app-specific settings.
- **Package and trust centre:** package source, version, signature/provenance, dependency graph, update preview and rollback metadata.
- **Files and search:** searchable file view, safe copy/move plans, preview adapters, recent files and explicit capability prompts.

## First-party application family

Build focused applications around stable host contracts: Device Manager, Network Centre, System Monitor, Security Centre, Backup & Restore, Terminal, Package Centre, Files and Digital Necropolis. Each app owns one workflow and uses the Mora shell for navigation, permissions and notifications.

### Beelzebub AV

Complete the user-space scanner with scan profiles, exclusions, progress/cancellation, findings queue, quarantine review, restore verification, local indicator-set provenance, scheduled folder-watch configuration and exportable reports. Keep heuristics labelled as heuristics. Do not promise kernel prevention, memory/network scanning or automatic disinfection until those components exist and pass verification.

### Digital Necropolis

Complete the archive lifecycle around capsule intake, source inventory, integrity admission, lineage graph, retention/legal hold, replica status, restore planning, two-phase commit receipts and recovery verification. Restore creates a new generation and preserves lineage. Network replication stays opt-in and off by default until authenticated native adapters exist.

## System contracts

Use versioned app manifests, capability requests, package receipts, session state, notifications, backup manifests and typed IPC messages. Every privileged request validates caller identity, capability, parameters and resource limits. Cross-repository apps are discovered through manifests; Mora does not import their private code.

## Completion gates

For each surface test first launch, invalid manifest, permission denied, offline mode, service unavailable, interrupted update, crash recovery, backup integrity and restore rollback. Display specified, implemented, tested, integrated and release-verified separately. A shell mockup, app catalogue entry or host executable must not be described as a kernel feature.

**Definition of complete:** Mora can launch and manage installed user-space apps, explain their capability boundaries, preserve the session and recover from app/service failure; each first-party app completes its workflow on a declared target.