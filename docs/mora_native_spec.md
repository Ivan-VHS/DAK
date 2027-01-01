# Mora Native Desktop — Duck OS Architecture & Delivery Contract

**Document:** `docs/mora_native_spec.md`  
**Product:** Duck OS  
**Desktop/session centre:** Mora  
**Target:** x86_64, DABI64, freestanding kernel + native user-space  
**Status:** Architecture contract; implementation maturity is tracked per capability below.  
**Visual system:** Black structure / white content / yellow focus.

> This document supersedes the pre-implementation concept where it conflicts with checked-in kernel, desktop, ABI, service, security or ownership contracts. It does not claim that planned capabilities are implemented.

## 0. Product and implementation truths

Duck OS is one OS product. Mora is its only desktop/session shell. Mora is not a kernel application, and user applications must not be moved into kernel privilege to create a monolithic product.

There are currently multiple distinct implementation paths in the repository:

1. `desktop-native/`: host-native Qt shell, panels, system overview and application federation.
2. `mora/native/`: another bounded Qt host implementation and Reaper policy bridge.
3. `mora/`: browser-hosted Suite and web runtime modules. This is a development/compatibility surface, not the native OS desktop.
4. `native/desktop/`: freestanding C11 desktop core, native session/shell/compositor host paths and tests.
5. `kernel/graphics/framebuffer_compositor.*` and `kernel/graphics/mora_kernel_shell.*`: kernel-side framebuffer composition and boot presentation.
6. `include/dak/desktop/desktop_core.h`: shared bounded desktop primitives and public C ABI.

These are not equivalent implementations. The freestanding kernel path is authoritative for kernel capabilities; the host Qt and browser paths are references/test hosts until replaced by the native session path. Keep them separate and label every UI as HOST, SIMULATED, NATIVE-USERSPACE or KERNEL-OWNED where that distinction can be misunderstood.

**Naming:** The OS product is **Duck OS**. The desktop is **Mora**. Do not introduce DAK OS, Dak OS or similarly named products. Existing repository and ABI identifiers (for example, DAK C symbols, filenames and compatibility IDs) are not renamed by this document.

## 1. System responsibility graph

```text
x86_64 boot/platform
  └─ kernel
      ├─ memory / scheduler / process / syscall / VFS
      ├─ interrupt + input device drivers
      ├─ graphics scanout + framebuffer backend
      ├─ capability and security enforcement
      └─ DABI64 kernel boundary
           ├─ service supervisor / IPC / settings / package services
           ├─ device and display services
           └─ Mora Session Shell (unprivileged)
                ├─ shell chrome + workspace model
                ├─ surface/window policy client
                ├─ manifest catalogue and launch UX
                └─ first-party and federated app clients
```

### 1.1 Kernel display mechanism

The kernel owns hardware-facing scanout, memory mappings, interrupt handling and authority checks. The compositor mechanism may live in kernel space only while required by current driver and scheduling architecture; the user-visible shell, layout, app catalogue, widgets, workspace logic and policy presentation remain user-space.

Do not create a privileged kernel process called “Compositor 048” by assertion. Core55 subsystem numbers and maturity must be looked up in the authoritative registry. A subsystem number is an identity, not proof that a backend or enforcement path exists.

Required responsibilities:

- Validate boot framebuffer/scanout descriptors and memory ranges using checked arithmetic.
- Keep device MMIO and framebuffer mappings protected by kernel ownership and explicit mapping policy.
- Provide bounded surface registration and presentation primitives, not arbitrary physical-memory writes.
- Validate each surface handle, generation, owner process, dimensions, stride, byte length, format, opacity and allowed operation.
- Enforce clipping and composition bounds; reject overflow before pointer arithmetic.
- Serialize display state changes and handle device loss/reset without dereferencing stale surface memory.
- Expose scanout completion/vblank only when the real hardware interrupt/provider exists. A timer tick or host refresh rate is not evidence of hardware VSync.
- Keep GPU acceleration optional. The software backend must remain a deterministic fallback.

