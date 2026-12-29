# Native Application 2026 — OPlague implementation contract

**Product profile:** Read-only hardware inventory and driver-package analysis workbench.

> This is an implementation contract, not a claim that every 2026 capability is shipped. Statuses are conservative and grounded in this repository's current README and source paths.

## Product boundary

Rust/Slint desktop workspace and bounded offline inspection pipeline.

**Technology surfaces:**
- Rust domain and package-inspection crates
- Slint desktop UI
- Windows PnP adapter for live inventory
- Local JSON evidence records

**Current evidence:**
- `README.md`
- `Cargo.toml`
- `apps/desktop/Cargo.toml`
- `src/inventory/windows.rs`
- `src/inventory/linux.rs`

**Non-goals:**
- No driver install, removal, enable/disable or load operations
- No package payload execution or inspected DLL loading
- No malware verdict or universal hardware compatibility guarantee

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
| native ui | **PARTIAL** | A Rust/Slint desktop workspace and a separately packaged Workbench exist; their capability parity is explicitly bounded. |
| local first | **PARTIAL** | Offline package and saved-report flows plus local JSON evidence exist; no remote replica is established. |
| command palette | **MISSING** | A unified intent palette is not evidenced. |
| shell integration | **MISSING** | Context-menu verbs, tray and global overlay are not evidenced. |
| gpu materials | **NOT_APPLICABLE** | Inspection tables and evidence should prioritize legibility and low-resource rendering. |
| accessibility | **NOT_VERIFIED** | Slint availability is not evidence of complete platform accessibility coverage. |

A roadmap row, design mockup or contract file does not establish a shipped runtime feature.

## Design, graphics and rendering

Tokens live in `design-system/native-application-2026.tokens.json`; the self-contained project mark lives in `assets/native-2026/oplague-mark.svg`. These extend the existing IVHS Triad 22 palette rather than replacing product-specific design assets.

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

**Product boundary:** Read-only evidence collection. Every driver-related action remains inspection-only and source-attributed.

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
