# UTKA Unified UI/UX 2026 — Pytyliki Workbench

**Product:** Pytyliki Workbench  
**Purpose:** C11 processor diagnostics and repeatable measurement toolkit.  
**Status:** canonical design contract and product UX inventory; this file is not proof that every listed surface is implemented.  
**Scope:** desktop, responsive, documentation and supported host surfaces in this repository.

## 1. Unified direction

Imperial Noir is normalized to the shared black/white/yellow shell; diagnostic values, units, hardware evidence and result meaning stay neutral and exact.

All products share one interaction grammar: clear task-first hierarchy, visible state, predictable navigation, honest progress, progressive disclosure, reusable components, keyboard access, high-DPI behavior and restrained motion. The shared language is modern technical editorial design: precise grids, quiet surfaces, sharp typographic hierarchy, fine borders, purposeful density and one focused accent rather than decorative noise.

The same component rules apply portfolio-wide, but the product is not forced into the same screen layout. An editor remains an editor, an evidence inspector remains read-only, a mathematical reader remains editorial, an audio workstation remains a production surface, and KUNGEN remains a learning system.

## 2. Source consolidation and precedence

The following earlier work has been reviewed and consolidated into this contract. Existing source documents remain available for detailed requirements and historical traceability:

- docs/UI_UX_SYSTEM.md
- docs/UI_UX_2026_CONVERGENCE.md
- docs/UI_UX_PROFILE_STAGE_0_5.md
- docs/UI_UX_CODEX_40026.md (six cycles, rules 001–666)
- design-system/IVHS_COLOR_SYSTEM_V1.md
- design-system/TYPOGRAPHY_SYSTEM_V1.md

**Precedence when sources disagree:**
1. Product semantics, data contracts, safety/privacy boundaries and actual implementation evidence.
2. The existing 40026 interaction/accessibility requirements and this unified component contract.
3. Shared semantic tokens: IVHS Triad 22 and UTS-30 where already adopted.
4. Product-owned brand and data-visualization semantics.
5. Optional material/atmosphere profiles such as Imperial Noir, Mora Amber, Editorial Shell and other visual references.

The older visual documents are profiles or detailed adapters, not permission to create competing button, navigation, spacing, focus or motion rules. Their useful patterns are retained; incompatible decorative palettes are not stacked together. Existing code and tests remain the source of truth for implementation status.

## 3. Shared visual foundation

- **Palette:** use the repository's canonical semantic token source. In the UTKA technical shell, use the IVHS Triad 22 black/white/yellow system. Product-owned semantic accents (for example Kaskad research identity and KUNGEN brand identity) remain intact where explicitly defined.
- **Typography:** follow UTS-30. Default interface face: Inter; technical/editorial controls: IBM Plex Sans; code and IDs: JetBrains Mono / IBM Plex Mono; long research reading may use Literata or PT Serif. Decorative/script families are restricted to short identity artwork, never controls or body text.
- **Geometry:** 4 px base scale; preferred spacing steps 4, 8, 12, 16, 24, 32 and 48 px. Use 8 px as the common layout rhythm.
- **Targets:** 40–44 logical px for frequent desktop actions; 44 px minimum where practical for touch controls and 48 dp for touch-first surfaces. Dense data rows may be smaller only when still legible and operable.
- **Surfaces:** stable opaque panels for source code, logs, measurements, formulas, waveforms, evidence and tables. Translucency is optional shell chrome only and always has an opaque fallback.
- **Composition:** one primary task surface, one contextual inspector, and secondary navigation/tools that can collapse. Remove zones that do not serve this product.

### Semantic roles

Use named roles rather than scattered literal values: `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`. Status always has text/icon/shape alongside colour. Yellow is a focused brand/action signal, not long-form body text. Text on yellow is dark ink.

## 4. Shared interaction grammar

