# Pytyliki — Design map v1

**Scope:** repository documentation, desktop workstation, CLI output and brand collateral.  
**Primary journey:** Observe hardware → Select a bounded workload → Measure with repeat and integrity context → Explain the result → Export a traceable report.

## Information architecture

Overview → Hardware → Measurements → Diagnostics → TRACE ledger → Reports → Settings → Documentation.

## Primary journey

1. Observe hardware
2. Select a bounded workload
3. Measure with repeat and integrity context
4. Explain the result
5. Export a traceable report

The journey starts with machine context. A measurement becomes interpretable only when workload, bounds, repeats and environment are visible. Results then flow into diagnostics, compatible comparison and explicit export.

## Surface map

### Hardware overview (`overview`)

Establish machine context before interpretation

- processor identity
- topology and memory
- reported ISA and usable vector state
- capture metadata

### Measurement workspace (`measure`)

Run bounded workloads with visible limits and integrity context

- suite selector
- repeat and warm-up controls
- progress
- checksum and integrity summary

### Diagnostics (`diagnostics`)

Inspect source and system facts without implying execution or mutation

- diagnostic list
- severity and origin
- evidence detail
- safe next steps

### TRACE ledger (`trace`)

Compare compatible measurements without hiding run conditions

- run history
- compatibility filter
- paired comparison
- export envelope

### Workspace settings (`settings`)

Control presentation and local retention explicitly

- theme and density
- keyboard and DPI
- local data policy
- about and version


![Pytyliki design map](../assets/identity/design-map.svg)

## Component families

`workstation-shell` · `context-header` · `metric-card` · `capability-chip` · `measurement-runner` · `result-table` · `trace-row` · `evidence-panel` · `status-banner` · `empty-state` · `export-action`.

Components consume semantic tokens, not local colour literals. Numeric telemetry uses tabular figures; empty, unavailable and incomplete data receive distinct text and shape cues.

## State vocabulary

`not-detected` · `detected` · `measurement-ready` · `running` · `completed` · `integrity-warning` · `unsupported` · `permission-limited` · `stale-comparison` · `exported`.

Every asynchronous state answers: what is happening, what can the user do now, and what evidence exists after completion? Unknown is never silently rendered as zero.

## Layout and responsive behaviour

- **Desktop:** persistent navigation, contextual header, primary workspace and optional evidence inspector.
- **Tablet:** collapsible navigation, one-column metric groups and inspector drawer.
- **Compact:** stacked results with full labels; avoid dense multi-column telemetry.
- Keep machine identity and measurement conditions visible when scrolling. Do not place a critical value only in a hover tooltip.

## Interaction and data presentation

Make workload limits, repeat count and warm-up explicit. Do not invent a cancel capability where the underlying operation does not support cancellation. Selection and keyboard focus are separate states. Status uses a label, shape/icon and colour. Incompatible runs must be identified rather than silently normalised into one score.

## Accessibility and motion

Use 4.5:1 normal-text contrast, 3:1 large-text and focus-indicator contrast, visible 2 px keyboard focus, 44 px minimum targets where possible, DPI/text scaling and keyboard traversal. Respect reduced motion. Use short opacity/transform feedback; do not animate layout dimensions or decorative telemetry.

## Implementation map

| Layer | Contract | Adoption rule |
|---|---|---|
| Brand | name, lockup, descriptor | supplied vector; preserve spelling |
| Tokens | dark/light semantic roles | map into native theme constants |
| Navigation | eight information areas | link only to shipped screens or documented boundaries |
| Components | eleven families | share semantic status and focus |
| Evidence | source, units, workload, repeat, checksum | keep provenance beside measured output |
| Safety | read-only inspection | visual changes never introduce device mutation |

## Verification gates

Run `python tools/validate_identity_map.py`. Check both themes, visible focus, text-plus-colour status, a 320 px compact layout, 200% text scaling and keyboard-only operation. Confirm sample reports preserve workload and integrity context. These are adoption gates; this change establishes the identity foundation and map, not a claim that every legacy widget has already been repainted.