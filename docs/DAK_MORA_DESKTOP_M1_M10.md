# DAK MORA Desktop Platform — M1–M10 Engineering Specification

**Status:** implementation baseline and integration contract  
**Product owner:** DAK  
**Desktop shell:** MORA  
**Scope:** M1 Graphics Foundation through M10 Release  
**Canonical repository:** `Ivan-VHS/DAK`

## 1. Delivery definition

Deliver one coherent, bootable DAK graphical session. MORA is the desktop shell; the compositor owns display composition; the window manager owns window lifecycle and geometry; brokers mediate process and device operations; persistence owns session snapshots. Reaper policy validates decisions but does not render pixels, create kernel capabilities or perform privileged effects.

A module is **implemented** only when its executable path exists; **integrated** only when its real consumer uses it; **verified** only for the exact build, target and test evidence recorded. A schema, demo, policy predicate, host process or successful Stage 1 boot is not proof of a complete native desktop.

## 2. Layer and trust boundaries

| Layer | Owns | Must not claim |
|---|---|---|
| Kernel mechanisms | Physical/virtual memory, task identity, capability enforcement, device access, IPC primitives, framebuffer/input handoff | MORA presentation or unverified hardware support |
| Native system services | Compositor, window manager, input/display/audio/network/power brokers, session manager, app process broker | Authority outside granted capabilities |
| MORA shell | Desktop composition, Dock, system bar, launcher UI, notifications, settings UI, workspace presentation | Direct privileged device/process access |
| Reaper policy | Validation and deterministic allow/deny decisions for versioned requests | Rendering, syscall privilege or capability creation |
| Applications | App-owned windows and data under declared permissions | Shell-wide or kernel authority |
| Host/demo compatibility | Preview, host-native adaptation and development harnesses | DAK-native boot/session evidence |

All cross-process messages must be versioned, bounded, authenticated to a kernel-owned principal, sequence checked where applicable, and rejected on malformed lengths, unknown operations, stale generations or missing capabilities.

## 3. Module contracts and acceptance gates

### M1 — Graphics Foundation
**Owns:** display discovery, framebuffer/GPU backend selection, scanout target, surfaces/buffers, composition, damage, frame pacing, input event normalization and hotplug notifications.

**Required components:** backend interface; framebuffer backend; optional accelerated backend; surface registry; bounded buffer validation; composition scheduler; keyboard/pointer/touch event source; diagnostics.

**Interfaces:** versioned graphics service API for output enumeration, surface create/configure/destroy, buffer attach/commit, frame completion and input subscription. Keep kernel framebuffer composition as a bounded fallback, not as an assumed accelerated compositor.

**Acceptance:** invalid dimensions/pitch/overflow/overlap are rejected; clipping and alpha composition tests pass; surface lifecycle is leak-free; virtual display produces a visible frame; input event round-trip reaches the focused client; backend loss is reported without kernel panic.

### M2 — Window Management
**Owns:** top-level window lifecycle, geometry, constraints, focus, stacking, modal relationships, move/resize, maximize/fullscreen, multi-display placement and close negotiation.

**Interfaces:** window manager consumes M1 surfaces and authenticated app identity; publishes window state events to shell and apps. Reaper `window_manager.rpr` remains policy validation, not the window server.

**Acceptance:** deterministic focus/stacking; no focus theft across denied capability; geometry clamped safely; modal restrictions tested; display removal relocates or safely suspends windows; client disconnect cleans up surfaces.

### M3 — MORA Shell
**Owns:** Home, top system bar, left application rail, central workspace, Orbit quick surfaces, bottom Dock/taskbar, notifications UI, quick settings and shell settings.

**Visual contract:** use existing warm editorial MORA semantic tokens (linen/ivory, espresso/cocoa, sand/champagne, restrained clay/coral). Keep controls readable, low-noise and responsive; never mix historical palettes into the default without a named theme profile.

**Acceptance:** starts as a normal user-space session client; all shell surfaces are compositor-managed; keyboard navigation and focus are visible; shell crash can be restarted by session manager without corrupting compositor state; safe console remains available.

### M4 — Application Layer
**Owns:** signed/validated app manifests, catalogue, search/categories, favorites/recent items, launch requests, process lifecycle display and app permission presentation.

**Launch path:** MORA Launcher → application broker → manifest/package/path validation → capability grant policy → process service → window registration. Never execute arbitrary paths from untrusted manifests; canonicalize paths and enforce package-root containment.

**Acceptance:** malformed manifests and traversal paths are rejected; launch/exit/failure events update Dock; missing executable produces actionable diagnostics; permission denial is visible; app cannot acquire capabilities by self-declaration.

### M5 — Workspace Engine
**Owns:** four stable workspace IDs (home, studio, play, system), context selection, layout modes (tiling, floating, stack, automatic), split/grid geometry, focus movement and workspace snapshots.

**Rules:** workspace identity is distinct from context identity. Switching a workspace is a transaction: validate → prepare layout → move/show surfaces → commit active workspace → emit event; rollback on failure. Initial keyboard map preserves Alt+1 through Alt+4.

**Acceptance:** 1–16 workspace policy bounds remain consistent with existing contracts; no window is orphaned on switch; tiling respects min sizes and gaps; monitor topology changes recompute layout deterministically; failed switch leaves previous workspace active.

### M6 — System Integration
**Owns:** adapters for audio, network, power, display configuration, notifications and device status. MORA consumes normalized state/events and issues requests only through service brokers.

**Contract:** each adapter reports unavailable/starting/ready/degraded/failed, provider identity, last update, supported operations and structured errors. Hardware actions require capability checks and explicit confirmation where they affect persistent state or availability.