- Persistent context: product identity, current workspace/object, scoped search or command entry and genuine session state.
- Primary work surface: owns the largest area and keeps the next useful action obvious.
- Context inspector: selected-object facts, provenance, units, status and help.
- Action row: a small set of contextual actions next to the object they affect.
- Filter/view strip: visible scope and selected filter; preserve query during navigation.
- Dialog: clear title, concise consequence, primary and cancel actions, safe Escape behavior and focus restoration.
- Feedback: acknowledge a local action immediately; announce completion only after the operation has actually completed.
- Empty/loading/stale/partial/failed/success states are distinct; no simulated backend state, telemetry or completion.
- Destructive or irreversible actions state scope and consequence, and provide undo/recovery where the data model supports it.

## 5. Accessibility, motion and performance

- Meet WCAG 2.2 AA contrast targets: 4.5:1 normal text and 3:1 large text and essential non-text control boundaries; aim higher for sustained reading.
- Full keyboard operation, visible focus distinct from hover/selection, meaningful accessible names, label/control associations and logical focus restoration are required.
- Test 100%, 125%, 150% and 200% scaling, narrow windows, localization expansion and keyboard-only workflows.
- Respect high contrast, text scaling and OS reduced-motion preferences. Colour, motion and hover are never the only state cue.
- Motion budgets: acknowledgement 0–40 ms; hover/focus 80–140 ms; pane transition 160–240 ms; context transition 260–380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms.
- Eco mode suppresses nonessential refresh, particles, blur and ambient effects. No perpetual animation, flashing or decorative parallax in precision workflows.
- Presentation code never enters DSP, benchmark, driver inspection, kernel, compiler, queue-policy, proof-validation or other domain-critical worker paths.
- Do not recolour measured values, audio waveforms, spectral plots, syntax meaning, mathematical proof status or security severity as brand decoration.

## 6. Product UX inventory — 50 surfaces and interaction patterns

This is the product-specific design backlog and acceptance map. Each item is a UX contract to implement or verify against the real product; it is not a claim of current runtime availability.