### 1.2 Mora Session Shell

Mora is the trusted desktop policy client, not a trusted kernel component. It receives only explicitly granted capabilities. It cannot forge kernel telemetry, alter kernel z-order policy, read another process's memory, or bypass capability checks.

Mora owns:
- Session presentation and navigation.
- Workspace UX and requests to activate a domain.
- Window chrome, titles, menus, taskbar/dock and focus affordances.
- Manifest discovery and user confirmation UX.
- Accessibility tree presentation and keyboard navigation.
- Recovery and lock-screen presentation backed by a kernel/service trust path.

The kernel and trusted session manager own:
- Authentication result and lock state.
- Caller identity, surface ownership and capability validation.
- Cross-process isolation, memory access and input routing grants.
- Protected system-modal ordering and secure-attention dispatch.
- Process lifecycle and forced revocation.

The shell must not be the source of truth for its own privilege, security posture or telemetry.

## 2. Canonical design language

The design palette is semantic and intentionally limited to three base roles:

| Token | Value | Meaning |
|---|---|---|
| Structure | `#0A0A0A` | chrome, trust boundaries, inactive/closed surfaces |
| Content | `#F5F5F5` | verified content, reading surfaces, text |
| Focus | `#FFD700` | active focus, confirmation, granted action, attention |

Neutral shades may be derived from these tokens for legibility, disabled states and depth. They are not additional semantic accents. Error, warning and success must not introduce competing saturated accent families; use iconography, labels, patterns and focus treatment, not red/green as the sole channel.

Accessibility requirements:
- Minimum pointer target 44 logical px unless platform constraints are documented.
- Keyboard focus must be visible without relying on colour alone.
- Text and controls must meet WCAG contrast requirements; compute contrast from actual rendered foreground/background pairs.
- Reduced motion removes nonessential animation; functional transitions remain immediate and stateful.
- Scale and high-contrast modes must not clip critical controls.
- Localisation must not assume fixed English string widths.

The existing shared C11 visual profile is the implementation source of truth for native C consumers. Reconcile its palette with this semantic token set in a separate reviewed change; do not silently change existing light/dark contracts or host palette snapshots.

## 3. Shell anatomy

### 3.1 System Bar / Integrity Strip

The top strip is a status display, not an authority source.

- Identity: authenticated subject and role are supplied by the session/authentication service. Unknown identity is rendered as UNKNOWN.
- Workspace switcher: Home, Studio, Play, System are user-facing presets. They are not security domains until the kernel/service manager binds each preset to a real isolated resource/capability profile.
- Telemetry: values include provider, sample timestamp, sequence/generation and validity. Stale or missing values render UNKNOWN/STALE; never freeze the last good value as if current.
- Security posture: derived from authenticated audit events and explicit policy evaluation. Do not infer “secure” from an empty local list.
- Capability count: must specify whether it counts grants, effective grants or visible app capabilities. Do not display a vague integer.
- IPC queue: provider-defined depth and saturation threshold; never infer it from shell message count.

**Read-only contract:** UI receives an immutable snapshot; commands use a separate validated request interface. Read-only means the consumer has no writable mapping or API for provider memory.

### 3.2 Manifest Catalogue

Catalogue entries are signed, versioned manifests with:
- Stable app ID and publisher identity.
- Binary identity/hash, ABI version and architecture.
- Entry point and required service dependencies.
- Capability requests with justification and scope.
- Resource ceilings, lifecycle policy and filesystem/network policy.
- Provenance, signature chain, revocation and update policy.
- Declared UI surface protocol and supported accessibility features.

Trust states are explicit:
- VERIFIED: signature chain and binary identity verified by the trust service.
- COMPATIBILITY: launched through a named compatibility adapter under its own sandbox policy.
- UNVERIFIED: not launchable by default; can only be inspected or explicitly launched into a restricted quarantine path if supported.
- REVOKED / INVALID: deny launch.

“Signed” does not mean “safe”; signature verification, policy admission and runtime isolation are separate gates. The catalogue must not elevate trust solely because a manifest parses.