**Acceptance:** provider loss/reconnect tested; stale telemetry visibly marked; timeouts bounded; no UI thread blocks on service I/O; unsupported hardware is reported as unsupported rather than simulated success.

### M7 — Persistence
**Owns:** user-scoped session manifest, display topology, workspace layouts, window geometry/state, launchable app identities, shell preferences and recovery metadata.

**Format:** versioned JSON or equivalent canonical format aligned with existing `schemas/desktop-sessions.v1.schema.json`; schema migrations are explicit. Never persist executable arbitrary command lines or capability tokens.

**Write protocol:** write bounded temporary snapshot → flush → validate → atomic replace → retain previous known-good generation. Restore verifies owner, schema, package availability and geometry; unavailable apps are skipped with a recovery report. Never restore privileged state.

**Acceptance:** power-loss simulation at each write phase leaves old or new valid snapshot; corrupt/unknown schema does not brick login; user mismatch is rejected; missing apps do not prevent desktop recovery.

### M8 — Accessibility
**Owns:** global scale/density profiles, contrast themes, reduced motion, keyboard-only navigation, focus visibility, semantic labels and assistive bridge integration where supported.

**Acceptance:** 75–200% scaling; keyboard-only launcher/window/workspace/settings flow; contrast measurements for normal text >=4.5:1; no color-only state; no clipped controls at supported scale profiles. Clearly report unavailable assistive bridges.

### M9 — Performance
**Owns:** bounded telemetry for frame time, dropped frames, input-to-present latency, CPU, memory, startup and service health; trace correlation across shell/compositor/window manager.

**Acceptance:** repeatable benchmark workload and machine profile; p50/p95/p99 with method and units; no unbounded queues; instrumentation can be disabled; no fabricated performance claim. For 60 Hz, 16.7 ms is the frame budget target, not a universal guarantee.

### M10 — Release
**Owns:** package composition, service ordering, session entry, image integration, installer integration, boot tests, graphics smoke tests, recovery path and release evidence.

**Acceptance:** reproducible image and hashes; BIOS and UEFI Stage 1 pass; separate graphical-session boot milestone; automated screenshot/framebuffer evidence; keyboard and pointer input smoke; launcher opens a known packaged app; session save/restore smoke; installer and rollback tested. QEMU evidence and physical hardware evidence are reported separately.

## 4. Dependency order

`M1 → M2 → M3 → M4` is the primary visible path. M5 depends on M2 and is consumed by M3. M6 feeds M3 and M4 through brokers. M7 depends on stable identities from M2–M5. M8 spans M1–M3. M9 instruments M1–M7. M10 integrates and tests all modules.

Do not block all visual development on physical hardware: use a deterministic virtual backend for unit/integration testing, but never label it hardware validation.

## 5. Canonical ownership and existing source reconciliation

| Existing source | Canonical role | Required treatment |
|---|---|---|
| `kernel/graphics/framebuffer_compositor.*` | Bounded kernel framebuffer fallback/composition mechanism | Preserve ABI; add tests and connect only through a defined service boundary |
| `foundation/desktop_ipc.*` | Authenticated bounded desktop IPC primitive | Reuse; version operation payload contracts |
| `native/desktop/compositor/` | Native user-space Wayland/wlroots compositor path | Pin dependencies, add lifecycle/security tests, distinguish host backend from target backend |
| `native/desktop/shell/` | Native Wayland/EGL client path | Integrate MORA surfaces; remove stale product branding only through tested migration |
| `policy/specs/ui/window_manager.rpr` | Window policy decisions | Keep policy-only; native service must enforce results |
| `policy/specs/ui/workspace.rpr` | Workspace policy decisions | Add conformance tests for actual service behavior |
| `policy/specs/ui/session.rpr` | Session lifecycle policy | Pair with session manager and persistence implementation |
| `policy/specs/ui/accessibility.rpr` | Accessibility profile validation | Connect to live theme/layout/input settings |
| `desktop-native/src/application_catalog.cpp` and `application_launcher.cpp` | Host-native catalogue/launcher adapter | Preserve package-root validation; do not treat host process as DAK process service |
| `docs/DAK_MORA_SHELL_CONSOLIDATED_V1.md` | MORA product/design source of truth | This engineering specification adds implementation gates; it does not replace visual/product decisions |
| `packaging/live-build/duckos-session` | Existing Xorg/browser compatibility session | Keep labelled compatibility-only until native DAK session is proven; do not claim native graphical boot |
| `boot/test-qemu.sh` | Stage 1 BIOS/UEFI smoke | Add separate graphical smoke test; retain current Stage 1 gate |

## 6. Global quality and security gates

- Preserve boot protocol, ELF layout, driver ABI, syscall contracts and existing on-disk formats unless a versioned migration is approved.
- Kernel code remains freestanding; hosted dependencies belong to user-space/host tools.
- Validate every IPC frame, integer range, buffer size, surface dimension, file path, manifest and persisted snapshot.
- Bound surfaces, buffers, event queues, app count, window count, snapshot size and recovery attempts.
- Authenticate process identity from kernel-owned task/capability state, never from client-supplied flags.
- No app or shell code writes display hardware or launches privileged operations directly.
- Keep host/demo/simulated/hardware/native-kernel states distinct in diagnostics and docs.
- Every behavior change receives focused positive, negative and boundary regression tests.
- Run exact build/test commands and record exact result; unavailable tests remain NOT RUN.
- Review the full diff and avoid mass renames, generated placeholder code and arbitrary line-count targets.

## 7. Completion report format

For every milestone record: delivered paths and behavior; interfaces changed; exact tests/builds run; result and commit SHA; unrun checks; supported backend/machine; known limitations; rollback/recovery behavior; refreshed NEXT-10 forecast.