| # | Surface / pattern | UX contract |
|---:|---|---|
| 01 | **Workbench home** | Show the current host profile and the next supported diagnostic task without marketing-style metrics. |
| 02 | **Host identity card** | Present OS, architecture and collection time with explicit source and freshness. |
| 03 | **CPU identity panel** | Show processor name, vendor and family/model data only when returned by the host. |
| 04 | **Core topology view** | Distinguish physical and logical cores and label unknown topology rather than guessing. |
| 05 | **Instruction-set capability list** | Group detected ISA features with source and detection method. |
| 06 | **Cache hierarchy view** | Display cache levels, sizes and units only where the probe supplies them. |
| 07 | **Memory profile panel** | Report detected memory facts and probe limitations; do not imply a full memory-health certificate. |
| 08 | **Capability comparison** | Compare two captured host profiles with clear field-level differences. |
| 09 | **Workload catalogue** | List bounded CPU, memory and numerical workloads with required inputs and expected duration class. |
| 10 | **Workload detail** | Explain what a test measures and what it does not establish. |
| 11 | **Run configuration** | Expose workload, iteration bounds, seed/configuration and output location before launch. |
| 12 | **Parameter validation** | Validate numeric ranges inline and show allowed units and limits. |
| 13 | **Preflight review** | Summarize machine facts, selected workload and resource limits before execution. |
| 14 | **Run queue** | Show pending, active, cancelled and completed measurements without double-submitting. |
| 15 | **Run acknowledgement** | Confirm UI action immediately while keeping the measurement itself asynchronous. |
| 16 | **Live run status** | Display actual elapsed time and stage from the measurement process; never invent a live percentage. |
| 17 | **Cancellation control** | Expose cancellation only when the underlying workload supports a safe cancellation boundary. |
| 18 | **Measurement log** | Separate diagnostic messages from raw values and keep timestamps and units intact. |
| 19 | **CPU result table** | Use tabular numeric alignment and retain precision from the measurement contract. |
| 20 | **Memory result table** | Show workload, requested range, measured value and units side by side. |
| 21 | **Numerical result view** | Present operation, input shape, result and validation status without hiding precision. |
| 22 | **Repeatability summary** | Show repeated-run spread and configuration identity; avoid unsupported ranking or score claims. |
| 23 | **Run-to-run comparison** | Compare matching configurations first and flag non-equivalent conditions. |
| 24 | **Baseline selection** | Mark baseline provenance and prevent accidental comparison across different test definitions. |
| 25 | **Outlier inspection** | Let the user inspect samples and inclusion rules rather than automatically deleting inconvenient results. |
| 26 | **Result provenance** | Bind every result to host profile, workload version, configuration and timestamp. |
| 27 | **JSON export** | Preview output path and schema version before writing a result file. |
| 28 | **CSV export** | Offer column and unit preview; preserve exact numeric representation where possible. |
| 29 | **Copy diagnostic snapshot** | Copy selected evidence with source labels and no hidden personal host data. |
| 30 | **Report builder** | Compose a report from selected evidence; clearly label missing or unavailable measurements. |
| 31 | **History browser** | Filter prior runs by date, workload, host and outcome without merging incompatible records. |
| 32 | **Saved test profiles** | Store named workload configurations locally with schema/version information. |
| 33 | **CLI parity panel** | Show the matching native CLI command when the same operation is available. |
| 34 | **Diagnostics search** | Search messages and stable error codes within the active report or run. |
| 35 | **Settings index** | Separate probe, measurement, export, appearance and privacy settings. |
| 36 | **Light/dark/system themes** | Map the shared semantic palette to native controls while preserving status labels. |
| 37 | **Unit presentation** | Keep SI units, prefixes and precision explicit and consistent across all result surfaces. |
| 38 | **High-DPI scaling** | Respect Windows display scaling and keep labels and controls legible at 200%. |
| 39 | **Keyboard-first operation** | Expose tab order, shortcuts and visible focus for every primary action. |
| 40 | **Accessible names** | Associate labels, help text and units with fields, sliders and choices. |
| 41 | **Reduced motion** | Use static progress and state changes when OS reduced motion is enabled. |
| 42 | **Eco mode** | Reduce decorative refresh and animation without changing test workload or measurement settings. |
| 43 | **Error and partial-result states** | Separate unsupported probe, failed workload, cancelled run and incomplete report. |
| 44 | **Permission and privacy notice** | Explain local host facts collected and export content before capture. |
| 45 | **Unsupported capability state** | Show why a probe is unavailable and which platform boundary applies. |
| 46 | **Resource guardrail** | Warn before a bounded workload can materially consume time or memory. |
| 47 | **Session recovery** | Reopen the last workbench layout without replaying any benchmark. |
| 48 | **Help and methodology** | Link each metric to method, unit, source and interpretation limit. |
| 49 | **Release capability panel** | Distinguish current platform support from planned adapters and untested paths. |
| 50 | **Verification status legend** | Separate UI preview, backend function, test evidence and manual review status. |

## 7. Product architecture boundary

The shared design system owns presentation tokens, layout, navigation, interaction states, accessibility and motion. Product code owns domain state, validation, execution, data provenance, permissions and persistence. Theme changes must never alter application behavior or protocol meaning.

Where a feature needs a native compositor, device provider, background service, remote API, audio engine, compiler or privileged broker, the UI must show a maturity label and must not imply that the missing backend exists. Keep labels such as **Implemented**, **UI preview**, **Backend**, **Policy only**, **Native gate**, **Planned** and **Unsupported** explicit and evidence-backed.

## 8. Definition of Done

A UI/UX change is ready only when:
- The component uses semantic tokens and the shared spacing/type scale.
- Normal, hover, pressed, selected, disabled, focus, error and warning states are defined.
- Keyboard-only and screen-reader names are checked.
- Text and control contrast meet the stated thresholds in every supported theme.
- 200% scale, narrow layout and localization are reviewed.
- Reduced Motion and Eco paths preserve all state information.
- Loading, empty, partial, stale and failure states are truthful.
- Domain data, deterministic behavior, execution semantics and permissions are unchanged.
- Automated tests and manual platform smoke checks are recorded separately.
- The actual implementation status is updated; a design document alone does not mark a feature complete.

## 9. Maintenance

This file is the repository's single entry point for the 2026 unified UI/UX contract and its 50-pattern product inventory. Preserve linked detailed source documents; update this file when their reusable patterns are adopted or superseded. Do not add another competing palette or component canon without updating the shared source and validating all affected adapters.