Launch state machine:
`DISCOVERED → VALIDATED → POLICY_CHECK → USER_APPROVAL (when required) → BROKER_GRANT → PROCESS_CREATE → SURFACE_BIND → RUNNING`.
Any failure enters a named failure state and releases partial resources. No shell-side subprocess launch is a substitute for kernel process admission on Duck OS.

### 3.3 Workspaces and isolation

Home, Studio, Play and System are initially **workspace presets**. A preset only becomes an isolation domain after a versioned profile is installed and enforced by process, memory, IPC, network, filesystem, device and capability services.

| Preset | Intended policy | Enforcement dependencies |
|---|---|---|
| Home | ordinary apps, local files, conservative network | process identity, VFS rights, app broker |
| Studio | low-latency audio/DSP apps | audio service, device grants, scheduler policy |
| Play | games, controller and graphics priority | GPU/display/input services, save-path policy |
| System | diagnostics and privileged administration | authentication, privileged broker, audit and recovery |

Switching preset must not silently grant rights. Activation is a transaction:
1. Validate target profile and caller.
2. Resolve policy and resource conflicts.
3. Ask for authentication or confirmation when required.
4. Stage service/device policy changes.
5. Atomically publish the active session generation.
6. Revoke incompatible transient grants and publish a new telemetry snapshot.
7. Roll back staged changes on failure.

System workspace requires re-authentication with an explicit timeout/lock policy. Admin UI does not itself create admin authority.

### 3.4 Window and surface contract

Applications render content into bounded client-owned surfaces. Mora draws all shell chrome. A surface handle is an opaque, generation-checked capability.

Minimum surface metadata:
- `abi_version`, `struct_size`, `surface_id`, `generation`.
- Owner process ID and security domain ID.
- Pixel format, width, height, stride, byte length.
- Buffer count and current buffer index.
- Damage rectangles with bounded count.
- Visibility, z-order class and opacity.
- Synchronisation/fence token where supported.

Rules:
- Reject zero/oversized dimensions, unsupported format, invalid stride, overflow and out-of-range buffer offsets.
- Maximum dimensions, surface count, buffer count and total bytes are configured constants with documented limits.
- App cannot set a system trust level or place itself above a secure modal.
- Input goes only to the focused, visible surface with a valid input grant.
- Window move/resize is a shell request; app layout negotiation is advisory and bounded. The compositor keeps the surface clipped to the work area and may apply a documented fallback when app negotiation times out.
- Closing a window is a lifecycle request, not memory reclamation. Revoke handles only after process/surface teardown ordering is safe.
- A stale handle must fail without touching freed memory.

Trust order is enforced by the trusted system/session service plus kernel-protected surface classes. “Z-order = trust” is not a property of a plain integer z-value.

### 3.5 Quick Settings, Dock and Orbit Rail

Quick Settings exposes only provider-backed controls: display mode/brightness, audio output/volume, network state and lock session. Missing provider means disabled control with a reason. A UI toggle is not proof that a device changed.

Orbit Rail lists pinned apps and running surfaces. Pinning persists an app identity and launch intent, not a permanent capability grant. Grants expire or are revoked independently. “Force revoke” is a privileged broker action requiring explicit confirmation and audit record; a shell-side menu cannot directly kill arbitrary processes or write kernel state.

## 4. Native UI and platform stack

### 4.1 Freestanding core

Use the existing C11 desktop core, renderer, window manager, input manager, font engine, framebuffer compositor and Mora boot scene as the starting point. Do not create a second independent widget/compositor framework.

