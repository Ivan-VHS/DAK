# Native Application 2026 — Pytyliki implementation contract

**Product profile:** CPU diagnostics and repeatable measurement workstation.

> This document is an implementation contract, not a claim that every 2026 capability is already shipped. Statuses below are limited to the evidence listed in this repository's README and source tree.

## 1. Product boundary and current execution surface

C11 diagnostics core and CLI with the supported Pytyliki Workbench desktop adapter.

**Technology surfaces:**
- C11 native diagnostic and measurement APIs
- Python desktop presentation adapter
- Windows x64 portable Workbench package

**Current evidence:**
- `README.md`
- `CMakeLists.txt`
- `desktop/pytyliki_desktop.py`

**Non-goals:**
- No CPU register, voltage, clock, firmware, scheduler or device mutation
- No claim of physical MMIO or DMA access from test fixtures
- No cloud account or telemetry requirement

## 2. Architecture contract

The product follows a dependency direction of Domain → Platform adapters → Persistence/IPC → Presentation. Domain records and state transitions must remain independent of windowing, network and rendering frameworks.

| Layer | Requirement |
|---|---|
| Domain core | Pure rules, bounded inputs, typed results and explicit state machines. |
| Platform abstraction | Narrow per-OS adapters; no platform conditionals scattered through domain logic. |
| Persistence | Local source of truth when durable user data exists; schema versioning, atomic writes and recovery. |
| Worker/I/O | Bounded CPU workers and event-driven I/O. No disk, network or device enumeration on the UI thread. |
| Presentation | Native host widgets and immutable UI snapshots; accessibility semantics are part of each control. |
| Privileged operations | Separate least-privilege service only when required by product scope; read-only products remain read-only. |

## 3. Implementation maturity

| Capability | Status | Evidence-based note |
|---|---|---|
| native ui | **PARTIAL** | The Windows Workbench is shipped, but its presentation layer is a Python desktop adapter over C11 APIs. |
| local first | **PARTIAL** | Reports and settings are local artifacts; a transactional project store and sync engine are not evidenced. |
| command palette | **MISSING** | No integrated fuzzy command palette is evidenced in the supported Workbench path. |
| shell integration | **MISSING** | Tray, global overlay, file-manager verbs and deep links are not evidenced. |
| gpu materials | **NOT_APPLICABLE** | A diagnostics workbench should prefer low-cost native controls over GPU glass effects. |
| accessibility | **NOT_VERIFIED** | The available README and build contract do not establish complete UI Automation or screen-reader coverage. |

The maturity table is intentionally conservative. A roadmap entry, design mockup or contract file does not establish a shipped runtime feature.

## 4. Design, graphics and rendering

The semantic design-token source is `design-system/native-application-2026.tokens.json`; the project-specific vector mark is `assets/native-2026/pytyliki-mark.svg`. Both use the existing IVHS Triad 22 palette and do not replace repository-specific design assets.

- **Material hierarchy:** opaque base canvas; docked structural panels; restrained liquid-glass navigation and floating controls; elevated command/preview overlays.
- **Fallback:** glass always has an opaque surface fallback and is disabled under high-contrast or reduced-transparency settings.
- **Content safety:** body text, code, logs, tables, forms, measured waveforms and scientific plots never rely on translucency.
- **Bento layouts:** use for overview and summary surfaces only; reflow before horizontal scrolling.
- **Motion:** interruptible spring transitions; reduced-motion mode removes spatial movement.
- **Graphics:** self-contained SVG, 24-unit design grid, 1.5-unit strokes, semantic naming and no remote references.

## 5. Local-first and task execution

Local data is the authority wherever this product owns user-created state. Disk commits are atomic and versioned; background operations use persistent task state and explicit cancellation/retry semantics. Remote replication is not implied by an outbox, local export, or Git repository.

When collaboration is introduced, use deterministic versioned deltas and an explicit conflict model. Do not add CRDT machinery where the domain has no multi-writer requirement.

## 6. Intent-driven interaction and shell

A command palette is required only where it improves a real interactive product. It should expose discoverable commands, fuzzy matching, keyboard hints and recent actions; it must not bypass authorization or typed domain actions.

System tray, global overlay, file-manager context actions, actionable notifications and URI deep links are independent opt-in adapters. They must be fault-isolated from the main process and must not leave a background process running after the feature is disabled.

**Product boundary:** Read-only host inspection and bounded measurement. Never make hardware changes.

## 7. Performance and security gates

| Metric | Acceptance target | Qualification |
|---|---:|---|
| Cold start to first usable frame | ≤ 250 ms | Target only; needs pinned hardware and repeatable measurement. |
| Idle average CPU | ≤ 0.1% | Event-driven idle; measure over a documented 60-second interval. |
| Search p95 | ≤ 50 ms | Use a fixed corpus and include cold/warm cache results. |
| Frame pacing | Match active display refresh, up to 240 Hz | Only where platform, renderer and hardware support it. |
| Idle memory | Project-specific baseline | No number is claimed until measured. |

Secrets belong in the OS credential manager. Network paths use TLS 1.3 and strict certificate validation. IPC schemas are bounded and authenticated. Imported files and package metadata are untrusted input.

## 8. Accessibility and internationalization

Minimum pointer target is 44 px; text can scale to 200%; keyboard focus remains visible; status includes a textual label and glyph. Primary text must meet WCAG AA contrast (4.5:1), with 7:1 as the enhanced target. Expose role, name, value, state and actions through the platform accessibility API.

All user-facing strings must be localizable, with CLDR plural rules, locale-aware dates/numbers and RTL-safe layout. Reduced-motion settings are respected across animation, not just one panel.

## 9. Verification and release acceptance

- Validate this profile, semantic tokens and the SVG asset in `.github/workflows/native-application-2026.yml`.
- Add boundary, malformed-input, deterministic replay and recovery tests for each changed domain contract.
- GUI products add light/dark/high-contrast/reduced-motion snapshots at supported DPI scales.
- Measure startup, idle CPU, memory, search and frame pacing before turning target metrics into blocking release gates.
- Exercise offline operation, interrupted I/O, full disk, permission denial, cancellation, retry and rollback where applicable.

**Current state:** the CI contract validates the metadata, contrast and vector asset. It does not claim a complete native shell, GPU renderer, cloud sync, performance qualification or accessibility certification.