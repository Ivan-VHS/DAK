# DAK ANTHEM — Mobile OS Integration Master

**Status:** integration baseline / living specification  
**Canonical product:** DAK ANTHEM  
**Repository owner:** `Ivan-VHS/DAK`  
**Primary implementation area:** `mobile-dak/`  
**Visual system and tokens:** `mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md`, `mobile/anthem.tokens.css`, `mobile/anthem-shell-concept.svg`

This document consolidates the mobile-OS decisions and artifacts already present in DAK and the prior project work. It is an integration index and engineering contract—not a claim that every listed subsystem is implemented or that a browser shell is a bootable phone OS.

## 1. Product identity and ownership

- The mobile product is **DAK ANTHEM**. Use this exact product name in user-facing documentation, app identity, UI and release materials.
- DAK owns the operating system, mobile platform integration, kernel/boot/hardware/security, native services, shell, packaging and release evidence.
- **Reaper** is the programming language/toolchain. It is not the OS name or OS repository owner. Reaper-authored OS policy and source inside DAK remain DAK-owned.
- Keep original project sources and their licenses intact. Integrate through pinned source, copied artifacts where appropriate, versioned contracts and explicit provenance; do not delete or destructively rewrite upstream originals.
- DAK ANTHEM is the single canonical mobile OS product in the wider DAK ecosystem. \`mobile-os/\` owns native platform and firmware integration; \`mobile-dak/\` is its unified touch shell, PWA reference and Android application surface—not a competing product. Mora remains the desktop shell; shared services/contracts may be consumed by both without forcing the desktop UI onto phones.

## 2. Consolidated artifact map

| Existing work | Canonical location | Integration disposition |
|---|---|---|
| Mobile visual profile and product boundaries | `mobile/DAK_ANTHEM_VISUAL_SYSTEM_V1.md` | Canonical mobile design specification; preserve accessibility and truthful-state rules |
| Design tokens and shell illustration | `mobile/anthem.tokens.css`, `mobile/anthem-shell-concept.svg` | Shared mobile design assets; artwork is concept-only |
| Touch-first PWA shell | `mobile-dak/` | Current runnable UX prototype; retain as preview and acceptance surface |
| Android native scaffold | `mobile-dak/android/` | Native Android delivery track; audit buildability and dependencies before claiming APK readiness |
| Host/native bridge and service contracts | `mobile-dak/bridge/`, `mobile-dak/contracts/` | Versioned capability boundary; implement only against real DAK services |
| Mobile documentation and UX acceptance | `mobile-dak/docs/` | Consolidate shell UX, privacy, threat, accessibility and release evidence here |
| Existing shell roadmap | `mobile-dak/ROADMAP.md` | Canonical milestone order; this master document adds cross-project traceability |
| Kernel, boot, DABI64, runtime, services and OS policy | DAK root `docs/`, `src/`, `runtime/`, `services/`, `spec/`, `security/` | Reuse DAK-owned interfaces; do not duplicate a second mobile kernel |
| Reaper language/compiler/runtime | `projects/reaper/` and upstream Reaper repository | Language/toolchain dependency only; preserve source ownership and pin revisions |
| Recovery, snapshot and WAL concepts | DAK recovery/system-service specifications and implementation | Mobile recovery UI may expose only validated native operations; no mock restore |
| Mora / desktop shell and ecosystem apps | `mora/`, `desktop/`, `apps/`, `projects/` | Share catalogues, design primitives and service contracts where platform-neutral |

## 3. Product and UX synthesis

DAK ANTHEM combines the prior mobile-shell directions into one coherent interaction model:

- **BLACKLINE / Ivan-VHS:** industrial hardware character, disciplined frames, status instrumentation and strong hierarchy.
- **Harlem Authority / Lunar Ghost / Spirite Moon / Cable Protocol:** retain as authored mood and component vocabulary, not competing independent shells. Use restrained signal accents and original iconography.
- **PDA / Windows Mobile 2003 / Symbian heritage:** Today screen, compact information panels, folder-like tabs, command bars, local menus, dense but readable lists, stylus-friendly affordances and tactile pressed states.
- **Modern mobile standards:** safe-area support, adaptive phone/tablet and landscape layouts, dynamic type, high DPI, touch/keyboard parity, accessible semantics, privacy surfaces, reduced motion/transparency and capability-aware UI.

The canonical screen inventory is: boot and device setup; lock screen; home/Today; app launcher and searchable command palette; status/system rail; quick controls/control center; notifications and history; navigation/back stack; multitasking/task switcher; settings; app information; permissions/capability grants; connectivity and power surfaces; file picker; terminal/developer surface with explicit privilege boundaries; recovery/update status and validated recovery workflow.

Core app catalogue previously established for the mobile concept: **COMMAND, ARCHIVE, SIGNAL, EVIDENCE, TERMINAL, FIELD NOTES, ARSENAL, SETTINGS**. Treat these as product concepts/catalogue entries until each app has a real implementation and capability manifest. Map existing DAK applications into this catalogue rather than inventing parallel app implementations.

## 4. Architecture and hard boundaries

Use a layered architecture with explicit seams:

1. **Presentation:** native Android shell and the dependency-free PWA reference; no direct hardware authority.
2. **Domain/application logic:** navigation, settings, app catalogue, task state and UX policies.
3. **Versioned contracts:** mobile session, input, lifecycle, capability, permission, persistence, notification and telemetry schemas.
4. **Native adapters:** Android platform APIs and authenticated DAK host/session transport.
5. **DAK services/kernel:** actual process, memory, filesystem, network, graphics, power, security, recovery and device implementations.
6. **Native OS/platform:** \`mobile-os/\` owns portable C11/C17 contracts and the selected AOSP/GKI/vendor integration path; architecture-specific startup and device services require real target evidence.\n7. **Build/release:** reproducible toolchain, dependency verification, signing, SBOM, provenance, checksums, update and rollback.

HTML/CSS/Vanilla JS is a standalone preview only. It cannot be represented as kernel, privileged OS, native hardware access, ROM, firmware or device-control implementation. Browser telemetry must say SIMULATED or UNAVAILABLE; never show fabricated live CPU, RAM, battery, radio, thermal or security readings.

No arbitrary shell execution through a mobile bridge. Every native action requires authenticated caller/session identity, explicit capability grants, bounded arguments and resource quotas, revocation/epoch handling, audit evidence and contract tests. Keep private user data and telemetry off by default and do not silently synchronize local-only changes.

## 5. Practical install/build target

The delivery tracks are deliberately distinct:

- **Track A — installable shell preview:** PWA served over HTTPS/localhost and addable to a phone home screen. This is the current baseline, not a native OS.
- **Track B — native Android application:** build a reproducible Android package (APK for device smoke testing; signed AAB/APK for release) with Gradle wrapper, dependency locking/verification, CI, emulator and physical-device tests. The current roadmap proposes Qt Android first; validate this choice against the existing `mobile-dak/android/` scaffold before locking the toolchain. Do not claim build success until artifacts and test logs exist.
- **Track C — DAK ANTHEM native OS / firmware:** implemented in the canonical \`mobile-os/\` workstream, but still hardware-specific. It requires declared target device(s), platform/SoC ownership, Android fork or compatible base decision, device tree, kernel/HAL, bootloader/recovery, verified boot, drivers, licensing, OTA and physical validation. A native app or host-tested policy core is not a bootable ROM.

## 6. Roadmap and gates

Use `mobile-dak/ROADMAP.md` as the milestone source and preserve its sequence:

- **M0 Foundation:** identity, native scaffold, contracts, capability-safe preview, integration and threat/release documentation.
- **M1 Reproducible build:** wrapper/checksums, dependency verification, CI build/tests, APK and clean-runner/emulator evidence.
- **M2 Native shell quality:** navigation, deep links, adaptive layouts, accessibility, lifecycle restoration, offline/error states and consent-based persistence.
- **M3 Host security:** authenticated bridge, grants, session epoch/revocation, quotas, audit and contract tests.
- **M4 DAK services:** audited public APIs, versioned adapters, peer contract and end-to-end tests with provenance/failure behavior.
- **M5 Device validation:** Android/API matrix, emulator automation, real-device smoke, permissions, file picker and battery/memory/network conditions.
- **M6 Release candidate:** privacy, accessibility and security reviews; signed package, SBOM, provenance, checksums, update/rollback/uninstall and support documentation.
- **M7 Firmware/OS track:** only after hardware and platform scope are explicitly selected.

A milestone is complete only with implementation, linked change, passing CI, test evidence, documentation and a limitations record. A contract or mock alone is not integration.

## 7. Recovery, updates and truthfulness

Connect recovery and update screens only to a native backend that performs validated, durable operations. Snapshot/WAL/restore concepts from DAK are not automatically implemented by a UI or policy declaration. Restoration must be privileged, previewed, confirmed, validated and accompanied by recovery evidence. A timeline/history scrubber is navigation—not rollback or time travel. A/B update, package install, boot-slot changes and firmware actions remain unavailable until the backend is real and tested.

## 8. Design and accessibility acceptance

- Viewports from 320 CSS px upward; portrait, landscape and tablet reflow.
- Touch targets at least 44 × 44 CSS px; compact density must not reduce hit areas.
- Dynamic text scaling, high DPI, keyboard and optional stylus parity.
- Screen-reader labels, textual alternatives for charts and meaningful focus order.
- Reduced-motion, reduced-transparency, high-contrast and silent-mode behavior.
- No strobe, perpetual scan animation or inaccessible glitch effects.
- All data surfaces cover unknown, stale, unsupported, busy, success and failure states.
- Distinguish concept art, simulated preview data and live provider values.
- Preserve the mobile-specific visual tokens; desktop Mora styling is not automatically substituted.

## 9. Integration checklist

- [ ] Inventory and classify all mobile-related source, prototype, design, contract and documentation artifacts.
- [ ] Resolve duplicates by selecting a canonical artifact and recording source/provenance; do not delete originals.
- [ ] Link this master from `mobile-dak/README.md` and the root README mobile entry.
- [ ] Audit Android scaffold, Gradle, package identity, permissions and dependency state.
- [ ] Map each screen/app to a domain action and a capability contract.
- [ ] Map each contract to a real DAK service/API or explicitly mark it unavailable.
- [ ] Establish native build, emulator and physical-device evidence.
- [ ] Keep firmware scope separate until target hardware is chosen.
- [ ] Update status only from observable builds, tests, device runs and release artifacts.

## Current honest status

The repository contains a DAK ANTHEM visual system, reusable design assets, a dependency-free PWA shell, UX documentation and an Android scaffold. The PWA is an exercisable interface prototype. Native package reproducibility, authenticated service integration, physical-device coverage and a bootable DAK mobile firmware are separate gates and must not be reported as completed without evidence.
\n\n## 8. Native C11/C17 implementation linkage\n\nThe standalone native implementation is tracked in [DAK Mobile OS foundation PR #440](https://github.com/Ivan-VHS/DAK/pull/440). It adds the portable policy library plus the uploaded ANTHEM architecture's boot-info validator, fixed-capacity capability-space contracts, bounded damage tracker, read-only power policy and bounded `::` pipeline core under `mobile-os/native/`. Keep the PR and this integration master synchronized; merge only after repository CI and contract gates pass. The native slice does not assert device boot, privileged service completion or hardware driver availability.\n

## 10. PC installer and on-device OS selector

The host installer is owned by mobile-os/installer/. It uses Tkinter for the desktop UI and Android Platform Tools for device discovery. Its signed .dakbundle reader checks the Ed25519 signature against an independently provisioned trusted-key list, verifies every image digest and rejects unsafe archive paths, unreferenced payloads and unsupported partitions. Device writes require an exact release-qualified dual-boot profile, verified boot menu and rollback state, unlocked bootloader and A/B slot metadata. The writer stages only to the inactive slot and does not activate it or reboot automatically.

The first checked-in release matrix and trusted-key list are intentionally empty. This keeps the feature closed until a specific physical device port, official public key, signed package and recovery evidence exist. The installer is not described as supporting every phone; iOS is outside this Android firmware path.

The native Android **OS SELECTOR** surface reads mobile-dak/android/app/src/main/assets/os-choices.v1.json and persists a local preferred target in app-private preferences. Until a model-specific boot-control provider exists, it is a preference selector only. It cannot request a boot-slot change or claim that the second OS is installed.

Build notes, bundle contract and qualification rules are maintained in mobile-os/installer/README.md and mobile-dak/android/README.md.