- Kernel code: freestanding C11, no Qt, libc, browser, filesystem assumptions or dynamic allocations in interrupt paths.
- Native session shell: C11/C++17 as allowed by the existing target profile and native build graph; DABI64 boundary.
- Host preview: Qt is allowed as a reference/testing surface, clearly labelled HOST.
- Browser Suite: compatibility/demo only; no browser runtime dependency in production Duck OS desktop.
- Layout: fixed-point or integer logical metrics for deterministic contracts. Avoid floating-point in kernel layout/enforcement.
- Rendering: deterministic software path first. GPU surface path is a later backend behind the same versioned surface contract.
- Fonts: embedded bitmap fallback first; scalable fonts are bounded user-space rasterisation or a separately qualified library with licence retained.
- Input: validated raw device events become normalised session events only after driver and kernel checks.
- Animation: driven by monotonic presentation ticks; no shell-controlled busy-wait loops.

### 4.2 Double buffering and VSync

The current framebuffer compositor may synchronously write scanout. Do not describe that as page flipping, double buffering or tear-free VSync unless the platform exposes:
- a separately allocated back buffer,
- correct cache/mapping attributes,
- a hardware-supported page-flip/scanout switch,
- a completion/vblank event,
- and recovery on timeout or device reset.

Until all exist, document the current path as software framebuffer composition with the measured presentation semantics.

### 4.3 IPC and telemetry

All kernel/session and app/shell messages are versioned, bounded DABI64 messages. Do not introduce a private UI socket protocol that bypasses the existing IPC contract.

Every message includes version, size, caller identity (kernel-derived, not trusted from payload), request ID, operation and bounded payload. Unknown versions/opcodes are rejected. Replies include a stable status/error code and request correlation ID.

Telemetry is a fixed-size, read-only snapshot with:
- schema version and size,
- producer identity,
- monotonic sequence and sample timestamp,
- valid/stale flags,
- source-specific metrics and units.

Use the existing SAM/Mora Pulse ownership. Do not poll kernel state from the UI or make multiple independent telemetry loops. Host telemetry must be labelled HOST and must never be blended with kernel telemetry into a single unqualified number.

### 4.4 Persistence

The original CBOR/MessagePack proposal is not yet a repository-supported on-disk contract. Reuse the existing versioned settings/profile and atomic-write infrastructure. Select one binary format only after recording decoder availability, canonical encoding, integer limits, migration policy and corruption recovery. No new ad-hoc parser in kernel code.

User preferences are user-owned. Security policy, trust roots and capability ledger are system-owned and must not be stored in mutable Mora preferences.

## 5. Security contract

### 5.1 Threat model

Assume hostile application surfaces, malformed manifests, compromised app processes, stale handles, oversized IPC payloads, input spoofing, resource exhaustion, provider failure, malicious workspace transitions and compromised host previews.

Security goals:
- No untrusted app gains kernel or another process's memory.
- No app can forge secure prompts or draw into protected chrome.
- No stale capability or generation remains valid after revocation.
- Denied and failed operations leave state unchanged.
- Security actions are auditable without leaking secrets into UI logs.
- Recovery remains available when the normal shell crashes.

### 5.2 Secure attention and lock

Ctrl+Alt+Del (or the platform-reserved secure attention sequence) must be intercepted below ordinary app input dispatch. It requests a kernel/session-manager trusted transition, not a normal Mora hotkey. The trusted manager switches to a protected lock surface and revokes app input grants before untrusted rendering resumes.

If the current platform lacks a reserved key path, mark SAS NOT IMPLEMENTED; do not simulate it in the shell and call it secure.

### 5.3 System prompts and anti-spoofing

Capability prompts are drawn in a protected system surface class with verified ownership. They display:
- requesting publisher/app identity and binary provenance,
- exact capability and resource scope,
- duration/expiry and whether the grant is one-shot,
- reason and user-facing impact,
- Allow once / Deny / Details as explicit actions.

Apps cannot imitate the protected surface, intercept input while it is active, or keep receiving events behind it.

### 5.4 Clipboard and input

Clipboard data is owned by a trusted clipboard service. Read grants are explicit, scoped, expiring and logged. Prefer one-shot paste delivery. Hidden/background surfaces do not receive keyboard events. Input validators enforce enum/range checks and drop malformed events with bounded diagnostics and rate limiting.

### 5.5 Resource protection

