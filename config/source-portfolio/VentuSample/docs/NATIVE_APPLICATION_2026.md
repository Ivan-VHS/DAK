# Native Application 2026 — VentuSample implementation contract

**Product profile:** Offline audio generation, sample processing and production workstation.

> This is an implementation contract, not a claim that every 2026 capability is shipped. Statuses are conservative and grounded in this repository's current README and source paths.

## Product boundary

C11 DSP engine, C++20 creative core and optional Qt 6 desktop workstation.

**Technology surfaces:**
- C11 portable DSP and audio primitives
- C++20 session, arrangement and creative-domain modules
- Qt 6 native desktop when available
- Deterministic seeded offline rendering

**Current evidence:**
- `README.md`
- `CMakeLists.txt`
- `src/native_dsp/`
- `src/mainwindow.cpp`
- `src/creative_session.cpp`

**Non-goals:**
- Do not add audio modules to peer repositories through this contract
- Do not route real-time audio callbacks through network, blocking UI or allocation-heavy paths
- Do not claim full arrangement-editor or plugin-host parity beyond verified README capability

## Architecture

Use one-way dependency flow: Domain → Platform adapters → Persistence/IPC → Presentation. Domain state and transitions remain independent of the UI framework and network layer.

| Layer | Contract |
|---|---|
| Domain core | Pure rules, bounded input, typed results and explicit state machines. |
| Platform abstraction | Narrow per-OS adapters; no platform conditionals scattered through domain logic. |
| Persistence | Local source of truth where durable user data exists; versioned schema, atomic writes and recovery. |
| Worker/I/O | Bounded CPU workers and event-driven I/O. No disk/network/device enumeration on the UI thread. |
| Presentation | Native host controls, immutable UI snapshots and platform accessibility semantics. |
| Privileged operations | Separate least-privilege service only when product scope requires it. |

## Implementation maturity

| Capability | Status | Evidence-based note |
|---|---|---|
| native ui | **PARTIAL** | The Qt 6 desktop workstation is conditionally buildable; individual audio surfaces retain their documented maturity. |
| local first | **IMPLEMENTED** | The core generation and creative-session workflow is offline and persists local versioned session/preset data; this is not cloud sync. |
| command palette | **PLANNED** | A keyboard-first action search is a target; it must not block the audio callback. |
| shell integration | **PLANNED** | File association and project deep links may be added only through separate opt-in native adapters. |
| gpu materials | **NOT_APPLICABLE** | Audio callback stability and waveform accuracy take priority over decorative GPU materials. |
| accessibility | **NOT_VERIFIED** | The current build notes do not establish full Qt accessibility and reduced-motion coverage. |

A roadmap row, design mockup or contract file does not establish a shipped runtime feature.

## Design, graphics and rendering

Tokens live in `design-system/native-application-2026.tokens.json`; the self-contained project mark lives in `assets/native-2026/ventusample-mark.svg`. These extend the existing IVHS Triad 22 palette rather than replacing product-specific design assets.

- Opaque base canvas; docked structural panels; restrained liquid-glass navigation and floating controls.
- Glass has an opaque fallback and is disabled under high-contrast or reduced-transparency settings.
- Logs, code, tables, forms, measured waveforms and scientific plots never rely on translucency.
- Bento layouts are for summary surfaces; reflow before horizontal scrolling.
- Spring motion is interruptible; reduced-motion mode removes spatial movement.
- SVG graphics are self-contained, accessible, on a 24-unit grid and contain no remote resources.

## Local-first, intent and shell

Local data is the authority wherever this product owns user state. Disk commits are atomic and versioned. Long-running work has explicit status, cancellation and retry semantics. An outbox, local export or Git repository does not imply remote replication.

A command palette is required only when it improves the real interactive surface. It must expose typed application actions, keyboard hints and recent commands without bypassing authorization.

Tray, global overlay, file-manager actions, actionable notifications and deep links are independent opt-in adapters. They must be fault-isolated and must not leave a process running after the feature is disabled.

**Product boundary:** The audio engine is the timing authority. UI, indexing, waveform analysis and project I/O must remain outside the real-time callback.

## Performance and security targets

| Metric | Target | Qualification |
|---|---:|---|
| Cold start to first usable frame | ≤ 250 ms | Target only; pinned hardware and repeatable measurement required. |
| Idle average CPU | ≤ 0.1% | Measure over a documented 60-second event-driven idle interval. |
| Search p95 | ≤ 50 ms | Fixed corpus; report cold and warm cache. |
| Frame pacing | Match active display refresh, up to 240 Hz | Only where platform, renderer and hardware support it. |
| Idle memory | Project-specific | No value is claimed until measured. |

Secrets belong in the OS credential manager. Network paths use TLS 1.3 and strict certificate validation. IPC schemas are bounded and authenticated. Imported files are untrusted input.

## Accessibility and localization

Minimum pointer target is 44 px; text scales to 200%; keyboard focus stays visible; statuses include a text label and glyph. Primary text meets WCAG AA (4.5:1), with 7:1 as an enhanced target. Expose role, name, value, state and actions via native accessibility APIs.

All user-facing strings must support CLDR plural rules, locale-aware dates/numbers and RTL-safe layout. Respect reduced-motion settings across the entire product.

## Release acceptance

- Validate profile, semantic tokens and vector asset in `.github/workflows/native-application-2026.yml`.
- Add malformed-input, boundary, deterministic replay and recovery tests for changed domain contracts.
- GUI products add light/dark/high-contrast/reduced-motion snapshots at supported DPI scales.
- Measure startup, idle CPU, memory, search and frame pacing before converting targets into blocking release gates.
- Exercise offline, interrupted I/O, full disk, permission denial, cancellation, retry and rollback where applicable.

**Current state:** CI validates metadata, contrast and SVG integrity. It does not certify a complete native shell, GPU renderer, cloud synchronization, performance or accessibility maturity.