Set hard limits for:
- per-process surfaces and total surface bytes,
- damage-rectangle count,
- event/IPC queues,
- text length and glyph count,
- workspace and window count,
- layout recursion/depth,
- animation count and CPU time,
- app manifest size and catalogue entries.

A shell watchdog must be outside the shell's control. Restart only the user-space session process; never reset the kernel because a UI frame is late. Preserve lock and audit state across shell restart.

## 6. Application integration and ownership

Mora discovers apps through canonical DAK manifests and federation records. Presence of source files or a repository snapshot does not imply a launchable app.

| Workbench | Mora destination | Ownership boundary |
|---|---|---|
| Reaper | Studio / engineering workbench | Reaper owns language/compiler/toolchain; DAK owns OS adapter and policy |
| Pytyliki | System / diagnostics | Pytyliki supplies qualified bounded mechanisms; DAK owns integration |
| VentuSample | Studio / audio | VentuSample owns all audio/DSP |
| OPlague | System / devices and compatibility | OPlague owns its product; DAK owns admission and OS enforcement |
| Kaskad | Home/Studio / mathematics | Kaskad owns computation; availability depends on verified native adapter |
| Potreby | Play | unprivileged game process; its own game rules remain app-owned |
| DIND | System / build workflow monitor | workflow visualization only; build mutations require Builder-UPT and explicit action |
| SAM | invisible telemetry provider | accounting data source; not an ordinary user app |

Kungen is excluded from Mora runtime integration as requested in the product contract; reference material must not become an executable app entry by accident.

Every app record carries source provenance, maturity, launchability, required ABI, adapter name and reason when unavailable. “Panel-only”, “source-present”, “host-only”, “native-user-space” and “kernel-integrated” are separate states.

## 7. Delivery phases and exit criteria

Work is vertical, evidence-driven and does not promote maturity by documentation alone.

### Phase 0 — Reconciliation and host reference

- Inventory all Mora implementations and make one explicit host-reference build path.
- Synchronise visual tokens through the existing profile.
- Document host/kernel separation in every README and UI status surface.
- Generate contract tests from canonical manifests and policies.

Exit: reproducible host build; no host telemetry shown as kernel evidence; policy bridge fails closed; existing tests pass.

### Phase 1 — Freestanding compositor and widget core

- Reuse `include/dak/desktop/desktop_core.h`, `native/desktop/desktop_core.c` and `kernel/graphics/framebuffer_compositor.c`.
- Add a strict surface ABI header and conformance tests for overflow, stale generation, format, stride, clipping, duplicate IDs, capacity and owner mismatch.
- Validate framebuffer masks, pitch, mapped byte count and base alignment.
- Add deterministic full-frame and damage-region renderer tests with guard pages/canaries.
- Implement a minimal surface lifecycle: create → configure → present → hide → destroy.

Exit: freestanding C11 builds under the actual kernel toolchain; ASan/UBSan host tests pass; no unbounded allocations; rejected requests are atomic.

### Phase 2 — Input, session and DABI64 bridge

- Connect existing HID/PS2 path to validated input events.
- Implement focus and input capability transitions through kernel-owned process identity.
- Specify and implement versioned DABI64 surface and session calls.
- Bind one native session process to the compositor service with least privilege.
- Use one test application that submits a bounded surface and responds to configure/close.

Exit: two isolated apps cannot receive each other's input or alter each other's surfaces; stale handles fail; shell restart does not corrupt kernel state.

### Phase 3 — Shell UX and service providers

- Build System Bar from validated SAM snapshots.
- Implement launcher manifest verification display and explicit capability grant UX.
- Implement Home/Studio/Play/System profiles only where services enforce the policy.
- Wire file, display, audio, network, security and notification controls through provider APIs.
- Implement workspace activation as a staged, rollback-capable transaction.
- Ensure host-only providers are visually and semantically labelled.

Exit: every visible control has a real provider and an executable positive/negative test; missing services render unavailable.

### Phase 4 — Application ecosystem

- Integrate the eight workbenches through stable app manifests and DABI64 surface protocol.
- Add app lifecycle, crash containment and update/revocation flows.
- Add native app accessibility and keyboard navigation conformance.
- Keep compatibility apps in restricted adapter sandboxes.

Exit: each app either launches through a tested native adapter or explains why it is unavailable; no source-only entry is falsely launchable.

### Phase 5 — Hardware and release qualification

- Qualify real display backends and vblank/page-flip behavior.
- Qualify target input devices and display mode rollback.
- Measure compositor frame latency and CPU/memory budgets at declared target modes.
- Perform security review, ABI compatibility checks and recovery testing.
- Produce signed image, SBOM/provenance, test receipts and target-specific QEMU/hardware evidence.

Exit: release-verified only for the exact declared machine profile, boot mode, framebuffer/driver path, build SHA and test matrix. “60 FPS” is a measured target, not an unqualified promise.

## 8. Test matrix

| Area | Required positive tests | Required negative/boundary tests |
|---|---|---|
| Framebuffer | valid modes, correct colour masks | pitch/size overflow, null mapping, invalid masks |
| Surface | create/present/configure/destroy | stale generation, foreign owner, duplicate ID, bounds |
| Renderer | deterministic output, clipping | guard bytes, invalid stride, huge damage count |
| Input | focused client receives event | hidden client, invalid code, queue exhaustion |
| Focus | atomic focus transfer | stale window, cross-domain denial |
| Workspace | successful staged activation | failed provider rollback, expired grant |
| App catalogue | verified manifest accepted | invalid signature, revoked key, hash mismatch |
| Capability prompt | exact scoped grant | prompt spoof, timeout, stale approval |
| Telemetry | fresh provider snapshot | absent/stale/reordered provider snapshot |
| Accessibility | keyboard traversal and labels | missing label, unreachable focus, scale clipping |
| Recovery | shell restart and lock restore | shell crash during grant/workspace switch |
| Build/release | reproducible native image | unsupported target, missing provider, signature failure |

For every test record target, compiler, flags, command, result and artifact/hash. A host test is not kernel boot evidence. A QEMU framebuffer smoke test is not hardware VSync evidence.

## 9. Repository implementation map

Use the existing locations unless an architecture decision establishes why a new one is needed:

- Public desktop ABI: `include/dak/desktop/`
- Freestanding desktop implementation: `native/desktop/`
- Kernel framebuffer backend: `kernel/graphics/`
- Kernel/session contracts: existing DABI64, capability and service headers
- Host desktop reference: `desktop-native/` and `mora/native/`
- Existing browser Suite: `mora/` (compatibility surface only)
- Native and policy tests: `native/desktop/tests/`, `tests/test_mora_*.c`, `tests/test_mora*.py`
- This architecture contract: `docs/mora_native_spec.md`

Do not edit generated manifests without editing their source-of-truth generator. Do not duplicate public IDs or schema registries.

## 10. Tracking work items

Create one issue per independently testable delivery slice:

1. Surface ABI v1 and ownership/generation enforcement.
2. Framebuffer validation and safe scanout mapping.
3. Renderer damage clipping and guard/canary conformance.
4. Input focus grants and secure attention integration.
5. DABI64 compositor/session message contract.
6. Workspace policy transaction and rollback.
7. Manifest signature/provenance admission.
8. System Bar provider-backed SAM snapshot.
9. Native shell accessibility and recovery.
10. Target-specific graphics/VSync qualification.

Each issue must name the owning directory, dependency, acceptance tests and evidence required. Close no issue on documentation-only progress.

## 11. Definition of done

Mora is release-ready only when all of the following are demonstrated in the same declared Duck OS release graph:

- Kernel image boots on the declared target profile.
- DABI64 process entry and IPC are working.
- A separate user-space Mora session starts through the service supervisor.
- A native app creates a bounded surface and receives focus-routed input.
- Compositor validates ownership, bounds and capability on every mutation.
- Workspace security policies are enforced by kernel/services, not by labels.
- Telemetry is provider-backed, read-only and freshness-aware.
- Critical prompts and lock/SAS path are protected below ordinary app dispatch.
- Recovery survives shell and app crashes.
- Native build, static analysis, sanitizers, QEMU smoke and target hardware tests pass.
- All first-party launch entries match their actual verification and maturity.
- A release evidence bundle records source commit, build recipe, toolchain, test results, image hash and qualified hardware profile.

Until then, use precise maturity labels: `specified`, `implemented`, `tested`, `integrated`, `release-verified`.

**Architecture invariant:** Mora is the single desktop/session centre of Duck OS, but it is not the kernel. The kernel provides mechanisms and enforcement; services provide trusted system state; Mora presents user intent; applications remain isolated clients. This is the shortest route to a desktop that is genuinely native, secure and maintainable.


## 12. Phase ledger — 2026-12-30 implementation update

The first Phase 1 widget/layout slice is tracked separately in [#1215](https://github.com/Ivan-VHS/DAK/issues/1215). Its implementation is deliberately narrower than the complete compositor milestone above.

### Fixed-point layout ABI v1

The new `kernel/graphics/mora_native_layout.h` / `.c` contract provides:

- signed 16.16 geometry with a maximum viewport extent of 16,384 logical pixels;
- a pre-order scene tree capped at 64 nodes, with parent indices strictly earlier than children;
- Stack, Row and Column flow, Start/Center/End/Stretch alignment;
- min/preferred/max dimensions, bounded padding and gap, plus weighted growth in a row/column main axis;
- source-order determinism and transactional output: validation or layout failure leaves the caller's result buffer unchanged;
- no heap, floating point, recursion, libc or host GUI dependency.

Growth shares clipped by a child's maximum are not redistributed in ABI v1. This is an explicit deterministic rule, not an accidental implementation detail. A later behavior change requires a new ABI version.

### Build and verification wiring

- Root CMake now includes `kernel/graphics/` and registers `dak-mora-native-fixed-layout` under CTest.
- The layout library is compiled with `-ffreestanding -fno-builtin` in the GCC/Clang host build.
- `boot/build-iso.sh` compiles and links the same source in the freestanding kernel source graph.
- The unit suite covers row growth, column placement, stack centering, stretch, malformed parent ordering, contradictory constraints, insufficient inner bounds, capacity, node limits and output atomicity.

The build hooks are present, but no green CI or QEMU result is claimed by this specification. Those results must be recorded against the exact PR head after GitHub Actions completes. The new layout library is not yet wired into a live Mora session and does not implement input, app windows, DABI64 IPC, SAM telemetry, process creation or workspace security.

### Phase-to-issue map

| Phase | Current tracking |
|---|---|
| 0 — Host reference and implementation reconciliation | [#1212](https://github.com/Ivan-VHS/DAK/issues/1212) |
| 1 — Freestanding UI/layout core | [#1215](https://github.com/Ivan-VHS/DAK/issues/1215) |
| 2 — Framebuffer, surface ABI, compositor/session IPC and SAM source | [#1202](https://github.com/Ivan-VHS/DAK/issues/1202), [#1203](https://github.com/Ivan-VHS/DAK/issues/1203), [#1206](https://github.com/Ivan-VHS/DAK/issues/1206), [#1209](https://github.com/Ivan-VHS/DAK/issues/1209) |
| 3 — Application launch, workspace enforcement and app ecosystem | [#157](https://github.com/Ivan-VHS/DAK/issues/157); [#1201](https://github.com/Ivan-VHS/DAK/pull/1201) is a draft policy-core proposal, not process-launch evidence |
| 4 — Accessibility, lock, recovery, watchdog and qualification | [#1210](https://github.com/Ivan-VHS/DAK/issues/1210) and [#157](https://github.com/Ivan-VHS/DAK/issues/157) |

The overarching OS delivery issue remains [#157](https://github.com/Ivan-VHS/DAK/issues/157). Phase tracking does not split the product into multiple desktops or imply that the remaining kernel, storage, process, driver, service, install/update and recovery dependencies are complete.
